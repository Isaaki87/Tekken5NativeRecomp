set -e
R="/mnt/c/Users/isaac/Documents/Codex/2026-12-15/Tekken 5 Native Recomp/private/t5-android"
P="/mnt/c/Users/isaac/Documents/Codex/2026-12-15/Tekken 5 Native Recomp/private/t5ext-android/ps2-web-recomp"
NDK=~/t4-android/android-ndk-r30; T=~/t5-android/tools; mkdir -p $T
AND=(-DCMAKE_TOOLCHAIN_FILE=$NDK/build/cmake/android.toolchain.cmake -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-29 -DANDROID_STL=c++_static
     "-DCMAKE_EXE_LINKER_FLAGS=-static -Wl,-z,max-page-size=16384")
PC=(-DCMAKE_CXX_COMPILER=clang++ -DCMAKE_C_COMPILER=clang)
for side in pc android; do
  if [ $side = pc ]; then X=("${PC[@]}"); else X=("${AND[@]}"); fi
  cmake -S "$R" -B $T/$side/t5 -G Ninja -DCMAKE_BUILD_TYPE=Release "-DPS2WR=$P" "${X[@]}" > $T/$side-t5.log 2>&1 || { tail -20 $T/$side-t5.log; exit 1; }
  ninja -C $T/$side/t5 t5disc > $T/$side-t5b.log 2>&1 || { grep -A8 "error\|FAILED" $T/$side-t5b.log | head -40; exit 1; }
  cmake -S "$P" -B $T/$side/ps2wr -G Ninja -DCMAKE_BUILD_TYPE=Release "${X[@]}" > $T/$side-p.log 2>&1 || { tail -20 $T/$side-p.log; exit 1; }
  ninja -C $T/$side/ps2wr eerecomp vurecomp > $T/$side-pb.log 2>&1 || { grep -A8 "error\|FAILED" $T/$side-pb.log | head -40; exit 1; }
  mkdir -p $T/bin-$side; cp $T/$side/t5/t5disc $T/$side/ps2wr/eerecomp $T/$side/ps2wr/vurecomp $T/bin-$side/
done
file $T/bin-android/* | cut -c1-140; ls -l $T/bin-android $T/bin-pc
