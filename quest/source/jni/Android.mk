LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)
LOCAL_MODULE    := doggo_loader
LOCAL_LDLIBS    := -llog -lm -ldl
LOCAL_CFLAGS    := -O2 -fvisibility=hidden -funwind-tables -DSRC=\"$(LOCAL_PATH)/../src\"
LOCAL_SRC_FILES := $(addprefix ../src/,loader.c menu.c button.c get.c core.c game.c board.c il2.c inlineHook.c relocate.c)
include $(BUILD_SHARED_LIBRARY)
include $(CLEAR_VARS)
LOCAL_MODULE    := doggoboot
LOCAL_LDLIBS    := -llog -ldl
LOCAL_CFLAGS    := -O2 -fvisibility=hidden -funwind-tables
LOCAL_SRC_FILES := $(addprefix ../src/,boot.c il2.c inlineHook.c relocate.c)
include $(BUILD_SHARED_LIBRARY)
