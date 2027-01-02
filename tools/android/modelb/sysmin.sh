set -e
N=~/t4-android/android-ndk-r30/toolchains/llvm/prebuilt/linux-x86_64; S=$N/sysroot; M=~/t5-android/sysroot-min; E=~/t5-android/engine
rm -rf $M; mkdir -p $M
cat $E/*.hdrs | sort -u | grep "^$S/" | while read f; do d=$M/sysroot/${f#$S/}; mkdir -p "$(dirname "$d")"; cp "$f" "$d"; done
for f in 29/crtbegin_so.o 29/crtend_so.o 29/libandroid.so 29/libc.so 29/libdl.so 29/liblog.so 29/libm.so libc++_static.a libc++abi.a; do
  mkdir -p $M/sysroot/usr/lib/aarch64-linux-android/29; cp $S/usr/lib/aarch64-linux-android/$f $M/sysroot/usr/lib/aarch64-linux-android/$f; done
# runtime libraries of the compiler: they go in clang 23's resource dir
mkdir -p $M/clang/lib/linux/aarch64
cp $N/lib/clang/21/lib/linux/libclang_rt.builtins-aarch64-android.a $M/clang/lib/linux/
cp $N/lib/clang/21/lib/linux/aarch64/libunwind.a $M/clang/lib/linux/aarch64/
# clang's own builtin headers, from our clang 23 (those the generated code reads)
mkdir -p $M/clang/include
for f in $(cat $E/*.hdrs | sort -u | grep "clang/21/include/" | sed 's#.*/clang/21/include/##'); do mkdir -p "$(dirname $M/clang/include/$f)"; cp ~/t5-android/llvm/host/lib/clang/23/include/$f $M/clang/include/$f; done
# the libc++ linker scripts may point elsewhere: show what the .so stubs are
file $M/sysroot/usr/lib/aarch64-linux-android/29/libc.so | cut -c1-120
echo "files: $(find $M -type f | wc -l); size $(du -sm $M | cut -f1) MB; deflate $(tar -C ~/t5-android -cf - sysroot-min | gzip -6 | wc -c | awk '{printf "%.1f",$1/1e6}') MB"
du -sh $M/sysroot/usr/include $M/sysroot/usr/lib $M/clang
