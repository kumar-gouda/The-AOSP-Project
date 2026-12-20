package com.android.server.cabinsense;

/**
 * Java counterpart to libcabinsense_jni (wraps native C++17 CabinSenseEngine).
 *
 * Architectural rule: Do NOT use JNI to talk to a @VintfStability AIDL HAL.
 * Use JNI only when reusing native C/C++ libraries (e.g., DSP, ring buffers,
 * legacy middleware). See CabinSenseService.java for direct Java AIDL HAL calls.
 */
public final class CabinSenseNativeBridge {
    public interface Listener {
        void onAlertLevel(int alertLevel);
    }

    static {
        System.loadLibrary("cabinsense_jni");
    }

    public native void nativeInit(Listener listener);
    public native int nativeIngestSample(long timestampMs, float cabinTempC, float speedKph);
    public native void nativeSimulateAsyncBurst();
    public native void nativeShutdown();
}
