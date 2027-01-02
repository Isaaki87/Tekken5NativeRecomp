// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
package org.tekken5nativerecomp;

import android.content.Context;
import android.net.Uri;
import android.os.ParcelFileDescriptor;
import android.system.Os;

import org.json.JSONArray;
import org.json.JSONObject;

import java.io.BufferedReader;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

/**
 * Model B: the game is built on the device from the player's disc, as the Windows launcher builds tekken5.exe on the player's PC.
 * The APK carries no game code: it carries the translators (libt5disc.so, libeerecomp.so, libvurecomp.so), the compiler
 * (libllvm.so: clang and lld 23.1.4 for Android) and the kit (assets/modelb: the engine already built, a trimmed sysroot and
 * the plan of every step, tools/android/modelb/make_kit.py).
 *
 * In the edition's work folder W (files/modelb/pal or /us): the kit is unpacked in W/kit; t5disc reads the disc from its standard
 * input into W/disc; eerecomp and vurecomp write W/gen, which must be the code of kit/<ed>/gen.sha256 (the same 378 files on
 * every device and on the PC); then every compile job of the plan runs in W (a job already done is never run again: the work
 * goes on where it stopped if the system ends the process), the EE units are archived, linked and stripped, and the library
 * must have the SHA-256 the PC reference run of the same plan gave (run_plan.py). Only then is it kept, read-only, as
 * W/libtekken5<ed>.so, which GameActivity loads. The compiler gives the same bytes on any machine (phase B4), so each
 * player's library is the one that was checked.
 */
final class Generator {
    interface Listener {
        void progress(String step, int done, int total);
    }

    static final class Failure extends Exception {
        Failure(String m) { super(m); }
    }

    private final Context c;
    private final String ed;
    private final Uri disc;
    private final int jobs;
    private final Listener listener;
    private final File w, log;
    private final String bin;
    private volatile boolean cancelled;
    private final List<Integer> running = Collections.synchronizedList(new ArrayList<>());

    Generator(Context c, String edition, Uri disc, int jobs, File log, Listener listener) {
        this.c = c;
        this.ed = edition;
        this.disc = disc;
        this.jobs = Math.max(1, jobs);
        this.log = log;
        this.listener = listener;
        this.w = workDir(c, edition);
        this.bin = c.getApplicationInfo().nativeLibraryDir;
    }

    static File workDir(Context c, String edition) { return new File(new File(c.getFilesDir(), "modelb"), edition); }

    static String libraryName(String edition) { return "libtekken5" + edition + ".so"; }

    static File library(Context c, String edition) { return new File(workDir(c, edition), libraryName(edition)); }

    /** The library of an APK that carries the game (model A: Preview 1 and 2), if this is one. */
    static File bundled(Context c, String edition) {
        File f = new File(c.getApplicationInfo().nativeLibraryDir, libraryName(edition));
        return f.isFile() ? f : null;
    }

    /** The SHA-256 the library of this version must have (assets/modelb/<ed>/library.sha256); null if the APK has no kit. */
    static String expected(Context c, String edition) {
        try (InputStream in = c.getAssets().open("modelb/" + edition + "/library.sha256")) {
            return new String(readAll(in), StandardCharsets.US_ASCII).trim();
        } catch (IOException e) {
            return null;
        }
    }

    /** Built and checked for this version (the stamp holds the SHA-256 it was checked against). */
    static boolean ready(Context c, String edition) {
        String want = expected(c, edition);
        File lib = library(c, edition), stamp = new File(workDir(c, edition), "ready");
        return want != null && lib.isFile() && stamp.isFile() && want.equals(readText(stamp).trim());
    }

    void cancel() {
        cancelled = true;
        synchronized (running) {
            for (int pid : running) Spawn.kill(pid);
        }
    }

    void run() throws Failure {
        w.mkdirs();
        say("== Tekken 5 Native Recomp " + BuildInfo.VERSION + ": generating " + ed + " in " + w + " with " + jobs + " jobs");
        String want = expected(c, ed);
        if (want == null) throw new Failure("this APK has no model B kit");
        new File(w, "ready").delete();
        kit(want);
        translate();
        compile();
        finish(want);
    }

