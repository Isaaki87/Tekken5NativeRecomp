set -e
N=~/t4-android/android-ndk-r30/toolchains/llvm/prebuilt/linux-x86_64; S=$N/sysroot; E=~/t5-android/engine; rm -rf $E; mkdir -p $E
for ed in pal us; do
  cd ~/t5-android/build/$ed
  cmd=$(ninja -t commands libtekken5$ed.so | tail -1)
  python3 - "$cmd" "$E/$ed" <<'PY'
import shlex,sys,os,shutil
cmd=[s for s in sys.argv[1].split('&&') if 'clang++' in s][0]; out=sys.argv[2]; os.makedirs(out,exist_ok=True)
a=shlex.split(cmd); keep=[]
for x in a:
    if (x.endswith('.o') and '/vu1/' not in x and '/vu0/' not in x) or (x.endswith('.a') and 'libps2game' not in x):
        if x not in keep: keep.append(x)
for i,x in enumerate(keep):
    shutil.copyfile(x, f"{out}/{i:02d}_{os.path.basename(x)}")
open(out+'/inputs.txt','w').write('\n'.join(keep)+'\n')
PY
  $N/bin/llvm-strip --strip-debug $E/$ed/*.o $E/$ed/*.a
  echo "$ed engine stripped: $(du -sm $E/$ed | cut -f1) MB, deflate $(tar -C $E -cf - $ed | gzip -6 | wc -c | awk '{printf "%.1f",$1/1e6}') MB"
  # headers the generated code really reads
  ninja -t deps $(ninja -t targets all | grep -oE "^[^:]*(unit_|vu1_|vu0_)[^:]*\.o" ) 2>/dev/null | grep -E "^ +/" | sed 's/^ *//' | sort -u > $E/$ed.hdrs
done
echo "headers read by generated code: $(cat $E/*.hdrs | sort -u | grep -c "$S") from sysroot, $(cat $E/*.hdrs | sort -u | grep -c clang/21/include) clang builtin, $(cat $E/*.hdrs | sort -u | grep -vc "$S\|clang/21") others"
cat $E/*.hdrs | sort -u | grep -v "$S\|clang/21" | sed 's#.*/private/##' | awk -F/ '{print $1"/"$2"/"$3}' | sort | uniq -c
echo "sysroot full: $(du -sm $S | cut -f1) MB; usr/include $(du -sm $S/usr/include | cut -f1) MB; c++/v1 $(du -sm $S/usr/include/c++/v1 | cut -f1) MB"
cat $E/*.hdrs | sort -u | grep "$S" | tr '\n' '\0' | du -cm --files0-from=- | tail -1
ls $S/usr/lib/aarch64-linux-android/ | head -30; ls $S/usr/lib/aarch64-linux-android/29/
