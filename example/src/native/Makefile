NDK ?= $(ANDROID_NDK_HOME)
API ?= 21

CC = clang
CFLAGS = -shared -fPIC -Wall -Wextra -pedantic

ifeq ($(ARCH),armv7)
    TARGET = armv7a-linux-androideabi
    ABI = armeabi-v7a
endif

ifeq ($(ARCH),arm64)
    TARGET = aarch64-linux-android
    ABI = arm64-v8a
endif

ifeq ($(ARCH),x86)
    TARGET = i686-linux-android
    ABI = x86
endif

ifeq ($(ARCH),x86_64)
    TARGET = x86_64-linux-android
    ABI = x86_64
endif

TOOLCHAIN = $(NDK)/toolchains/llvm/prebuilt/linux-x86_64
CC := $(TOOLCHAIN)/bin/$(TARGET)$(API)-clang

OUTDIR = lib/$(ABI)
OUT = $(OUTDIR)/libtest.so

all: $(OUT)

$(OUT): main.c
	mkdir -p $(OUTDIR)
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -rf lib