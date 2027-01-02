set -e
L=~/t5-android/llvm; B=~/t5-android/build/pal; Q=~/t5-android/qemu/usr/bin/qemu-aarch64-static
W=~/t5-android/b4; rm -rf $W; mkdir -p $W/pc $W/android
ninja -C $L/host clang-resource-headers > /dev/null
RES=$L/host/lib/clang/23
ls $RES/include/stddef.h
cd $B
for pat in 'unit_0074.cpp.o' 'unit_0010.cpp.o' 'vu1_002.cpp.o' 'core2_renderer.cpp.o'; do
  obj=$(ninja -t targets all | grep -o "^[^:]*$pat" | head -1)
  cmd=$(ninja -t commands "$obj" | tail -1)
  # NDK clang++ -> ours, same flags; resource dir fixed so both read the same builtin headers
  args=$(echo "$cmd" | sed -E 's#^[^ ]*/clang\+\+ ##; s# -o [^ ]+# #; s#-MD -MT [^ ]+ -MF [^ ]+##')
  name=$(basename "$obj")
  for side in pc android; do
    if [ $side = pc ]; then CC="$L/host/bin/clang++"; else CC="$Q $L/android/bin/clang++"; fi
    t0=$(date +%s)
    eval "$CC -resource-dir $RES $args -o $W/$side/$name" 2> $W/$side/$name.err || { echo "$side $name FAILED"; head -5 $W/$side/$name.err; }
    echo "$side $name $(( $(date +%s) - t0 )) s"
  done
  [ -s $W/pc/$name ] && [ -s $W/android/$name ] || { echo "MISSING $name"; continue; }
  a=$(sha256sum < $W/pc/$name | cut -c1-64); b=$(sha256sum < $W/android/$name | cut -c1-64)
  [ "$a" = "$b" ] && echo "IDENTICAL $name $a $(stat -c%s $W/pc/$name) bytes" || echo "DIFFERENT $name pc=$a android=$b"
done
