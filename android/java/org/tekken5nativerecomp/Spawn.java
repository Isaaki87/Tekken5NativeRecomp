// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
package org.tekken5nativerecomp;

/** The generator's child processes (libt5gen.so, android/native/t5gen.c). */
final class Spawn {
    static {
        System.loadLibrary("t5gen");
    }

    /** Starts argv[0] with argv in cwd, stdin from stdinFd (or /dev/null if negative), stdout and stderr appended to log. pid, or -errno. */
    static native int start(String[] argv, String cwd, int stdinFd, String log);

    /** Exit code, 128 + signal, or -errno. */
    static native int waitFor(int pid);

    static native void kill(int pid);

    private Spawn() {}
}
