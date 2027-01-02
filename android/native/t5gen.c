// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
//
// libt5gen.so: how the generator (Generator.java, model B) runs the translators and the compiler. Java's ProcessBuilder
// cannot give a child the disc: the storage access framework hands the app a file descriptor, and reopening it by name
// (/proc/self/fd/N) may be refused under scoped storage. Here the child gets it as its standard input, and t5disc reads
// /proc/self/fd/0 as the game reads its own descriptor. The child runs at a lower priority, in the work folder, with its
// output appended to the generation log.
#include <errno.h>
#include <fcntl.h>
#include <jni.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

JNIEXPORT jint JNICALL Java_org_tekken5nativerecomp_Spawn_start(JNIEnv *env, jclass cls, jobjectArray argv, jstring cwd,
                                                                jint stdin_fd, jstring log) {
    (void)cls;
    const jsize n = (*env)->GetArrayLength(env, argv);
    char **a = calloc((size_t)n + 1, sizeof(char *));
    if (a == NULL) return -ENOMEM;
    for (jsize i = 0; i < n; i++) {
        jstring s = (jstring)(*env)->GetObjectArrayElement(env, argv, i);
        const char *u = (*env)->GetStringUTFChars(env, s, NULL);
        a[i] = strdup(u);
        (*env)->ReleaseStringUTFChars(env, s, u);
        (*env)->DeleteLocalRef(env, s);
    }
    const char *d = (*env)->GetStringUTFChars(env, cwd, NULL);
    const char *l = (*env)->GetStringUTFChars(env, log, NULL);
    char *dir = strdup(d), *logpath = strdup(l);
    (*env)->ReleaseStringUTFChars(env, cwd, d);
    (*env)->ReleaseStringUTFChars(env, log, l);

    const pid_t pid = fork();
    if (pid == 0) {  // the child: only async-signal-safe calls until exec
        setpriority(PRIO_PROCESS, 0, 10);
        if (chdir(dir) != 0) _exit(126);
        const int out = open(logpath, O_WRONLY | O_CREAT | O_APPEND, 0600);
        if (out >= 0) {
            dup2(out, 1);
            dup2(out, 2);
        }
        const int in = stdin_fd >= 0 ? stdin_fd : open("/dev/null", O_RDONLY);
        if (in >= 0 && in != 0) dup2(in, 0);
        for (int fd = 3; fd < 1024; fd++) close(fd);  // nothing of the app's (binder, the JVM's files) goes to the tools
        execv(a[0], a);
        _exit(127);
    }
    const int err = errno;
    for (jsize i = 0; i < n; i++) free(a[i]);
    free(a);
    free(dir);
    free(logpath);
    return pid > 0 ? pid : -err;
}

/** The child's exit code; 128 + signal if a signal ended it; -errno if it could not be waited for. */
JNIEXPORT jint JNICALL Java_org_tekken5nativerecomp_Spawn_waitFor(JNIEnv *env, jclass cls, jint pid) {
    (void)env;
    (void)cls;
    int status = 0;
    for (;;) {
        const pid_t r = waitpid((pid_t)pid, &status, 0);
        if (r == (pid_t)pid) break;
        if (r < 0 && errno != EINTR) return -errno;
    }
    if (WIFEXITED(status)) return WEXITSTATUS(status);
    if (WIFSIGNALED(status)) return 128 + WTERMSIG(status);
    return 255;
}

JNIEXPORT void JNICALL Java_org_tekken5nativerecomp_Spawn_kill(JNIEnv *env, jclass cls, jint pid) {
    (void)env;
    (void)cls;
    if (pid > 0) kill((pid_t)pid, SIGKILL);
}
