# input:
# my_secure_os or TRUSTZONE_IMPL
# my_secure_os_protect_cfg or TRUSTZONE_IMG_PROTECT_CFG
# TARGET_BUILD_VARIANT or ATF_DEBUG_ENABLE
# MTK_ATF_VERSION
# ARCH_MTK_PLATFORM
# output:
# ATF_COMP_IMAGE_NAME

include $(CLEAR_VARS)
LOCAL_MODULE := atf_$(my_secure_os).img
LOCAL_MODULE_CLASS := ETC
LOCAL_MODULE_OWNER := mtk
LOCAL_PROPRIETARY_MODULE := true
LOCAL_UNINSTALLABLE_MODULE := true
LOCAL_MULTILIB := 32
intermediates := $(call local-intermediates-dir)
my_atf_intermediates := $(intermediates)/ATF
ATF_COMP_IMAGE_NAME := $(my_atf_intermediates)/bin/$(ARCH_MTK_PLATFORM)_atf.img
LOCAL_PREBUILT_MODULE_FILE := $(ATF_COMP_IMAGE_NAME)
include $(BUILD_PREBUILT)


ifndef my_secure_os
  ifdef TRUSTZONE_IMPL
    my_secure_os := $(TRUSTZONE_IMPL)
  else
    $(error my_secure_os is not defined)
  endif
endif
ifndef my_secure_os_protect_cfg
  ifdef TRUSTZONE_IMG_PROTECT_CFG
    my_secure_os_protect_cfg := $(TRUSTZONE_IMG_PROTECT_CFG)
  else
    $(error my_secure_os_protect_cfg is not defined)
  endif
endif

ifeq ($(TARGET_BUILD_VARIANT),eng)
  ATF_DEBUG_ENABLE := 1
  ATF_INSTALL_MODE_LC := debug
  TARGET_BUILD_VARIANT_ENG := 1
  TARGET_BUILD_VARIANT_USERDEBUG :=0
else ifeq ($(TARGET_BUILD_VARIANT),userdebug)
  ATF_DEBUG_ENABLE := 1
  ATF_INSTALL_MODE_LC := debug
  TARGET_BUILD_VARIANT_ENG := 0
  TARGET_BUILD_VARIANT_USERDEBUG :=1
else
  ATF_DEBUG_ENABLE := 1
  ATF_INSTALL_MODE_LC := debug
  TARGET_BUILD_VARIANT_ENG := 0
  TARGET_BUILD_VARIANT_USERDEBUG :=0
endif

### CUSTOMIZTION FILES ###
PART_DEFAULT_MEMADDR := 0xFFFFFFFF

ifndef MTK_ATF_VERSION
  $(error MTK_ATF_VERSION is not defined)
endif

ifndef ATF_BUILD_PATH
ATF_BUILD_PATH := vendor/mediatek/proprietary/trustzone/atf/$(MTK_ATF_VERSION)
endif
ATF_ADDITIONAL_DEPENDENCIES := $(abspath $(TRUSTZONE_PROJECT_MAKEFILE) $(TRUSTZONE_CUSTOM_BUILD_PATH)/common_config.mk $(TRUSTZONE_CUSTOM_BUILD_PATH)/atf_config.mk)


