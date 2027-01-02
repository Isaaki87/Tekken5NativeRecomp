set -e
. /mnt/c/Users/isaac/AppData/Local/Temp/claude/s/970591960425/scratchpad/llvm_common.sh
NDK=~/t4-android/android-ndk-r30
cd $L
t0=$(date +%s)
cmake -S $S/llvm -B android "${COMMON[@]}" \
 -DCMAKE_TOOLCHAIN_FILE=$NDK/build/cmake/android.toolchain.cmake -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-29 -DANDROID_STL=c++_static \
 -DLLVM_HOST_TRIPLE=aarch64-none-linux-android29 -DLLVM_NATIVE_TOOL_DIR=$L/host/bin \
 -DCMAKE_EXE_LINKER_FLAGS="-static -Wl,-z,max-page-size=16384" > android-configure.log 2>&1 || { tail -40 android-configure.log; exit 1; }
echo "[android] configured in $(( $(date +%s) - t0 )) s"
ninja -C android llvm-driver 2>&1 | grep -E "error|FAILED|ninja: build stopped" -A6 | head -60 || true
ls -l android/bin/ | head
file android/bin/llvm 2>/dev/null || true
echo "[android] total $(( $(date +%s) - t0 )) s"
