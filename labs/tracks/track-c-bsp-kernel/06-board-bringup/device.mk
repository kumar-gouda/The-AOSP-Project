# Generic ARM64 / QTI-style SoC Bring-Up Device Makefile template (illustrative only)
PRODUCT_NAME := aosp_generic_soc_custom
PRODUCT_DEVICE := custom_generic_soc
PRODUCT_BRAND := Android
PRODUCT_MODEL := AOSP Custom Reference Device
PRODUCT_MANUFACTURER := CustomOEM

# Inherit from core AOSP device configurations
$(call inherit-product, $(SRC_TARGET_DIR)/product/core_64_bit.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/full_base_telephony.mk)

# Include HAL service binaries and VINTF manifests
PRODUCT_PACKAGES += \
    android.hardware.custom-service

# Device overlays
DEVICE_PACKAGE_OVERLAYS += device/custom/generic_soc/overlay