    // ---- the kit: assets/modelb/common.zip and <ed>.zip, unpacked once per version

    private void kit(String want) throws Failure {
        File k = new File(w, "kit"), stamp = new File(k, ".kit");
        String id = BuildInfo.VERSION + " " + want;
        if (stamp.isFile() && id.equals(readText(stamp).trim())) return;
        listener.progress("kit", 0, 1);
        deleteTree(k);
        deleteTree(new File(w, "obj"));  // objects of another version are never reused
        new File(w, "gen.ok").delete();
        unzip("modelb/common.zip", w);    // its entries start with kit/
        unzip("modelb/" + ed + ".zip", k); // its entries start with <ed>/
        try {
            Os.symlink(new File(bin, "libSDL3.so").getAbsolutePath(), new File(k, "libSDL3.so").getAbsolutePath());
        } catch (Exception e) {
            throw new Failure("kit: " + e);
        }
        writeText(stamp, id);
        say("kit unpacked");
    }

    private void unzip(String asset, File to) throws Failure {
        byte[] buf = new byte[1 << 16];
        try (ZipInputStream z = new ZipInputStream(c.getAssets().open(asset))) {
            for (ZipEntry e; (e = z.getNextEntry()) != null;) {
                File f = new File(to, e.getName());
                if (!f.getCanonicalPath().startsWith(to.getCanonicalPath() + File.separator)) throw new IOException("bad entry " + e.getName());
                if (e.isDirectory()) {
                    f.mkdirs();
                    continue;
                }
                f.getParentFile().mkdirs();
                try (OutputStream out = new FileOutputStream(f)) {
                    for (int n; (n = z.read(buf)) > 0;) out.write(buf, 0, n);
                }
                if (cancelled) throw new Failure("cancelled");
            }
        } catch (IOException e) {
            throw new Failure("kit " + asset + ": " + e);
        }
    }

    // ---- the disc and the translators

    private void translate() throws Failure {
        File ok = new File(w, "gen.ok");
        String list = readText(new File(w, "kit/" + ed + "/gen.sha256"));
        if (ok.isFile() && readText(ok).equals(sha256(list.getBytes(StandardCharsets.UTF_8)))) return;
        deleteTree(new File(w, "disc"));
        deleteTree(new File(w, "gen"));
        String data = "kit/" + ed + "/data/";
        try (ParcelFileDescriptor pfd = c.getContentResolver().openFileDescriptor(disc, "r")) {
            if (pfd == null) throw new Failure("disc: cannot open it");
            int fd = pfd.getFd();
            listener.progress("disc", 0, 3);
            tool(fd, "libt5disc.so", "extract", "/proc/self/fd/0", "disc/image");
            listener.progress("disc", 1, 3);
            tool(fd, "libt5disc.so", "vu", "/proc/self/fd/0", data + "vu1_recipe.txt", "disc/vurec");
            listener.progress("disc", 2, 3);
            tool(fd, "libt5disc.so", "vu", "/proc/self/fd/0", data + "vu0_recipe.txt", "disc/vurec0");
        } catch (IOException e) {
            throw new Failure("disc: " + e);
        }
        listener.progress("translate", 0, 3);
        ArrayList<String> ee = new ArrayList<>();
        Collections.addAll(ee, "libeerecomp.so", "disc/image/main_image.elf", "--entries", data + "mode_entries.txt", "--probes", data + "ironcheats.probes");
        for (String p : new String[] {"TK5DATA4.BIN", "T1.BIN", "T2.BIN", "T3.BIN", "DW.BIN"}) Collections.addAll(ee, "--program", "disc/image/programs/" + p);
        Collections.addAll(ee, "--out", "gen/ee");
        tool(-1, ee.toArray(new String[0]));
        listener.progress("translate", 1, 3);
        tool(-1, "libvurecomp.so", "disc/vurec", "gen/vu1");
        listener.progress("translate", 2, 3);
        tool(-1, "libvurecomp.so", "disc/vurec0", "gen/vu0", "--vu0");
        listener.progress("check", 0, 1);
        String got = treeList(new File(w, "gen"));
        if (!got.equals(list)) {
            writeText(new File(w, "gen.got.sha256"), got);
            throw new Failure("the translated code is not the expected one (gen.sha256): is the disc an original, unmodified " + Store.editionName(ed) + "?");
        }
        deleteTree(new File(w, "disc"));
        writeText(ok, sha256(list.getBytes(StandardCharsets.UTF_8)));
        say("translated code checked: " + list.split("\n").length + " files");
    }