ATF_RAW_IMAGE_NAME := $(my_atf_intermediates)/$(ATF_INSTALL_MODE_LC)/bl31.bin
ATF_RAW_SYMBOL_NAME := $(my_atf_intermediates)/$(ATF_INSTALL_MODE_LC)/bl31/bl31.elf
ATF_COMP_SYMBOL_NAME := $(TARGET_OUT_UNSTRIPPED)/obj/ATF/$(LOCAL_MODULE)/bl31.elf
ATF_TEMP_PADDING_FILE := $(my_atf_intermediates)/bin/$(ARCH_MTK_PLATFORM)_atf_$(ATF_INSTALL_MODE_LC)_pad.txt
ATF_DRAM_TEMP_PADDING_FILE := $(my_atf_intermediates)/bin/$(ARCH_MTK_PLATFORM)_atf_dram_$(ATF_INSTALL_MODE_LC)_pad.txt
ATF_TEMP_CFG_FILE := $(my_atf_intermediates)/bin/img_hdr_atf.cfg
ATF_SIGNED_IMAGE_NAME := $(my_atf_intermediates)/bin/$(ARCH_MTK_PLATFORM)_atf_$(ATF_INSTALL_MODE_LC)_signed.img
ATF_PADDING_IMAGE_NAME := $(my_atf_intermediates)/bin/$(ARCH_MTK_PLATFORM)_atf_$(ATF_INSTALL_MODE_LC)_pad.img
ATF_DRAM_IMAGE_NAME := $(my_atf_intermediates)/bin/dram_atf.img
ATF_DRAM_PADDING_IMAGE_NAME := $(my_atf_intermediates)/bin/dram_atf_pad.img
ATF_DRAM_MKIMAGE_NAME := $(my_atf_intermediates)/bin/mkimg_dram_atf.img
ATF_SRAM_IMAGE_NAME := $(my_atf_intermediates)/bin/sram_atf.img
ATF_SRAM_MKIMAGE_NAME := $(my_atf_intermediates)/bin/mkimg_sram_atf.img
ATF_DRAM_TEMP_CFG_FILE := $(my_atf_intermediates)/bin/dram_img_hdr_atf.cfg

ifeq ($(ATF_CROSS_COMPILE),)
#ATF_CROSS_COMPILE := $(abspath $(TARGET_TOOLS_PREFIX))
endif
ATF_GLOBAL_MAKE_OPTION := $(if $(ATF_CROSS_COMPILE),CROSS_COMPILE=$(ATF_CROSS_COMPILE)) BUILD_BASE=$(abspath $(my_atf_intermediates))
ATF_GLOBAL_MAKE_OPTION += DEBUG=$(ATF_DEBUG_ENABLE) PLAT=$(ARCH_MTK_PLATFORM) SECURE_OS=$(my_secure_os)
ATF_GLOBAL_MAKE_OPTION += MACH_TYPE=$(MTK_MACH_TYPE)
ATF_GLOBAL_MAKE_OPTION += ARCH_MTK_PLATFORM=$(ARCH_MTK_PLATFORM)
ATF_GLOBAL_MAKE_OPTION += ATF_ADDITIONAL_DEPENDENCIES="$(ATF_ADDITIONAL_DEPENDENCIES)"
ATF_GLOBAL_MAKE_OPTION += \
  SECURE_DEINT_SUPPORT=$(SECURE_DEINT_SUPPORT) \
  MTK_STACK_PROTECTOR=$(MTK_STACK_PROTECTOR) \
  MTK_ATF_RAM_DUMP=$(MTK_ATF_RAM_DUMP) \
  MTK_ATF_LOG_BUF_SLIM=$(MTK_ATF_LOG_BUF_SLIM) \
  DEBUG_SMC_ID_LOG=$(DEBUG_SMC_ID_LOG) \
  DRAM_EXTENSION_SUPPORT=$(DRAM_EXTENSION_SUPPORT) \
  ATF_BYPASS_DRAM=$(ATF_BYPASS_DRAM) \
  MTK_UFS_SUPPORT=$(MTK_UFS_SUPPORT) \
  MTK_EMMC_SUPPORT=$(MTK_EMMC_SUPPORT) \
  MTK_FIQ_CACHE_SUPPORT=$(MTK_FIQ_CACHE_SUPPORT) \
  MTK_INDIRECT_ACCESS_SUPPORT=$(MTK_INDIRECT_ACCESS_SUPPORT) \
  MTK_ICCS_SUPPORT=$(MTK_ICCS_SUPPORT) \
  MTK_ACAO_SUPPORT=$(MTK_ACAO_SUPPORT) \
  MTK_FPGA_EARLY_PORTING=$(MTK_FPGA_EARLY_PORTING) \
  TARGET_BUILD_VARIANT_ENG=$(TARGET_BUILD_VARIANT_ENG) \
  TARGET_BUILD_VARIANT_USERDEBUG=$(TARGET_BUILD_VARIANT_USERDEBUG) \
  MTK_ATF_ON_DRAM=$(MTK_ATF_ON_DRAM) \
  MCUPM_FW_USE_PARTITION=$(MCUPM_FW_USE_PARTITION) \
  MTK_ASSERTION=$(MTK_ASSERTION) \
  MTK_DRCC=$(MTK_DRCC) \
  MTK_CM_MGR=$(MTK_CM_MGR) \
  MTK_ENABLE_GENIEZONE=$(MTK_ENABLE_GENIEZONE) \
  MTK_GIC_SAVE_REG_CACHE=$(MTK_GIC_SAVE_REG_CACHE) \
  MTK_SMC_ID_MGMT=$(MTK_SMC_ID_MGMT) \
  MTK_DEBUGSYS_LOCK=$(MTK_DEBUGSYS_LOCK) \
  MTK_ENABLE_MPU_HAL_SUPPORT=$(MTK_ENABLE_MPU_HAL_SUPPORT) \
  MTK_DEVMPU_SUPPORT=$(MTK_DEVMPU_SUPPORT) \
  MTK_MT7915_GPIO_PWR_RST=$(MTK_MT7915_GPIO_PWR_RST)

