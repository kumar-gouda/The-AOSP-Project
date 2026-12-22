/**
 * @file cabinsense_jni.cpp
 * @brief JNI wrapper around native C++17 CabinSenseEngine (libcabinsense_core).
 *
 * Architecture note (classic AAOS interview point):
 *   JNI is used here ONLY to expose a native C++17 computation/ring-buffer
 *   library to Java. It is NOT placed between Java system_server and a
 *   @VintfStability AIDL HAL — Java calls AIDL HALs directly via generated stubs.
 *
 * Demonstrates:
 *   - JNI_OnLoad caching JavaVM* (never cache JNIEnv* across threads)
 *   - NewGlobalRef / DeleteGlobalRef for cross-thread listener callbacks
 *   - AttachCurrentThread / DetachCurrentThread on a native worker thread
 *   - Deadlock-free worker join (never join a thread while holding its mutex)
 */

#include "cabinsense_engine.hpp"

#include <android-base/logging.h>
#include <jni.h>

#include <cstdint>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>

namespace {

using aosp::cabinsense::AlertLevel;
using aosp::cabinsense::CabinSenseEngine;
using aosp::cabinsense::ITelemetryListener;
using aosp::cabinsense::MockVehiclePropertyStore;
using aosp::cabinsense::TelemetrySample;

JavaVM* g_jvm = nullptr;
std::mutex g_state_mutex;
// Serializes worker thread launch/join and bridge init/shutdown.
// Lock order: g_worker_lifecycle_mutex -> g_state_mutex. Never acquired by g_worker.
std::mutex g_worker_lifecycle_mutex;
std::shared_ptr<MockVehiclePropertyStore> g_store;
std::shared_ptr<CabinSenseEngine> g_engine;
std::thread g_worker;

class JniTelemetryListener final : public ITelemetryListener {
public:
    JniTelemetryListener(jobject global_listener, jmethodID on_alert_method)
        : m_global_listener(global_listener),
          m_on_alert_method(on_alert_method) {}

    ~JniTelemetryListener() override {
        if (g_jvm == nullptr || m_global_listener == nullptr) {
            return;
        }
        JNIEnv* env = nullptr;
        bool attached = false;
        const jint get_env_status =
            g_jvm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6);
        if (get_env_status == JNI_EDETACHED) {
            if (g_jvm->AttachCurrentThread(&env, nullptr) != JNI_OK) {
                LOG(ERROR) << "CabinSenseJNI: failed to attach thread for DeleteGlobalRef";
                return;
            }
            attached = true;
        } else if (get_env_status != JNI_OK) {
            LOG(ERROR) << "CabinSenseJNI: GetEnv failed in destructor: " << get_env_status;
            return;
        }
        env->DeleteGlobalRef(m_global_listener);
        m_global_listener = nullptr;
        if (attached) {
            g_jvm->DetachCurrentThread();
        }
    }

    JniTelemetryListener(const JniTelemetryListener&) = delete;
    JniTelemetryListener& operator=(const JniTelemetryListener&) = delete;

    void onTelemetry(const TelemetrySample& sample) override {
        if (g_jvm == nullptr || m_global_listener == nullptr || m_on_alert_method == nullptr) {
            return;
        }
        JNIEnv* env = nullptr;
        bool attached = false;
        const jint get_env_status =
            g_jvm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6);
        if (get_env_status == JNI_EDETACHED) {
            if (g_jvm->AttachCurrentThread(&env, nullptr) != JNI_OK) {
                LOG(ERROR) << "CabinSenseJNI: AttachCurrentThread failed";
                return;
            }
            attached = true;
        } else if (get_env_status != JNI_OK) {
            return;
        }

        env->CallVoidMethod(
            m_global_listener, m_on_alert_method, static_cast<jint>(sample.alert_level));
        if (env->ExceptionCheck()) {
            env->ExceptionDescribe();
            env->ExceptionClear();
        }

        if (attached) {
            g_jvm->DetachCurrentThread();
        }
    }

private:
    jobject m_global_listener;
    jmethodID m_on_alert_method;
};

std::shared_ptr<JniTelemetryListener> g_listener;

void joinWorkerLockedByLifecycle() {
    std::thread worker_to_join;
    {
        std::lock_guard<std::mutex> lock(g_state_mutex);
        worker_to_join = std::move(g_worker);
    }
    if (worker_to_join.joinable()) {
        worker_to_join.join();
    }
}

