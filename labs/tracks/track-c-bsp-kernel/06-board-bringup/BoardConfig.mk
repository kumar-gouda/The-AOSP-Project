# Generic ARM64 / QTI-style SoC Bring-Up BoardConfig template (illustrative only)
# Note: Replace console/hardware/sepolicy values for your actual SoC (e.g., Pixel Tensor uses gs*/ttySAC*).
TARGET_ARCH := arm64
TARGET_ARCH_VARIANT := armv8-a
TARGET_CPU_ABI := arm64-v8a
TARGET_CPU_VARIANT := generic

# Kernel definitions (QTI example; base/pagesize apply to legacy boot header v0-v2)
BOARD_KERNEL_CMDLINE := console=ttyMSM0,115200,n8 androidboot.hardware=qcom
BOARD_KERNEL_BASE := 0x80000000
BOARD_KERNEL_PAGESIZE := 4096

# Dynamic Partitions
BOARD_SUPER_PARTITION_SIZE := 9126805504
BOARD_SUPER_PARTITION_GROUPS := qti_dynamic_partitions
BOARD_QTI_DYNAMIC_PARTITIONS_SIZE := 9122611200
BOARD_QTI_DYNAMIC_PARTITIONS_PARTITION_LIST := system system_ext product vendor

# SELinux
BOARD_VENDOR_SEPOLICY_DIRS += device/custom/generic_soc/sepolicy/vendor