ifeq ($(HW_ASSISTED_COHERENCY),1)
  ATF_GLOBAL_MAKE_OPTION += HW_ASSISTED_COHERENCY=1
  ATF_GLOBAL_MAKE_OPTION += USE_COHERENT_MEM=0
endif

ifneq ($(TRUSTZONE_ROOT_DIR),)
  ATF_GLOBAL_MAKE_OPTION += ROOTDIR=$(TRUSTZONE_ROOT_DIR)
endif

ifneq ($(ATF_MEMBASE),)
  ATF_GLOBAL_MAKE_OPTION += ATF_MEMBASE=$(ATF_MEMBASE)
endif

ifeq ($(my_secure_os),teeid)
  ATF_GLOBAL_MAKE_OPTION += MICROTRUST_TEE_VERSION=$(MICROTRUST_TEE_VERSION)
endif
ifeq ($(my_secure_os),tbase)
  ATF_GLOBAL_MAKE_OPTION += TRUSTONIC_TEE_VERSION=$(TRUSTONIC_TEE_VERSION)
endif


ATF_MAKE_DEPENDENCIES := $(filter-out %/.git %/.gitignore %/.gitattributes,$(shell find $(ATF_BUILD_PATH) -name .git -prune -o -type f | sort))

.KATI_RESTAT: $(ATF_RAW_IMAGE_NAME)
$(ATF_RAW_IMAGE_NAME): .KATI_IMPLICIT_OUTPUTS := $(ATF_RAW_SYMBOL_NAME)
$(ATF_RAW_IMAGE_NAME): PRIVATE_MAKE_PATH := $(ATF_BUILD_PATH)
$(ATF_RAW_IMAGE_NAME): PRIVATE_MAKE_OPTION := $(ATF_GLOBAL_MAKE_OPTION)
$(ATF_RAW_IMAGE_NAME): $(ATF_MAKE_DEPENDENCIES) $(ATF_MAKE_OPTION_FILE) $(ATF_ADDITIONAL_DEPENDENCIES)
	@echo ATF build: $@
	$(hide) mkdir -p $(dir $@)
	$(PREBUILT_MAKE_PREFIX)$(MAKE) -r -R -C $(PRIVATE_MAKE_PATH) $(PRIVATE_MAKE_OPTION) TRUSTZONE_PROJECT_MAKEFILE="$(TRUSTZONE_PROJECT_MAKEFILE_FULL_PATH)" all

ifeq ($(DRAM_EXTENSION_SUPPORT), yes)
$(ATF_SRAM_IMAGE_NAME): PRIVATE_SIZE := $(ATF_SRAM_IMG_SIZE)
$(ATF_SRAM_IMAGE_NAME): $(ATF_RAW_IMAGE_NAME)
	@echo ATF split $< to $@
	$(hide) mkdir -p $(dir $@)
	dd if=$< of=$@ bs=$(PRIVATE_SIZE) count=1

