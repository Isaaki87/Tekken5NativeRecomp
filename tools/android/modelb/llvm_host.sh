set -e
. /mnt/c/Users/isaac/AppData/Local/Temp/claude/s/970591960425/scratchpad/llvm_common.sh
mkdir -p $L; cd $L
sha256sum ~/t5-android/dl/llvm/llvm-project-23.1.4.src.tar.xz | tee source.sha256
t0=$(date +%s)
cmake -S $S/llvm -B host "${COMMON[@]}" -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DLLVM_USE_LINKER=/home/isaac/.local/opt/pinguino-f1b/llvm-23.1.4/bin/ld.lld -DCMAKE_INSTALL_PREFIX=$L/host-install > host-configure.log 2>&1 || { tail -30 host-configure.log; exit 1; }
echo "[host] configured in $(( $(date +%s) - t0 )) s"
ninja -C host llvm-driver llvm-tblgen clang-tblgen 2>&1 | grep -E "error|FAILED|ninja: build stopped" -A5 | head -40 || true
ls -l host/bin/ | head -20
host/bin/clang --version
echo "[host] total $(( $(date +%s) - t0 )) s"
