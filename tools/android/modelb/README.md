# Model B laboratory scripts (Android: the game built on the device)

The scripts of phases B1, B2 and B4 of docs/ESTUDIO_COMPILAR_EN_ANDROID_CLAUDE.md (main checkout), as they were run in
WSL on 2 January 2027. They are laboratory scripts: the paths are those of the PC they ran on, and they are not part of
any build. Model B itself (the generator in the app) is phase B3.

| Script | Phase | What it does |
|---|---|---|
| llvm_common.sh | B1 | LLVM 23.1.4 options shared by both builds (clang + lld, AArch64, one llvm-driver executable) |
| llvm_host.sh | B1 | The PC build (x86-64 host, default target aarch64-none-linux-android29) |
| llvm_android.sh | B1 | The Android build: a static AArch64 executable (NDK r30, API 29) |
| b4.sh, b4link.sh | B4 | Four game files compiled, then linked, by both compilers (qemu-aarch64 for Android): identical |
| tools_build.sh | B2 | t5disc, eerecomp and vurecomp for the PC and for Android (static) |
| tgen.sh | B2 | The PAL translation from the disc with both sets of tools: identical image and generated tree |
| engine.sh | B2 | The engine (what the link of libtekken5<ed>.so takes that is not generated code), debug-stripped |
| trace.sh | B2 | One relink with --trace: the system files the linker opens |
| sysmin.sh | B2 | The trimmed sysroot: the headers the generated code reads and the linker's system files |
