ifndef TRUSTZONE_CUSTOM_BUILD_PATH
$(error TRUSTZONE_CUSTOM_BUILD_PATH is not defined)
endif

TRUSTZONE_ROOT_DIR := $(PWD)
TRUSTZONE_ALL_SECURE_OS :=
TRUSTZONE_modules_to_install :=
TRUSTZONE_modules_to_check :=

include $(TRUSTZONE_CUSTOM_BUILD_PATH)/project_config.mk
# FIXME
include $(TRUSTZONE_CUSTOM_BUILD_PATH)/common_config.mk

# ATF only
ifdef MTK_ATF_VERSION
include $(TRUSTZONE_CUSTOM_BUILD_PATH)/atf_only_config.mk
TRUSTZONE_ALL_SECURE_OS += $(my_secure_os)
endif

# Trustonic
ifdef TRUSTONIC_TEE_VERSION
ifneq ($(wildcard $(MTK_PATH_SOURCE)/trustzone/trustonic/source),)
include $(TRUSTZONE_CUSTOM_BUILD_PATH)/tee_config.mk
TRUSTZONE_ALL_SECURE_OS += $(my_secure_os)
TRUSTZONE_modules_to_check += $(TEE_modules_to_check)
endif
endif

# Microtrust
ifdef MICROTRUST_TEE_VERSION
ifneq ($(wildcard $(MTK_PATH_SOURCE)/trustzone/microtrust/source),)
include $(TRUSTZONE_CUSTOM_BUILD_PATH)/microtrust_config.mk
TRUSTZONE_ALL_SECURE_OS += $(my_secure_os)
TRUSTZONE_modules_to_check += $(MICROTRUST_modules_to_check)
endif
endif

# In-house
#my_secure_os_variant := wv
#include $(TRUSTZONE_CUSTOM_BUILD_PATH)/in_house_config.mk
#TRUSTZONE_ALL_SECURE_OS += $(my_secure_os)


# current project
TRUSTZONE_IMPL :=
ifeq ($(MTK_IN_HOUSE_TEE_SUPPORT),yes)
  ifeq ($(MTK_IN_HOUSE_TEE_FORCE_32_SUPPORT),yes)
    TRUSTZONE_IMPL := mtee32
  else
    TRUSTZONE_IMPL := mtee
  endif
else ifeq ($(TRUSTONIC_TEE_SUPPORT),yes)
    TRUSTZONE_IMPL := tbase
    TRUSTZONE_modules_to_install += $(TEE_modules_to_install)
else ifeq ($(MICROTRUST_TEE_SUPPORT),yes)
    TRUSTZONE_IMPL := teeid
    TRUSTZONE_modules_to_install += $(MICROTRUST_modules_to_install)
else ifeq ($(MTK_GOOGLE_TRUSTY_SUPPORT),yes)
    TRUSTZONE_IMPL := trusty
else ifeq ($(TRUSTKERNEL_TEE_SUPPORT),yes)
    TRUSTZONE_IMPL := tkcored
else ifeq ($(WATCHDATA_TEE_SUPPORT),yes)
    TRUSTZONE_IMPL := watchdata
else
    TRUSTZONE_IMPL := no
endif
ifdef TRUSTZONE_IMPL
my_secure_os := $(TRUSTZONE_IMPL)
ifeq ($(TARGET_ARCH),arm64)
my_secure_os_built := $(call module-built-files,tee_$(my_secure_os).img$(TARGET_2ND_ARCH_MODULE_SUFFIX))
else
my_secure_os_built := $(call module-built-files,tee_$(my_secure_os).img)
endif
include $(CLEAR_VARS)
LOCAL_MODULE := tee.img
LOCAL_PREBUILT_MODULE_FILE := $(my_secure_os_built)
LOCAL_MODULE_CLASS := ETC
LOCAL_MODULE_OWNER := mtk
LOCAL_PROPRIETARY_MODULE := true
LOCAL_MODULE_PATH := $(PRODUCT_OUT)
LOCAL_MULTILIB := 32
include $(BUILD_PREBUILT)
TRUSTZONE_modules_to_install += $(LOCAL_INSTALLED_MODULE)
endif

# common HAL
include $(TRUSTZONE_CUSTOM_BUILD_PATH)/hal_config.mk

TEE_HAL_modules_to_check := $(call module-built-files,$(TEE_HAL_SRC_MODULES))
#TEE_HAL_modules_to_install := $(call module-installed-files,$(TEE_HAL_SRC_MODULES))
ALL_DEFAULT_INSTALLED_MODULES += $(TRUSTZONE_modules_to_install)
ifeq ($(RELEASE_BRM),yes)
ALL_DEFAULT_INSTALLED_MODULES += $(TRUSTZONE_modules_to_check)
ALL_DEFAULT_INSTALLED_MODULES += $(TEE_HAL_modules_to_check)
#ALL_DEFAULT_INSTALLED_MODULES += $(TEE_HAL_modules_to_install)
endif

.PHONY: trustzone check-trustzone
trustzone: $(TRUSTZONE_modules_to_install)
#trustzone: $(TEE_HAL_modules_to_install)
check-trustzone: $(call module-built-files,$(foreach my_secure_os,$(TRUSTZONE_ALL_SECURE_OS),tee_$(my_secure_os).img))
check-trustzone: $(TRUSTZONE_modules_to_check)
check-trustzone: $(TEE_HAL_modules_to_check)
#check-trustzone: $(TEE_HAL_modules_to_install)
