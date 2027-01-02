cd ~/t5-android/build/pal
cmd=$(ninja -t commands libtekken5pal.so | tail -1)
python3 - "$cmd" > /tmp/relink.sh <<'PY'
import sys,shlex
c=[s for s in sys.argv[1].split('&&') if 'clang++' in s][0]
a=shlex.split(c); i=a.index('-o'); a[i+1]='/tmp/trace.so'
a=['-Map=/tmp/trace.map' if x.startswith('-Map=') else x for x in a]
print(' '.join(shlex.quote(x) for x in a)+' -Wl,--trace')
PY
bash /tmp/relink.sh 2>&1 | grep -v "^/home/isaac/t5-android/build\|^ps2-web-recomp\|^irongs\|^sdl3\|^CMakeFiles\|^libironcheats\|\.o)$\|\.a)$" | sort -u
bash /tmp/relink.sh 2>&1 | grep -oE "^[^()]*\.a\(" | sort | uniq -c | grep -v "build\|ps2-web\|irongs\|libironcheats"
rm -f /tmp/trace.so