else
$(ATF_SRAM_IMAGE_NAME): $(ATF_RAW_IMAGE_NAME)
	@echo ATF build: $@
	$(hide) mkdir -p $(dir $@)
	cp -f $< $@

endif

$(ATF_TEMP_PADDING_FILE): ALIGNMENT := $(TRUSTZONE_ALIGNMENT)
$(ATF_TEMP_PADDING_FILE): MKIMAGE_HDR_SIZE := $(TRUSTZONE_MKIMAGE_HDR_SIZE)
$(ATF_TEMP_PADDING_FILE): RSA_SIGN_HDR_SIZE := $(TRUSTZONE_RSA_SIGN_HDR_SIZE)
$(ATF_TEMP_PADDING_FILE): $(ATF_SRAM_IMAGE_NAME)
	@echo ATF build: $@
	$(hide) mkdir -p $(dir $@)
	$(hide) rm -f $@
	FILE_SIZE=$$(($$(wc -c < "$<")+$(MKIMAGE_HDR_SIZE)+$(RSA_SIGN_HDR_SIZE)));\
	REMAINDER=$$(($${FILE_SIZE} % $(ALIGNMENT)));\
	if [ $${REMAINDER} -ne 0 ]; then dd if=/dev/zero of=$@ bs=$$(($(ALIGNMENT)-$${REMAINDER})) count=1; else touch $@; fi

$(ATF_TEMP_CFG_FILE): PRIVATE_MODE := 0
$(ATF_TEMP_CFG_FILE): PRIVATE_ADDR := $(PART_DEFAULT_MEMADDR)
$(ATF_TEMP_CFG_FILE):
	@echo ATF build: $@
	$(hide) mkdir -p $(dir $@)
	@echo "LOAD_MODE = $(PRIVATE_MODE)" > $@
	@echo "NAME = atf" >> $@
	@echo "LOAD_ADDR = $(PRIVATE_ADDR)" >> $@

$(ATF_DRAM_TEMP_CFG_FILE): PRIVATE_MODE := -1
$(ATF_DRAM_TEMP_CFG_FILE): PRIVATE_ADDR := $(ATF_DRAM_START_ADDR)
$(ATF_DRAM_TEMP_CFG_FILE):
	@echo ATF build: $@
	$(hide) mkdir -p $(dir $@)
	@echo "LOAD_MODE = $(PRIVATE_MODE)" > $@
	@echo "NAME = atf_dram" >> $@
	@echo "LOAD_ADDR = $(PRIVATE_ADDR)" >> $@

$(ATF_PADDING_IMAGE_NAME): $(ATF_SRAM_IMAGE_NAME) $(ATF_TEMP_PADDING_FILE)
	@echo ATF build: $@
	$(hide) mkdir -p $(dir $@)
	$(hide) cat $^ > $@

$(ATF_SIGNED_IMAGE_NAME): ALIGNMENT := $(TRUSTZONE_ALIGNMENT)
$(ATF_SIGNED_IMAGE_NAME): PRIVATE_CFG := $(my_secure_os_protect_cfg)
$(ATF_SIGNED_IMAGE_NAME): PRIVATE_SIZE := $(PART_DEFAULT_MEMADDR)
$(ATF_SIGNED_IMAGE_NAME): $(ATF_PADDING_IMAGE_NAME) $(TRUSTZONE_SIGN_TOOL) $(my_secure_os_protect_cfg)
	@echo ATF build: $@
	$(hide) mkdir -p $(dir $@)
	$(hide) $(TRUSTZONE_SIGN_TOOL) $(PRIVATE_CFG) $< $@ $(PRIVATE_SIZE)
	$(hide) FILE_SIZE=$$(wc -c < "$@");REMAINDER=$$(($${FILE_SIZE} % $(ALIGNMENT)));\
	if [ $${REMAINDER} -ne 0 ]; then echo "[ERROR] File $@ size $${FILE_SIZE} is not $(ALIGNMENT) bytes aligned";exit 1; fi

