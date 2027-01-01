LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)
# The name of your mod: mymod makes libmymod.so. Change FILE_NAME in src/mymod.c with it.
LOCAL_MODULE    := mymod
LOCAL_SRC_FILES := ../src/mymod.c ../src/lib/mod.c ../src/lib/il2.c ../src/lib/inlineHook.c ../src/lib/relocate.c
LOCAL_CFLAGS    := -O2 -fvisibility=hidden -funwind-tables
LOCAL_LDLIBS    := -llog -lm -ldl
include $(BUILD_SHARED_LIBRARY)
