#!/bin/sh

CLANG_PREBUILT_BIN=$PREBUILTS_DIR/clang/host/linux-x86/clang-r383902/bin
LINUX_GCC_CROSS_COMPILE_PREBUILTS_BIN=$PREBUILTS_DIR/gcc/linux-x86/aarch64/aarch64-linux-android-4.9/bin

export LD_LIBRARY_PATH=$PREBUILTS_DIR/clang/host/linux-x86/clang-r383902/lib64:$LD_LIBRARY_PATH
export PATH=$CLANG_PREBUILT_BIN:$LINUX_GCC_CROSS_COMPILE_PREBUILTS_BIN:$PATH

# from build.config.mtk.aarch64
make O=out \
    ARCH=arm64 \
    CLANG_TRIPLE=aarch64-linux-gnu- \
    CROSS_COMPILE=aarch64-linux-androidkernel- \
    CC=clang \
    LD=ld.lld \
    NM=llvm-nm \
    OBJCOPY=llvm-objcopy \
    $@ \
    -j$(nproc --all)
