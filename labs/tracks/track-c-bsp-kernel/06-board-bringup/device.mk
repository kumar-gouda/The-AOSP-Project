# Generic ARM64 / QTI-style SoC Bring-Up Device Makefile template (illustrative only)
PRODUCT_NAME := aosp_generic_soc_custom
PRODUCT_DEVICE := custom_generic_soc
PRODUCT_BRAND := Android
PRODUCT_MODEL := AOSP Custom Reference Device
PRODUCT_MANUFACTURER := CustomOEM

# Inherit from core AOSP device configurations.
# Note: full_base_telephony.mk is a generic phone template (illustrative SoC bring-up).
# For an AAOS target, inherit car_base.mk (from packages/services/Car/car_product/build/)
# or base your product on an AAOS Cuttlefish config (e.g., aosp_cf_x86_64_auto) since many
# AAOS devices do not ship a telephony stack.
$(call inherit-product, $(SRC_TARGET_DIR)/product/core_64_bit.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/full_base_telephony.mk)

# Include CabinSense HAL service binary and optional AAOS HMI/RRO packages
PRODUCT_PACKAGES += \
    android.hardware.cabinsense-service \
    CabinSenseHmiApp \
    CabinSenseHmiRRO

# Device overlays
DEVICE_PACKAGE_OVERLAYS += device/custom/generic_soc/overlay
