// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
package org.tekken5nativerecomp;

import android.app.ActivityManager;
import android.app.ApplicationExitInfo;
import android.content.Context;
import android.content.pm.FeatureInfo;
import android.content.pm.PackageManager;
import android.net.Uri;
import android.os.Build;
import android.view.InputDevice;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.io.PrintWriter;
import java.nio.charset.StandardCharsets;
import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.List;
import java.util.Locale;
import java.util.zip.ZipEntry;
import java.util.zip.ZipOutputStream;

/**
 * What a report needs, in one zip the player saves wherever they like (the storage access framework: nothing leaves the device on
 * its own). It carries the device (maker, model, chip, Android version, Vulkan), the app and edition, the settings, the controllers
 * seen, the game's own records (registros/sistema.log: graphics device and capabilities, initialisation errors, the engine's last state), the
 * last exits of the game's process as Android recorded them, and any Java failure. It never carries the memory cards, the disc, its
 * location, or anything about the player's accounts.
 */
final class Diagnostics {

    /** A Java failure in the game's process is written to the edition's folder before the process ends. */
    static void catchJavaCrashes(File user) {
        final Thread.UncaughtExceptionHandler before = Thread.getDefaultUncaughtExceptionHandler();
        Thread.setDefaultUncaughtExceptionHandler((t, e) -> {
            try (PrintWriter w = new PrintWriter(new FileOutputStream(new File(user, "android_crash.txt")))) {
                w.println(new SimpleDateFormat("yyyy-MM-dd HH:mm:ss", Locale.ROOT).format(new Date()) + " thread " + t.getName());
                e.printStackTrace(w);
            } catch (Exception ignored) {
            }
            if (before != null) before.uncaughtException(t, e);
        });
    }

    /** The highest Vulkan version the device declares, as 0x00MMmmpp (0 if none). */
    static int vulkanVersion(Context c) {
        int best = 0;
        FeatureInfo[] all = c.getPackageManager().getSystemAvailableFeatures();
        if (all != null)
            for (FeatureInfo f : all)
                if (PackageManager.FEATURE_VULKAN_HARDWARE_VERSION.equals(f.name)) best = Math.max(best, f.version);
        return best;
    }

    static String vulkanText(int v) {
        if (v == 0) return "none";
        return (v >> 22) + "." + ((v >> 12) & 0x3ff) + "." + (v & 0xfff);
    }

    /** IronGS on Android needs Vulkan 1.1 (Preview 2; Preview 1 needed 1.2). */
    static boolean hasVulkan11(Context c) {
        return c.getPackageManager().hasSystemFeature(PackageManager.FEATURE_VULKAN_HARDWARE_VERSION, 0x401000);
    }

    static boolean hasVulkan12(Context c) {
        return c.getPackageManager().hasSystemFeature(PackageManager.FEATURE_VULKAN_HARDWARE_VERSION, 0x402000);
    }

    static String device() {
        String soc = Build.VERSION.SDK_INT >= 31 ? Build.SOC_MANUFACTURER + " " + Build.SOC_MODEL : Build.HARDWARE;
        return Build.MANUFACTURER + " " + Build.MODEL + " (" + Build.DEVICE + "), " + soc + ", Android " + Build.VERSION.RELEASE + " (API " + Build.VERSION.SDK_INT + ")";
    }

    static String controllers() {
        StringBuilder b = new StringBuilder();
        for (int id : InputDevice.getDeviceIds()) {
            InputDevice d = InputDevice.getDevice(id);
            if (d == null || d.isVirtual()) continue;
            int s = d.getSources();
            if ((s & InputDevice.SOURCE_GAMEPAD) != InputDevice.SOURCE_GAMEPAD && (s & InputDevice.SOURCE_JOYSTICK) != InputDevice.SOURCE_JOYSTICK) continue;
            if (b.length() > 0) b.append("\n");
            b.append(d.getName()).append(String.format(Locale.ROOT, " (vendor %04x, product %04x)", d.getVendorId(), d.getProductId()));
        }
        return b.toString();
    }

    /** Exits of the game's process Android kept (API 30 and later), newest first. */
    static List<ApplicationExitInfo> exits(Context c) {
        if (Build.VERSION.SDK_INT < 30) return null;
        ActivityManager am = (ActivityManager) c.getSystemService(Context.ACTIVITY_SERVICE);
        try {
            return am.getHistoricalProcessExitReasons(c.getPackageName(), 0, 8);
        } catch (Exception e) {
            return null;
        }
    }