    /** One of the translators, in W; fd becomes its standard input. */
    private void tool(int fd, String... a) throws Failure {
        String[] argv = a.clone();
        argv[0] = bin + "/" + a[0];
        exec(argv, fd, String.join(" ", a));
    }

    private void exec(String[] argv, int fd, String what) throws Failure {
        if (cancelled) throw new Failure("cancelled");
        say("$ " + what);
        int pid = Spawn.start(argv, w.getAbsolutePath(), fd, log.getAbsolutePath());
        if (pid <= 0) throw new Failure(what + ": cannot start (" + pid + ")");
        running.add(pid);
        int code = Spawn.waitFor(pid);
        running.remove((Integer) pid);
        if (cancelled) throw new Failure("cancelled");
        if (code != 0) throw new Failure(what.split(" ")[0] + " ended with " + code + " (details in generar.log)");
    }

    /** A step of the plan: "<tool> <args>" for the multi-call llvm (libllvm.so clang++ ...). */
    private void llvm(JSONArray args, String outOverride, String outArg) throws Failure {
        try {
            String[] argv = new String[args.length() + 1];
            argv[0] = bin + "/libllvm.so";
            for (int i = 0; i < args.length(); i++) {
                String s = args.getString(i);
                argv[i + 1] = outOverride != null && s.equals(outArg) ? outOverride : s;
            }
            exec(argv, -1, args.getString(0) + " " + (outArg != null ? outArg : ""));
        } catch (org.json.JSONException e) {
            throw new Failure("plan: " + e);
        }
    }

    // ---- compile, archive, link, strip

    private void compile() throws Failure {
        JSONObject plan = plan();
        try {
            JSONArray all = plan.getJSONArray("compile");
            ArrayList<JSONObject> todo = new ArrayList<>();
            for (int i = 0; i < all.length(); i++) {
                JSONObject j = all.getJSONObject(i);
                File out = new File(w, j.getString("out"));
                out.getParentFile().mkdirs();
                if (!out.isFile()) todo.add(j);
            }
            final int total = all.length();
            AtomicInteger done = new AtomicInteger(total - todo.size()), next = new AtomicInteger();
            final Failure[] failed = {null};
            say("compile: " + todo.size() + " of " + total + " objects to build");
            listener.progress("compile", done.get(), total);
            Thread[] workers = new Thread[Math.min(jobs, Math.max(1, todo.size()))];
            for (int t = 0; t < workers.length; t++) {
                workers[t] = new Thread(() -> {
                    for (int i; (i = next.getAndIncrement()) < todo.size();) {
                        synchronized (failed) {
                            if (failed[0] != null) return;
                        }
                        try {
                            JSONObject j = todo.get(i);
                            String out = j.getString("out");
                            // written under another name and renamed: an object that exists is always whole
                            llvm(j.getJSONArray("args"), out + ".tmp", out);
                            if (!new File(w, out + ".tmp").renameTo(new File(w, out))) throw new Failure("cannot keep " + out);
                            listener.progress("compile", done.incrementAndGet(), total);
                        } catch (Failure | org.json.JSONException e) {
                            synchronized (failed) {
                                if (failed[0] == null) failed[0] = e instanceof Failure ? (Failure) e : new Failure(e.toString());
                            }
                            cancelAll();
                            return;
                        }
                    }
                }, "t5gen-" + t);
                workers[t].start();
            }
            for (Thread t : workers) t.join();
            if (failed[0] != null) throw failed[0];
            listener.progress("link", 0, 3);
            new File(w, "obj/libps2game.a").delete();  // llvm-ar qc appends
            llvm(plan.getJSONArray("archive"), null, null);
            listener.progress("link", 1, 3);
            llvm(plan.getJSONArray("link"), null, null);
            listener.progress("link", 2, 3);
            new File(w, libraryName(ed)).setWritable(true);
            new File(w, libraryName(ed)).delete();
            llvm(plan.getJSONArray("strip"), null, null);
        } catch (org.json.JSONException e) {
            throw new Failure("plan: " + e);
        } catch (InterruptedException e) {
            throw new Failure("interrupted");
        }
    }

