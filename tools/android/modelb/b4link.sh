L=~/t5-android/llvm; Q=~/t5-android/qemu/usr/bin/qemu-aarch64-static; W=~/t5-android/b4; cd $W/pc
F="-shared --unresolved-symbols=ignore-all -z max-page-size=16384 --build-id=sha1 --gc-sections"
t0=$(date +%s); $L/host/bin/ld.lld $F *.o -o $W/pc.so; echo "pc $(( $(date +%s)-t0 )) s"
t0=$(date +%s); $Q $L/android/bin/ld.lld $F *.o -o $W/android.so; echo "android $(( $(date +%s)-t0 )) s"
sha256sum $W/pc.so $W/android.so; ls -l $W/pc.so
