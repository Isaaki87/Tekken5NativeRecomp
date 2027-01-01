// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
package org.tekken5nativerecomp;

import android.content.Context;
import android.content.SharedPreferences;
import android.net.Uri;

import java.io.File;
import java.io.FileOutputStream;
import java.io.OutputStreamWriter;
import java.nio.charset.StandardCharsets;

/**
 * What the app remembers, and where each edition keeps its files.
 *
 * Each edition has a folder of its own, as on Windows and Linux (user/ and user/ntsc-u): settings (tekken5.ini), memory card
 * (memcard1.ps2), IronCheats, shader cache and records. The folder is the app's own external files folder when there is one
 * (reachable over USB, removed with the app), otherwise its internal one; the choice is made once and kept, so the saves never move.
 */
final class Store {
    static final String PAL = "pal", US = "us";
    private final SharedPreferences p;
    private final Context c;

    Store(Context c) {
        this.c = c;
        p = c.getSharedPreferences("tekken5", Context.MODE_PRIVATE);
        if (!p.contains("base")) {
            File ext = c.getExternalFilesDir(null);
            File base = ext != null ? ext : c.getFilesDir();
            p.edit().putString("base", base.getAbsolutePath()).apply();
        }
        String l = p.getString("lang", null);
        Texts.lang = l != null ? l : Texts.systemLanguage();
    }

    SharedPreferences prefs() { return p; }

    File base() { return new File(p.getString("base", c.getFilesDir().getAbsolutePath())); }

    /** The edition's folder, made if missing; a first tekken5.ini carries the device's language (the game's menu follows it). */
    File userDir(String edition) {
        File d = new File(base(), US.equals(edition) ? "ntsc-u" : "pal");
        d.mkdirs();
        File ini = new File(d, "tekken5.ini");
        if (!ini.exists()) {
            try (OutputStreamWriter w = new OutputStreamWriter(new FileOutputStream(ini), StandardCharsets.UTF_8)) {
                w.write("# Tekken 5 Native Recomp (Android)\nlanguage=" + Texts.lang + "\n");
            } catch (Exception ignored) {
            }
        }
        return d;
    }

    Uri disc(String edition) {
        String s = p.getString("disc_" + edition, null);
        return s == null ? null : Uri.parse(s);
    }

    String discName(String edition) { return p.getString("disc_name_" + edition, ""); }

    void setDisc(String edition, Uri uri, String name) {
        p.edit().putString("disc_" + edition, uri.toString()).putString("disc_name_" + edition, name).putString("edition", edition).apply();
    }

    void forgetDisc(String edition) { p.edit().remove("disc_" + edition).remove("disc_name_" + edition).apply(); }

    /** The last edition played or chosen; the other one if only that one has a disc. */
    String edition() {
        String e = p.getString("edition", PAL);
        if (disc(e) == null) {
            String other = PAL.equals(e) ? US : PAL;
            if (disc(other) != null) return other;
        }
        return e;
    }

    void setEdition(String e) { p.edit().putString("edition", e).apply(); }

    void setLanguage(String l) {
        Texts.lang = l;
        p.edit().putString("lang", l).apply();
    }

    static String editionName(String e) { return US.equals(e) ? "NTSC-U (SLUS-21059)" : "PAL (SCES-53202)"; }
}
