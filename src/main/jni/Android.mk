LOCAL_PATH := $(call my-dir)
MAIN_LOCAL_PATH := $(call my-dir)

# ============================================================================ #
include $(CLEAR_VARS)
LOCAL_MODULE := libcurl
LOCAL_SRC_FILES := curl/curl-android-$(TARGET_ARCH_ABI)/lib/libcurl.a
include $(PREBUILT_STATIC_LIBRARY)
# ============================================================================ #
include $(CLEAR_VARS)
LOCAL_MODULE := libssl
LOCAL_SRC_FILES := curl/openssl-android-$(TARGET_ARCH_ABI)/lib/libssl.a
include $(PREBUILT_STATIC_LIBRARY)
# ============================================================================ #
include $(CLEAR_VARS)
LOCAL_MODULE := libcrypto
LOCAL_SRC_FILES := curl/openssl-android-$(TARGET_ARCH_ABI)/lib/libcrypto.a
include $(PREBUILT_STATIC_LIBRARY)

# ============================================================================#
# ============================================================================
include $(CLEAR_VARS)
LOCAL_MODULE            := libdobby
LOCAL_SRC_FILES         := IL2CppSDKGenerator/Dobby/libraries/$(TARGET_ARCH_ABI)/libdobby.a
LOCAL_EXPORT_C_INCLUDES := $(LOCAL_PATH)/IL2CppSDKGenerator/Dobby/
include $(PREBUILT_STATIC_LIBRARY)

# ============================================================================ #
include $(CLEAR_VARS)
LOCAL_MODULE := libfoxcheats
LOCAL_SRC_FILES := foxcheats/libs/$(TARGET_ARCH_ABI)/libfoxcheats.a
include $(PREBUILT_STATIC_LIBRARY)
# ============================================================================#

include $(CLEAR_VARS)
LOCAL_MODULE    := libctorHook
LOCAL_SRC_FILES := ctorHook/libs/$(TARGET_ARCH_ABI)/libctorHook.a
include $(PREBUILT_STATIC_LIBRARY)

include $(CLEAR_VARS)

# ============================================================================

# ============================================================================#

# ============================================================================#
# Your existing code remains unchanged above this point

# ============================================================================#
include $(CLEAR_VARS)
LOCAL_MODULE := libxhook
LOCAL_SRC_FILES := \
    SDK/Xhook/xhook.c \
    SDK/Xhook/xh_core.c \
    SDK/Xhook/xh_jni.c \
    SDK/Xhook/xh_elf.c \
    SDK/Xhook/xh_log.c \
    SDK/Xhook/xh_util.c \
    SDK/Xhook/xh_version.c