    static boolean isCrash(ApplicationExitInfo x) {
        if (Build.VERSION.SDK_INT < 30) return false;
        int r = x.getReason();
        return x.getProcessName().endsWith(":game") &&
               (r == ApplicationExitInfo.REASON_CRASH || r == ApplicationExitInfo.REASON_CRASH_NATIVE || r == ApplicationExitInfo.REASON_ANR);
    }

    static void export(Context c, Store store, Uri to) throws Exception {
        try (OutputStream out = c.getContentResolver().openOutputStream(to); ZipOutputStream z = new ZipOutputStream(out)) {
            StringBuilder s = new StringBuilder();
            s.append("Tekken 5 Native Recomp ").append(BuildInfo.VERSION).append("\n");
            s.append("source: ").append(BuildInfo.SOURCE).append("\n");
            s.append("date: ").append(new SimpleDateFormat("yyyy-MM-dd HH:mm:ss Z", Locale.ROOT).format(new Date())).append("\n\n");
            s.append("device: ").append(device()).append("\n");
            s.append("ABIs: ").append(String.join(", ", Build.SUPPORTED_ABIS)).append("\n");
            int v = vulkanVersion(c);
            s.append("Vulkan declared: ").append(vulkanText(v)).append(hasVulkan11(c) ? " (1.1: yes" : " (1.1: no").append(hasVulkan12(c) ? ", 1.2: yes)" : ", 1.2: no)").append("\n");
            s.append("memory class: ").append(((ActivityManager) c.getSystemService(Context.ACTIVITY_SERVICE)).getMemoryClass()).append(" MB\n\n");
            s.append("edition (last): ").append(store.edition()).append("\n");
            for (String e : new String[] {Store.PAL, Store.US})
                s.append("disc ").append(e).append(": ").append(store.disc(e) == null ? "none" : "chosen").append("\n");
            s.append("language: ").append(Texts.lang).append("\n");
            s.append("touch: mode ").append(store.prefs().getString("touch_mode", "auto")).append(", opacity ").append(store.prefs().getInt("touch_opacity", 45))
                .append(", size ").append(store.prefs().getInt("touch_size", 100)).append(", stick ").append(store.prefs().getBoolean("touch_stick", false)).append("\n\n");
            s.append("controllers:\n").append(controllers().isEmpty() ? "none" : controllers()).append("\n\n");
            List<ApplicationExitInfo> exits = exits(c);
            if (exits != null && Build.VERSION.SDK_INT >= 30) {
                s.append("process exits:\n");
                int n = 0;
                for (ApplicationExitInfo x : exits) {
                    s.append(new SimpleDateFormat("yyyy-MM-dd HH:mm:ss", Locale.ROOT).format(new Date(x.getTimestamp()))).append(" ").append(x.getProcessName())
                        .append(" reason ").append(x.getReason()).append(" status ").append(x.getStatus()).append(" ").append(x.getDescription()).append("\n");
                    if (isCrash(x) && n < 2) {
                        try (InputStream trace = x.getTraceInputStream()) {
                            if (trace != null) {
                                z.putNextEntry(new ZipEntry("exit_" + x.getTimestamp() + (x.getReason() == ApplicationExitInfo.REASON_CRASH_NATIVE ? ".tombstone.pb" : ".txt")));
                                copy(trace, z);
                                z.closeEntry();
                                n++;
                            }
                        } catch (Exception ignored) {
                        }
                    }
                }
            }
            z.putNextEntry(new ZipEntry("android.txt"));
            z.write(s.toString().getBytes(StandardCharsets.UTF_8));
            z.closeEntry();
            String[] files = {"tekken5.ini", "android_crash.txt"};
            for (String e : new String[] {Store.PAL, Store.US}) {
                File dir = new File(store.base(), Store.US.equals(e) ? "ntsc-u" : "pal");
                if (!dir.isDirectory()) continue;
                for (String f : files) add(z, new File(dir, f), e + "/" + f);
                // The game's records are in registros/ (sistema.log, sistema_anterior.log, the session journals).
                File[] records = new File(dir, "registros").listFiles((d, name) -> name.endsWith(".log") || name.endsWith(".txt") || name.endsWith(".csv"));
                if (records != null)
                    for (File f : records) add(z, f, e + "/registros/" + f.getName());
            }
        }
    }

    private static void add(ZipOutputStream z, File f, String name) throws Exception {
        if (!f.isFile() || f.length() > 16L << 20) return;
        z.putNextEntry(new ZipEntry(name));
        try (InputStream in = new FileInputStream(f)) {
            copy(in, z);
        }
        z.closeEntry();
    }

    static void copy(InputStream in, OutputStream out) throws java.io.IOException {
        byte[] b = new byte[65536];
        for (int n; (n = in.read(b)) > 0;) out.write(b, 0, n);
    }
}