$(ATF_SRAM_MKIMAGE_NAME): PRIVATE_CFG := $(ATF_TEMP_CFG_FILE)
$(ATF_SRAM_MKIMAGE_NAME): $(ATF_SIGNED_IMAGE_NAME) $(MTK_MKIMAGE_TOOL) $(ATF_TEMP_CFG_FILE)
	@echo ATF build: $@
	$(hide) mkdir -p $(dir $@)
	$(hide) $(MTK_MKIMAGE_TOOL) $< $(PRIVATE_CFG) > $@

ifeq ($(DRAM_EXTENSION_SUPPORT), yes)
$(ATF_DRAM_IMAGE_NAME): PRIVATE_SIZE := $(ATF_SRAM_IMG_SIZE)
$(ATF_DRAM_IMAGE_NAME): $(ATF_RAW_IMAGE_NAME)
	@echo ATF split $< to $@
	$(hide) mkdir -p $(dir $@)
	dd if=$< of=$@ skip=$(PRIVATE_SIZE) bs=1

$(ATF_DRAM_TEMP_PADDING_FILE): ALIGNMENT := $(TRUSTZONE_ALIGNMENT)
$(ATF_DRAM_TEMP_PADDING_FILE): $(ATF_DRAM_IMAGE_NAME)
	@echo ATF build: $@
	$(hide) mkdir -p $(dir $@)
	$(hide) rm -f $@
	FILE_SIZE=$$(($$(wc -c < "$<")));\
	REMAINDER=$$(($${FILE_SIZE} % $(ALIGNMENT)));\
	if [ $${REMAINDER} -ne 0 ]; then dd if=/dev/zero of=$@ bs=$$(($(ALIGNMENT)-$${REMAINDER})) count=1; else touch $@; fi

$(ATF_DRAM_PADDING_IMAGE_NAME): $(ATF_DRAM_IMAGE_NAME) $(ATF_DRAM_TEMP_PADDING_FILE)
	@echo ATF build: $@
	$(hide) mkdir -p $(dir $@)
	$(hide) cat $^ > $@

$(ATF_DRAM_MKIMAGE_NAME): PRIVATE_CFG := $(ATF_DRAM_TEMP_CFG_FILE)
$(ATF_DRAM_MKIMAGE_NAME): $(ATF_DRAM_PADDING_IMAGE_NAME) $(MTK_MKIMAGE_TOOL) $(ATF_DRAM_TEMP_CFG_FILE)
	@echo ATF build: $@
	$(hide) mkdir -p $(dir $@)
	$(MTK_MKIMAGE_TOOL) $< $(PRIVATE_CFG) > $@

endif

$(ATF_COMP_IMAGE_NAME): ALIGNMENT := $(TRUSTZONE_ALIGNMENT)
ifeq ($(DRAM_EXTENSION_SUPPORT), yes)
$(ATF_COMP_IMAGE_NAME): $(ATF_SRAM_MKIMAGE_NAME) $(ATF_DRAM_MKIMAGE_NAME)
else
$(ATF_COMP_IMAGE_NAME): $(ATF_SRAM_MKIMAGE_NAME)
endif
$(ATF_COMP_IMAGE_NAME):
	@echo ATF build: $@
	$(hide) mkdir -p $(dir $@)
	cat $^ > $@
	$(hide) FILE_SIZE=$$(wc -c < "$@");REMAINDER=$$(($${FILE_SIZE} % $(ALIGNMENT)));\
	if [ $${REMAINDER} -ne 0 ]; then echo "[ERROR] File $@ size $${FILE_SIZE} is not $(ALIGNMENT) bytes aligned";exit 1; fi


$(ATF_COMP_SYMBOL_NAME): $(ATF_RAW_SYMBOL_NAME)
	@echo ATF build: $@
	$(hide) mkdir -p $(dir $@)
	cp -f $< $@


$(ATF_COMP_IMAGE_NAME): | $(ATF_COMP_SYMBOL_NAME)

