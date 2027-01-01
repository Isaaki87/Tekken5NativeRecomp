# Android ARM64 Preview 1: source and build

This branch (`android-preview.1`) is the source of `Tekken5NativeRecomp-v1.0.0-Android-ARM64-preview.1.apk` in the
[v1.0.0 release](https://github.com/Isaaki87/Tekken5NativeRecomp/releases/tag/v1.0.0). It is v1.0.0 plus the Linux
port (which the Android build reuses) and the Android port. The Windows x64 release is built from the `v1.0.0` tag and is
unchanged.

> **Experimental.** The APK was built and checked statically (architecture, alignment, manifest, signature, archive
> integrity). **It has not been run on any Android device yet.**

## What is where

- `host/`: the game's host. On Android it is a shared library per edition (`libtekken5pal.so`, `libtekken5us.so`) with
  SDL3 as `libSDL3.so`. Android-only code is under `#ifdef __ANDROID__`; `host/play/android.cpp` is the bridge to Java
  (touch controls, surface loss, device name).
- `android/`: the Java side (launcher, `GameActivity` on SDL's `SDLActivity`, touch overlay), the manifest and the icons.
- `tools/android/`: `configure.sh` and `build_native.sh` (NDK, CMake, Ninja), `make_apk.sh` (javac, D8, `resources.py`
  for the binary manifest and resource table, `apkzip.py` for the 16 KB aligned archive, apksigner) and `verify_apk.sh`.
- `patches/ps2-web-recomp/0051` (Linux) and `0052` (Android): the engine's changes, applied over the pinned commit by
  `tools/fetch_deps.py` like the others.
- IronGS is a separate project and stays as the other releases treat it (see `deps.lock.json`). The Android port adds
  an `ANativeWindow` Vulkan surface and loads `libvulkan.so` at run time.

The repository contains no game code. As for Windows, the translated programs are generated from the maintainer's own
discs by the project's tools, and `configure.sh` points at those generated folders.

## Build (Linux or WSL)

Android NDK r30, CMake 3.28+, Ninja, JDK 17+ (javac), D8 (r8 8.7.18), the `android.jar` of API 35, Python 3 and
apksigner.

```sh
tools/android/configure.sh       # both editions, arm64-v8a, android-29, 16 KB pages
tools/android/build_native.sh    # libtekken5pal.so, libtekken5us.so, libSDL3.so (stripped; symbols kept apart)
tools/android/make_apk.sh        # classes.dex, manifest, aligned zip, v2 + v3 signature
tools/android/verify_apk.sh <apk>
```

`make_apk.sh` makes a signing key on first use. The published APK is signed with the maintainer's key, which is kept
private; a build with another key installs only after uninstalling the published one.

## Limitations of this preview

- Vulkan 1.2 (timeline semaphores, dual-source blending) is required; no Vulkan 1.1 path yet.
- No hand-written NEON paths: the portable exact path is used (compiled for AArch64, where the compiler may use NEON by itself); the x86 SSE4.1/AVX2 variants do not exist on ARM.
- VU EFU instructions use Android's libm; results may differ from Windows in the last bit.
- No IronNet (it needs OpenSSL for Android): offline only.
- Built without PGO.