LOCAL_C_INCLUDES := $(LOCAL_PATH)/SDK/Xhook
LOCAL_EXPORT_C_INCLUDES := $(LOCAL_PATH)/SDK/Xhook
include $(BUILD_STATIC_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE           := nets
LOCAL_CFLAGS           := -Wno-error=format-security -fvisibility=hidden -ffunction-sections -fdata-sections -w
LOCAL_CFLAGS           += -fstack-protector-strong -D_FORTIFY_SOURCE=2
LOCAL_CFLAGS           += -fno-rtti -fno-exceptions -fpermissive
LOCAL_ASFLAGS          += -DDRIVE_CA_FILE='"$(LOCAL_PATH)/Assets/drive-ca.pem"'
LOCAL_CPPFLAGS         := -Wno-error=format-security -fvisibility=hidden -ffunction-sections -fdata-sections -w -Werror -s -std=c++17
LOCAL_CPPFLAGS         += -fstack-protector-strong -D_FORTIFY_SOURCE=2
LOCAL_CPPFLAGS         += -Wno-error=c++11-narrowing -fms-extensions -fno-rtti -fno-exceptions -fpermissive
LOCAL_CPPFLAGS         += -DETHNIR_LITE=1
LOCAL_ASFLAGS          += -DLITE_BODY_FILE='"$(LOCAL_PATH)/Assets/lite-body.ttf"'
LOCAL_ASFLAGS          += -DLITE_ICONS_FILE='"$(LOCAL_PATH)/Assets/lite-icons.ttf"'
LOCAL_ASFLAGS          += -DLITE_TITLE_FILE='"$(LOCAL_PATH)/Assets/lite-title.otf"'


LOCAL_LDFLAGS          += -Wl,--gc-sections,--strip-all,--exclude-libs,ALL,-z,relro,-z,now,-z,noexecstack
LOCAL_LDFLAGS          += -Wl,--version-script,$(LOCAL_PATH)/Security/exports.map -llog
LOCAL_LDFLAGS          += -Wl,-z,max-page-size=16384 -Wl,-z,common-page-size=16384
LOCAL_ARM_MODE         := arm
LOCAL_LDLIBS           := -llog -landroid -lEGL -lGLESv3 -lGLESv2 -lGLESv1_CM -lz

LOCAL_C_INCLUDES       += $(LOCAL_PATH)
FILE_LIST              := $(wildcard $(LOCAL_PATH)/ImGui/*.c $(LOCAL_PATH)/ImGui/*.cc $(LOCAL_PATH)/ImGui/*.cpp $(LOCAL_PATH)/ImGui/*.cxx)
FILE_LIST              += $(wildcard $(LOCAL_PATH)/IL2CppSDKGenerator/IL2Cpp/*.c*)
FILE_LIST              += $(wildcard $(LOCAL_PATH)/IL2CppSDKGenerator/KittyMemory/*.c*)
FILE_LIST              += $(wildcard $(LOCAL_PATH)/System/Texture/*.c*)
FILE_LIST              += $(wildcard $(LOCAL_PATH)/*.c*)
FILE_LIST              += $(LOCAL_PATH)/System/Audio/DriveMusic.cpp
FILE_LIST              += $(LOCAL_PATH)/System/Audio/SpotifyWindow.cpp
FILE_LIST              += $(LOCAL_PATH)/Lite/WidgetBindings.cpp
FILE_LIST              += $(LOCAL_PATH)/Lite/FrostedSidebar.cpp
FILE_LIST              += $(LOCAL_PATH)/Lite/SessionVideo.cpp
FILE_LIST              += $(LOCAL_PATH)/Security/LicenseRuntime.cpp
FILE_LIST              += $(LOCAL_PATH)/System/Hooks/Hitbox.cpp
FILE_LIST              += $(LOCAL_PATH)/System/Hooks/CurrencyDisplay.cpp
FILE_LIST              += $(LOCAL_PATH)/System/Hooks/GunsmithCamos.cpp
FILE_LIST              += $(LOCAL_PATH)/System/Hooks/ProfileDisplay.cpp
FILE_LIST              += $(LOCAL_PATH)/System/Hooks/ProfileRank.cpp
FILE_LIST              += $(LOCAL_PATH)/System/Hooks/ProfileInvite.cpp
FILE_LIST              += $(LOCAL_PATH)/Skin/ThrowableSkins.cpp
FILE_LIST              += $(LOCAL_PATH)/System/Hooks/ProfileStreak.cpp
FILE_LIST              += $(LOCAL_PATH)/Trigger/TriggerRuntime.cpp
FILE_LIST              += $(LOCAL_PATH)/Trigger/TriggerCompatibility.cpp
FILE_LIST              += $(LOCAL_PATH)/Trigger/NativeProfile.cpp
FILE_LIST              += $(LOCAL_PATH)/Trigger/NativeDriver.cpp
FILE_LIST              += $(LOCAL_PATH)/Trigger/NativeQueries.cpp
FILE_LIST              := $(filter-out $(LOCAL_PATH)/ImGui/WizModel.cpp $(LOCAL_PATH)/ImGui/WizMotion.cpp $(LOCAL_PATH)/ImGui/AnimeArtwork.cpp $(LOCAL_PATH)/ImGui/custom_widgets.cpp,$(FILE_LIST))

LOCAL_SRC_FILES        := $(FILE_LIST:$(LOCAL_PATH)/%=%) \
                              Substrate/hde64.c \
                              Substrate/SubstrateDebug.cpp \
                              Substrate/SubstrateHook.cpp \
                              Substrate/SubstratePosixMemory.cpp \
                              Substrate/And64InlineHook.cpp \
                              AstralPrtctn/md5.cpp \
                              Assets/LiteFonts.S \
                              Assets/DriveCA.S
                              
LOCAL_LDLIBS := -llog -landroid
FILE_LIST := $(wildcard $(LOCAL_PATH)/libzip/*.c)
LOCAL_SRC_FILES += $(FILE_LIST:$(LOCAL_PATH)/%=%)

LOCAL_C_INCLUDES := $(LOCAL_PATH)/curl/curl-android-$(TARGET_ARCH_ABI)/include
LOCAL_C_INCLUDES += $(LOCAL_PATH)/curl/openssl-android-$(TARGET_ARCH_ABI)/include
LOCAL_C_INCLUDES += $(LOCAL_PATH)/libzip

LOCAL_LDLIBS           := -llog -landroid -ldl -lz -lEGL -lGLESv2 -lGLESv3
LOCAL_STATIC_LIBRARIES := libcurl libssl libcrypto libdobby libfoxcheats libxhook libctorHook

LOCAL_CPP_FEATURES                      := exceptions
LOCAL_C_INCLUDES := $(LOCAL_PATH)/curl/curl-android-$(TARGET_ARCH_ABI)/include
LOCAL_C_INCLUDES += $(LOCAL_PATH)/curl/openssl-android-$(TARGET_ARCH_ABI)/include

LOCAL_C_INCLUDES += $(LOCAL_PATH)/foxcheats
LOCAL_C_INCLUDES += $(LOCAL_PATH)/foxcheats/includes

                     
include $(BUILD_SHARED_LIBRARY)
$(LOCAL_OBJS_DIR)/Assets/LiteFonts.o: $(LOCAL_PATH)/Assets/lite-body.ttf $(LOCAL_PATH)/Assets/lite-title.otf $(LOCAL_PATH)/Assets/lite-icons.ttf
# ============================================================================
