set -e
ISO="/mnt/c/Users/isaac/Documents/Codex/2026-12-15/Tekken 5 Native Recomp/ISO/Tekken 5.iso"
D="/mnt/c/Users/isaac/Documents/Codex/2026-12-15/Tekken 5 Native Recomp/private/t5-android/data"
PRIV="/mnt/c/Users/isaac/Documents/Codex/2026-12-15/Tekken 5 Native Recomp/private"
Q=~/t5-android/qemu/usr/bin/qemu-aarch64-static; T=~/t5-android/tools; G=~/t5-android/tgen
rm -rf $G; mkdir -p $G
tree() { (cd "$1" && find . -type f -print0 | sort -z | xargs -0 sha256sum); }
for side in pc android; do
  O=$G/$side; B=$T/bin-$side; if [ $side = pc ]; then R=""; else R=$Q; fi
  t0=$(date +%s)
  $R $B/t5disc extract "$ISO" $O/image > /dev/null
  $R $B/t5disc vu "$ISO" "$D/vu1_recipe.txt" $O/vurec > /dev/null
  $R $B/t5disc vu "$ISO" "$D/vu0_recipe.txt" $O/vurec0 > /dev/null
  t1=$(date +%s)
  args=($O/image/main_image.elf --entries "$D/mode_entries.txt" --probes "$D/ironcheats/t5_sces53202.probes")
  for p in TK5DATA4.BIN T1.BIN T2.BIN T3.BIN DW.BIN; do args+=(--program $O/image/programs/$p); done
  $R $B/eerecomp "${args[@]}" --out $O/gen/ee > /dev/null
  $R $B/vurecomp $O/vurec $O/gen/vu1 > /dev/null
  $R $B/vurecomp $O/vurec0 $O/gen/vu0 --vu0 > /dev/null
  echo "$side: disc $(( t1-t0 )) s, translation $(( $(date +%s)-t1 )) s, $(find $O/gen -type f | wc -l) files"
  tree $O/image > $G/$side.image.txt; tree $O/gen > $G/$side.gen.txt
done
cmp -s $G/pc.image.txt $G/android.image.txt && echo "image: IDENTICAL" || echo "image: DIFFERENT"
cmp -s $G/pc.gen.txt $G/android.gen.txt && echo "gen: IDENTICAL ($(wc -l < $G/pc.gen.txt) files, tree $(sha256sum < $G/pc.gen.txt | cut -c1-16))" || { echo "gen: DIFFERENT"; diff $G/pc.gen.txt $G/android.gen.txt | head; }
# against what Preview 2 was built from
(cd "$PRIV/f2l/rel2/gen/ee" && find . -type f -print0 | sort -z | xargs -0 sha256sum) > $G/ref.ee.txt
(cd $G/pc/gen/ee && find . -type f -print0 | sort -z | xargs -0 sha256sum) > $G/pc.ee.txt
cmp -s $G/ref.ee.txt $G/pc.ee.txt && echo "ee vs Preview 2 source: IDENTICAL" || echo "ee vs Preview 2 source: $(diff $G/ref.ee.txt $G/pc.ee.txt | grep -c '^[<>]') lines differ"
for v in vu1 vu0; do (cd "$PRIV/lab-v030/gen/pal/gen/$v" && find . -type f -print0 | sort -z | xargs -0 sha256sum) > $G/ref.$v.txt; (cd $G/pc/gen/$v && find . -type f -print0 | sort -z | xargs -0 sha256sum) > $G/pc.$v.txt
  cmp -s $G/ref.$v.txt $G/pc.$v.txt && echo "$v vs Preview 2 source: IDENTICAL" || echo "$v vs Preview 2 source: DIFFERENT"; done
