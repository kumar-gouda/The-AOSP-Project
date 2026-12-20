/**
 * @file binder_parcel_demo.cpp
 * @brief Minimal libbinder_ndk AParcel serialization demo (Core c03).
 *
 * Bridges POSIX IPC (shm_producer/shm_consumer) to Android Binder IPC by
 * showing how Binder flattens typed fields into an AParcel buffer before
 * sending them through /dev/binder.
 *
 * Requires Android API 31+ (AParcel_create / AParcel_delete).
 */

#include <android/binder_parcel.h>
#include <android/binder_parcel_utils.h>
#include <android-base/logging.h>

#include <cstdint>
#include <string>

int main(int /*argc*/, char** argv) {
    android::base::InitLogging(argv, android::base::LogdLogger(android::base::MAIN));

    AParcel* parcel = AParcel_create();
    if (parcel == nullptr) {
        LOG(ERROR) << "AParcel_create() failed";
        return 1;
    }

    constexpr int32_t kAlertPropId = 0x21400101;
    constexpr int32_t kAlertLevel = 2;
    const std::string kSource = "CabinSenseDemo";

    binder_status_t status = AParcel_writeInt32(parcel, kAlertPropId);
    if (status == STATUS_OK) status = AParcel_writeInt32(parcel, kAlertLevel);
    if (status == STATUS_OK) status = ::ndk::AParcel_writeString(parcel, kSource);
    if (status != STATUS_OK) {
        LOG(ERROR) << "AParcel write failed: status=" << status;
        AParcel_delete(parcel);
        return 1;
    }

    // Rewind parcel cursor and unmarshal in exact FIFO order.
    status = AParcel_setDataPosition(parcel, 0);
    if (status != STATUS_OK) {
        LOG(ERROR) << "AParcel_setDataPosition failed: status=" << status;
        AParcel_delete(parcel);
        return 1;
    }

    int32_t read_prop = 0;
    int32_t read_level = 0;
    std::string read_source;
    if (AParcel_readInt32(parcel, &read_prop) != STATUS_OK ||
        AParcel_readInt32(parcel, &read_level) != STATUS_OK ||
        ::ndk::AParcel_readString(parcel, &read_source) != STATUS_OK) {
        LOG(ERROR) << "AParcel read failed";
        AParcel_delete(parcel);
        return 1;
    }

    AParcel_delete(parcel);

    LOG(INFO) << "AParcel round-trip OK: prop=0x" << std::hex << read_prop
              << std::dec << " level=" << read_level << " source=" << read_source;
    return (read_prop == kAlertPropId && read_level == kAlertLevel && read_source == kSource)
        ? 0
        : 1;
}