void shutdownBridgeLockedByLifecycle() {
    joinWorkerLockedByLifecycle();

    std::shared_ptr<CabinSenseEngine> engine_to_drop;
    std::shared_ptr<JniTelemetryListener> listener_to_drop;
    std::shared_ptr<MockVehiclePropertyStore> store_to_drop;
    {
        std::lock_guard<std::mutex> lock(g_state_mutex);
        engine_to_drop = std::move(g_engine);
        listener_to_drop = std::move(g_listener);
        store_to_drop = std::move(g_store);
    }
    if (engine_to_drop && listener_to_drop) {
        engine_to_drop->unsubscribe(listener_to_drop.get());
    }
    // Shared pointers drop outside g_state_mutex (DeleteGlobalRef safe).
}

void nativeInit(JNIEnv* env, jobject /*thiz*/, jobject callback_obj) {
    if (callback_obj == nullptr) {
        return;
    }
    jclass cls = env->GetObjectClass(callback_obj);
    if (cls == nullptr) {
        if (env->ExceptionCheck()) {
            env->ExceptionClear();
        }
        return;
    }
    jmethodID on_alert = env->GetMethodID(cls, "onAlertLevel", "(I)V");
    env->DeleteLocalRef(cls);
    if (on_alert == nullptr) {
        if (env->ExceptionCheck()) {
            env->ExceptionClear();
        }
        LOG(ERROR) << "CabinSenseJNI: missing void onAlertLevel(int) method on listener";
        return;
    }

    std::lock_guard<std::mutex> lifecycle_lock(g_worker_lifecycle_mutex);
    shutdownBridgeLockedByLifecycle();

    jobject global_ref = env->NewGlobalRef(callback_obj);
    if (global_ref == nullptr) {
        return;
    }

    std::lock_guard<std::mutex> lock(g_state_mutex);
    g_store = std::make_shared<MockVehiclePropertyStore>();
    g_engine = std::make_shared<CabinSenseEngine>(g_store);
    g_listener = std::make_shared<JniTelemetryListener>(global_ref, on_alert);
    g_engine->subscribe(g_listener);
}

jint nativeIngestSample(
    JNIEnv* /*env*/, jobject /*thiz*/, jlong timestamp_ms, jfloat temp_c, jfloat speed_kph) {
    std::shared_ptr<CabinSenseEngine> engine;
    {
        std::lock_guard<std::mutex> lock(g_state_mutex);
        engine = g_engine;
    }
    if (!engine) {
        return 0;
    }
    const TelemetrySample sample{
        static_cast<std::uint64_t>(timestamp_ms),
        0,
        static_cast<float>(temp_c),
        static_cast<float>(speed_kph),
    };
    const AlertLevel level = engine->ingestSample(sample);
    return static_cast<jint>(aosp::cabinsense::toInt32(level));
}

void nativeSimulateAsyncBurst(JNIEnv* /*env*/, jobject /*thiz*/) {
    std::lock_guard<std::mutex> lifecycle_lock(g_worker_lifecycle_mutex);
    joinWorkerLockedByLifecycle();

    std::shared_ptr<CabinSenseEngine> engine;
    {
        std::lock_guard<std::mutex> lock(g_state_mutex);
        engine = g_engine;
        if (!engine) {
            return;
        }
        // Native worker thread triggers JVM callback via AttachCurrentThread.
        // Holds its own shared_ptr copy so g_state_mutex is never held during notify().
        // g_worker is guaranteed non-joinable here under g_worker_lifecycle_mutex.
        g_worker = std::thread([engine]() {
            const TelemetrySample critical{1000U, 0, 46.0f, 110.0f};
            (void)engine->ingestSample(critical);
        });
    }
}

void nativeShutdown(JNIEnv* /*env*/, jobject /*thiz*/) {
    std::lock_guard<std::mutex> lifecycle_lock(g_worker_lifecycle_mutex);
    shutdownBridgeLockedByLifecycle();
}

const JNINativeMethod kMethods[] = {
    {"nativeInit", "(Lcom/android/server/cabinsense/CabinSenseNativeBridge$Listener;)V",
     reinterpret_cast<void*>(nativeInit)},
    {"nativeIngestSample", "(JFF)I", reinterpret_cast<void*>(nativeIngestSample)},
    {"nativeSimulateAsyncBurst", "()V", reinterpret_cast<void*>(nativeSimulateAsyncBurst)},
    {"nativeShutdown", "()V", reinterpret_cast<void*>(nativeShutdown)},
};

} // namespace

JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void* /*reserved*/) {
    g_jvm = vm;
    JNIEnv* env = nullptr;
    if (vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK) {
        return JNI_ERR;
    }
    jclass cls = env->FindClass("com/android/server/cabinsense/CabinSenseNativeBridge");
    if (cls == nullptr) {
        return JNI_ERR;
    }
    const jint rc = env->RegisterNatives(
        cls, kMethods, static_cast<jint>(sizeof(kMethods) / sizeof(kMethods[0])));
    env->DeleteLocalRef(cls);
    return rc == JNI_OK ? JNI_VERSION_1_6 : JNI_ERR;
}
