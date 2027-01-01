# Profile-guided optimisation

Since v1.0.0 the two programs are compiled with a profile: a count of which paths the game takes, recorded while it played. The compiler uses it to
decide what to keep together, what to inline and which branch to expect. The translated arithmetic, the order of events and the timing of the
console do not change; a build without the profile gives the same pictures, sound and state.

- `-DT5_PGO=use -DT5_PGO_PROFILE=<file>`: the players' build. CMake refuses a file that is not the one in `data/pgo.json` for the edition.
- `-DT5_PGO=off` (default): without a profile. Nothing else differs, so it is the reference to compare with and the way back.
- `-DT5_PGO=gen`: the program that counts. Run it with `LLVM_PROFILE_FILE=<file>.profraw` and join the files with `llvm-profdata merge`.

The profile is a private build input, like the translated code, and is neither in the repository nor in the packages. It belongs to one translation:
if the generated code or the runtime changes, record it again and certify the new one before changing `data/pgo.json`. Each edition needs its own,
with runs of SSE2, SSE4.1 and AVX2: each instruction set has its own copy of the functions.

The VU1 microprograms are left out: with a profile their compilation does not finish in reasonable time. The four of VU0 are in.

What is not allowed: promising the compiler that the register file is not reached by any other way (`__restrict` on `Cpu &`). It is false. `now()`
reads the cycle budget, and `request_iop_sync()` writes it, through the global while translated code is running.
