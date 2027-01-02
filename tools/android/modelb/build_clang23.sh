set -e
NDK=~/t4-android/android-ndk-r30; NP=toolchains/llvm/prebuilt/linux-x86_64
C=~/t5-android/clang23; O=~/t5-android/ndk23
R="/mnt/c/Users/isaac/Documents/Codex/2026-12-15/Tekken 5 Native Recomp/private/t5-android"
ISOUS="/mnt/c/Users/isaac/Documents/Codex/2026-12-15/Tekken 5 Native Recomp/ISO/Tekken 5 NTSC.iso"
# 1. our toolchain, laid out as on the device: bin/llvm, lib/clang/23/{include,lib}
rm -rf $C; mkdir -p $C/bin $C/lib/clang/23/lib/linux/aarch64
cp ~/t5-android/llvm/host/bin/llvm $C/bin/llvm
for t in clang clang++ ld.lld llvm-ar llvm-strip llvm-ranlib; do ln -s llvm $C/bin/$t; done
cp -r ~/t5-android/llvm/host/lib/clang/23/include $C/lib/clang/23/
cp $NDK/$NP/lib/clang/21/lib/linux/libclang_rt.builtins-aarch64-android.a $C/lib/clang/23/lib/linux/
cp $NDK/$NP/lib/clang/21/lib/linux/aarch64/libunwind.a $NDK/$NP/lib/clang/21/lib/linux/aarch64/libatomic.a $C/lib/clang/23/lib/linux/aarch64/
# clang 23 also looks in the per-target folder
P=$C/lib/clang/23/lib/aarch64-none-linux-android29; mkdir -p $P
ln -s ../linux/libclang_rt.builtins-aarch64-android.a $P/libclang_rt.builtins.a
ln -s ../linux/aarch64/libunwind.a $P/libunwind.a; ln -s ../linux/aarch64/libatomic.a $P/libatomic.a
# 2. an NDK made of links whose compiler is ours
rm -rf $O; mkdir -p $O/$NP/bin
for e in $NDK/*; do [ "$(basename $e)" = toolchains ] || ln -s $e $O/; done
for e in $NDK/$NP/*; do case "$(basename $e)" in bin|lib) ;; *) ln -s $e $O/$NP/ ;; esac; done
# clang finds its resource folder beside the path it was called by: lib/clang/23 must be here
mkdir -p $O/$NP/lib/clang; for e in $NDK/$NP/lib/*; do [ "$(basename $e)" = clang ] || ln -s $e $O/$NP/lib/; done
ln -s $C/lib/clang/23 $O/$NP/lib/clang/23
for e in $NDK/$NP/bin/*; do ln -s $e $O/$NP/bin/; done
for t in clang clang++ clang-21; do rm -f $O/$NP/bin/$t; ln -s $C/bin/llvm $O/$NP/bin/$t; done
rm -f $O/$NP/bin/ld.lld $O/$NP/bin/lld; ln -s $C/bin/llvm $O/$NP/bin/ld.lld; ln -s $C/bin/llvm $O/$NP/bin/lld
$O/$NP/bin/clang++ --version | head -1
# 3. NTSC-U translated with the PC tools (LF), as PAL already is in tgen/pc
T=~/t5-android/tools/bin-pc; U=~/t5-android/tgen/us; D="$R/data"
if [ ! -d $U/gen/ee ]; then
  $T/t5disc extract "$ISOUS" $U/image >/dev/null; $T/t5disc vu "$ISOUS" "$D/vu1_recipe_us.txt" $U/vurec >/dev/null; $T/t5disc vu "$ISOUS" "$D/vu0_recipe_us.txt" $U/vurec0 >/dev/null
  a=($U/image/main_image.elf --entries "$D/mode_entries_us.txt" --probes "$D/ironcheats/t5_slus21059.probes"); for p in TK5DATA4.BIN T1.BIN T2.BIN T3.BIN DW.BIN; do a+=(--program $U/image/programs/$p); done
  $T/eerecomp "${a[@]}" --out $U/gen/ee >/dev/null; $T/vurecomp $U/vurec $U/gen/vu1 >/dev/null; $T/vurecomp $U/vurec0 $U/gen/vu0 --vu0 >/dev/null
fi
echo "us: $(find $U/gen -type f | wc -l) files"
# 4. both editions with clang 23
export T5_NDK=$O; mkdir -p ~/t5-android/build23
export T5_GLSLANG_EXE="/mnt/c/Users/isaac/Documents/Codex/2026-12-15/Tekken 5 Native Recomp/private/t5ext-android/glslang/bin/glslang.exe"
for ed in pal us; do
  if [ $ed = pal ]; then G=~/t5-android/tgen/pc/gen; else G=$U/gen; fi
  B=~/t5-android/build23/$ed; t0=$(date +%s)
  [ -f $B/build.ninja ] || bash "$R/tools/android/configure.sh" $ed $B -DPS2_GENERATED=$G/ee -DT5_VU1_GENERATED=$G/vu1 -DT5_VU0_GENERATED=$G/vu0 > $B.configure.log 2>&1 || { tail -30 $B.configure.log; exit 1; }
  grep -m1 "CMAKE_CXX_COMPILER:" $B/CMakeCache.txt || true
  ninja -C $B tekken5 > $B.build.log 2>&1 || { grep -B2 -A12 "error:\|FAILED" $B.build.log | head -60; exit 1; }
  echo "[$ed] built in $(( $(date +%s)-t0 )) s"; grep -c "warning:" $B.build.log || true
done