    private void cancelAll() {
        synchronized (running) {
            for (int pid : running) Spawn.kill(pid);
        }
    }

    private void finish(String want) throws Failure {
        File lib = new File(w, libraryName(ed));
        String got = sha256(lib);
        say(libraryName(ed) + ": " + lib.length() + " bytes, sha256 " + got);
        if (!got.equals(want)) {
            lib.delete();
            throw new Failure("the library built is not the expected one (sha256 " + got + ", expected " + want + ")");
        }
        lib.setWritable(false, false);  // Android 14: code loaded from a file must be read-only
        lib.setReadOnly();
        writeText(new File(w, "ready"), want);
        // what the game does not need is removed; the kit and the objects stay for a quicker update of the same version
        deleteTree(new File(w, "gen"));
        new File(w, "gen.ok").delete();
        say("ready");
    }

    private JSONObject plan() throws Failure {
        try {
            return new JSONObject(readText(new File(w, "kit/" + ed + "/plan.json")));
        } catch (org.json.JSONException e) {
            throw new Failure("plan: " + e);
        }
    }

    // ---- helpers

    private void say(String s) {
        try (OutputStream o = new FileOutputStream(log, true)) {
            o.write((s + "\n").getBytes(StandardCharsets.UTF_8));
        } catch (IOException ignored) {
        }
    }

    static String treeList(File root) throws Failure {
        ArrayList<String> files = new ArrayList<>();
        collect(root, "", files);
        Collections.sort(files);
        StringBuilder s = new StringBuilder();
        for (String f : files) s.append(sha256(new File(root, f))).append("  ").append(f).append("\n");
        return s.toString();
    }

    private static void collect(File dir, String prefix, List<String> out) {
        File[] list = dir.listFiles();
        if (list == null) return;
        for (File f : list) {
            if (f.isDirectory()) collect(f, prefix + f.getName() + "/", out);
            else out.add(prefix + f.getName());
        }
    }

    static String sha256(File f) throws Failure {
        try (InputStream in = new FileInputStream(f)) {
            MessageDigest d = MessageDigest.getInstance("SHA-256");
            byte[] b = new byte[1 << 16];
            for (int n; (n = in.read(b)) > 0;) d.update(b, 0, n);
            return hex(d.digest());
        } catch (Exception e) {
            throw new Failure("sha256 " + f + ": " + e);
        }
    }

    static String sha256(byte[] data) {
        try {
            return hex(MessageDigest.getInstance("SHA-256").digest(data));
        } catch (Exception e) {
            throw new RuntimeException(e);
        }
    }

    private static String hex(byte[] h) {
        StringBuilder s = new StringBuilder();
        for (byte x : h) s.append(String.format("%02x", x));
        return s.toString();
    }

    static byte[] readAll(InputStream in) throws IOException {
        ByteArrayOutputStream o = new ByteArrayOutputStream();
        byte[] b = new byte[8192];
        for (int n; (n = in.read(b)) > 0;) o.write(b, 0, n);
        return o.toByteArray();
    }

    static String readText(File f) {
        try (InputStream in = new FileInputStream(f)) {
            return new String(readAll(in), StandardCharsets.UTF_8);
        } catch (IOException e) {
            return "";
        }
    }

    static void writeText(File f, String s) {
        try (OutputStream o = new FileOutputStream(f)) {
            o.write(s.getBytes(StandardCharsets.UTF_8));
        } catch (IOException ignored) {
        }
    }

    static void deleteTree(File f) {
        File[] list = f.listFiles();
        if (list != null) for (File x : list) deleteTree(x);
        f.setWritable(true);
        f.delete();
    }
}
