#pragma once

#include <cstdint>

namespace aosp::cabinsense {

// Official AAOS VehicleProperty ID bit layout (source.android.com):
//   bits [31:28] VehiclePropertyGroup (0xF0000000)
//   bits [27:24] VehicleArea          (0x0F000000)
//   bits [23:16] VehiclePropertyType  (0x00FF0000)
//   bits [15:0]  Unique property ID   (0x0000FFFF; vendor range 0x0100..0xFFFF)
namespace vhal_bits {

constexpr std::uint32_t kGroupMask  = 0xF0000000U;
constexpr std::uint32_t kAreaMask   = 0x0F000000U;
constexpr std::uint32_t kTypeMask   = 0x00FF0000U;
constexpr std::uint32_t kIdMask     = 0x0000FFFFU;

constexpr std::uint32_t kGroupSystem = 0x10000000U;
constexpr std::uint32_t kGroupVendor = 0x20000000U;

constexpr std::uint32_t kAreaGlobal  = 0x01000000U;

constexpr std::uint32_t kTypeInt32   = 0x00400000U;

} // namespace vhal_bits

constexpr std::int32_t makePropertyId(
    std::uint32_t group,
    std::uint32_t area,
    std::uint32_t type,
    std::uint32_t unique_id) noexcept {
    return static_cast<std::int32_t>(
        (group & vhal_bits::kGroupMask) |
        (area & vhal_bits::kAreaMask) |
        (type & vhal_bits::kTypeMask) |
        (unique_id & vhal_bits::kIdMask));
}

constexpr std::uint32_t extractGroup(std::int32_t prop_id) noexcept {
    return static_cast<std::uint32_t>(prop_id) & vhal_bits::kGroupMask;
}

constexpr std::uint32_t extractArea(std::int32_t prop_id) noexcept {
    return static_cast<std::uint32_t>(prop_id) & vhal_bits::kAreaMask;
}

constexpr std::uint32_t extractType(std::int32_t prop_id) noexcept {
    return static_cast<std::uint32_t>(prop_id) & vhal_bits::kTypeMask;
}

constexpr std::uint32_t extractUniqueId(std::int32_t prop_id) noexcept {
    return static_cast<std::uint32_t>(prop_id) & vhal_bits::kIdMask;
}

// Custom CabinSense vendor VHAL property: global INT32 driver alert level.
constexpr std::int32_t kVendorDriverAlertLevel = makePropertyId(
    vhal_bits::kGroupVendor,
    vhal_bits::kAreaGlobal,
    vhal_bits::kTypeInt32,
    0x0101U);

static_assert(kVendorDriverAlertLevel == 0x21400101,
              "VENDOR_DRIVER_ALERT_LEVEL bit composition mismatch");
static_assert(extractGroup(kVendorDriverAlertLevel) == vhal_bits::kGroupVendor,
              "Property group must be VENDOR");
static_assert(extractArea(kVendorDriverAlertLevel) == vhal_bits::kAreaGlobal,
              "Property area must be GLOBAL");
static_assert(extractType(kVendorDriverAlertLevel) == vhal_bits::kTypeInt32,
              "Property type must be INT32");
static_assert(extractUniqueId(kVendorDriverAlertLevel) == 0x0101U,
              "Property unique ID must be 0x0101");

} // namespace aosp::cabinsense
