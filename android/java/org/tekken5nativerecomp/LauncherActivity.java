// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
package org.tekken5nativerecomp;

import android.app.Activity;
import android.app.AlertDialog;
import android.app.ApplicationExitInfo;
import android.content.Context;
import android.content.Intent;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.StateListDrawable;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.CheckBox;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.RadioButton;
import android.widget.RadioGroup;
import android.widget.ScrollView;
import android.widget.SeekBar;
import android.widget.TextView;
import android.widget.Toast;

import java.io.BufferedReader;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.util.List;

/**
 * The launcher: light, drawn by code, and usable with a controller alone (the D-pad or stick moves the focus, A presses, B goes
 * back: Android's own fallback keys). Everything the game itself can set (picture, sound, controllers, IronCheats) stays in the
 * game's own menu, opened with "Picture, sound, controllers and cheats"; here is only what the game cannot do on Android.
 */
public class LauncherActivity extends Activity {
    static final String EXTRA_PLAY_AGAIN = "play_again";
    private static final int PICK_DISC = 1, EXPORT_CARD = 2, IMPORT_CARD = 3, EXPORT_DIAG = 4;
    private static final int CARD_BYTES = 528 * 0x4000;
    static final int RED = Color.rgb(200, 30, 30), STEEL = Color.rgb(14, 14, 17), PANEL = Color.rgb(30, 30, 36), TEXT = Color.rgb(232, 232, 236),
                     DIM = Color.rgb(150, 150, 158);

    private Store store;
    private TextView status;
    private final Handler ui = new Handler(Looper.getMainLooper());

    @Override
    protected void onCreate(Bundle saved) {
        super.onCreate(saved);
        store = new Store(this);
        build();
        playAgain(getIntent());
    }

    @Override
    protected void onNewIntent(Intent i) {
        super.onNewIntent(i);
        playAgain(i);
    }

    /** The game asked to start again: its old process must be gone before the new one starts. */
    private void playAgain(Intent i) {
        String e = i == null ? null : i.getStringExtra(EXTRA_PLAY_AGAIN);
        if (e == null) return;
        i.removeExtra(EXTRA_PLAY_AGAIN);
        ui.postDelayed(() -> start(e, false), 600);
    }

    @Override
    protected void onResume() {
        super.onResume();
        immersive(this);
        refresh();
        crashNotice();
    }

    // ---- look

    static void immersive(Activity a) {
        a.getWindow().addFlags(WindowManager.LayoutParams.FLAG_LAYOUT_NO_LIMITS);
        if (Build.VERSION.SDK_INT >= 30) {
            WindowInsetsController c = a.getWindow().getInsetsController();
            if (c != null) {
                c.hide(WindowInsets.Type.systemBars());
                c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
            }
        } else {
            a.getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY |
                                                               View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
        }
    }

    static int dp(Context c, float v) { return (int) TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, v, c.getResources().getDisplayMetrics()); }

    /** A button of the launcher: steel, with a red edge when it has the focus (the controller's cursor) and red when pressed. */
    static Button styled(Context c, String text) {
        Button b = new Button(c);
        b.setText(text);
        b.setAllCaps(false);
        b.setTextColor(TEXT);
        b.setTextSize(TypedValue.COMPLEX_UNIT_SP, 17);
        b.setGravity(Gravity.CENTER_VERTICAL | Gravity.START);
        b.setPadding(dp(c, 18), dp(c, 10), dp(c, 18), dp(c, 10));
        StateListDrawable s = new StateListDrawable();
        s.addState(new int[] {android.R.attr.state_pressed}, shape(c, RED, RED));
        s.addState(new int[] {android.R.attr.state_focused}, shape(c, Color.rgb(48, 22, 24), RED));
        s.addState(new int[] {}, shape(c, PANEL, Color.rgb(60, 60, 68)));
        b.setBackground(s);
        b.setFocusable(true);
        b.setStateListAnimator(null);
        return b;
    }

    private static GradientDrawable shape(Context c, int fill, int edge) {
        GradientDrawable g = new GradientDrawable();
        g.setColor(fill);
        g.setCornerRadius(dp(c, 6));
        g.setStroke(dp(c, 2), edge);
        return g;
    }

    private TextView label(String text, float sp, int color, boolean bold) {
        TextView t = new TextView(this);
        t.setText(text);
        t.setTextColor(color);
        t.setTextSize(TypedValue.COMPLEX_UNIT_SP, sp);
        if (bold) t.setTypeface(Typeface.DEFAULT, Typeface.BOLD);
        return t;
    }

    private void build() {
        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.HORIZONTAL);
        root.setBackgroundColor(STEEL);
        root.setPadding(dp(this, 36), dp(this, 24), dp(this, 36), dp(this, 24));

        LinearLayout left = new LinearLayout(this);
        left.setOrientation(LinearLayout.VERTICAL);
        left.setGravity(Gravity.CENTER_VERTICAL);
        TextView title = label("TEKKEN 5", 44, TEXT, true);
        title.setShadowLayer(dp(this, 10), 0, 0, RED);
        left.addView(title);
        left.addView(label("Native Recomp", 22, RED, true));
        left.addView(label(BuildInfo.VERSION + "  ·  ARM64", 13, DIM, false));
        status = label("", 15, TEXT, false);
        status.setPadding(0, dp(this, 24), dp(this, 16), 0);
        left.addView(status);
        root.addView(left, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.MATCH_PARENT, 1f));

        LinearLayout menu = new LinearLayout(this);
        menu.setOrientation(LinearLayout.VERTICAL);
        Button play = item(menu, Texts.get("play"), v -> start(store.edition(), false));
        item(menu, Texts.get("edition"), v -> chooseEdition());
        item(menu, Texts.get("choose_disc"), v -> pickDisc());
        item(menu, Texts.get("settings"), v -> start(store.edition(), true));
        item(menu, Texts.get("touch"), v -> touchSettings());
        item(menu, Texts.get("saves"), v -> saves());
        item(menu, Texts.get("diagnostics"), v -> exportDiagnostics());
        item(menu, Texts.get("language"), v -> chooseLanguage());
        item(menu, Texts.get("about"), v -> about());
        item(menu, Texts.get("exit"), v -> finishAndRemoveTask());
        ScrollView scroll = new ScrollView(this);
        scroll.addView(menu);
        root.addView(scroll, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.MATCH_PARENT, 1f));
        setContentView(root);
        play.requestFocus();
    }

    private Button item(LinearLayout menu, String text, View.OnClickListener l) {
        Button b = styled(this, text);
        b.setOnClickListener(l);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.bottomMargin = dp(this, 8);
        menu.addView(b, lp);
        return b;
    }

    private void refresh() {
        String e = store.edition();
        StringBuilder s = new StringBuilder();
        s.append(Texts.get("edition")).append(": ").append(Store.editionName(e)).append("\n");
        if (store.disc(e) == null) s.append(Texts.get("no_disc"));
        else s.append(Texts.get("disc_ok")).append(": ").append(store.discName(e));
        if (GenService.state.running) s.append("\n").append(Texts.get("gen_title")).append(": ").append(GenService.stepText(GenService.state));
        else if (Generator.bundled(this, e) == null && !Generator.ready(this, e)) s.append("\n").append(Texts.get("gen_needed"));
        if (!Diagnostics.hasVulkan11(this)) s.append("\n\n").append(Texts.get("vulkan_missing"));
        status.setText(s.toString());
    }

    private AlertDialog.Builder dialog(String title) {
        return new AlertDialog.Builder(this, android.R.style.Theme_DeviceDefault_Dialog_Alert).setTitle(title);
    }

    private void toast(String s) { Toast.makeText(this, s, Toast.LENGTH_LONG).show(); }

    // ---- playing

    private void start(String edition, boolean setup) {
        if (store.disc(edition) == null) {
            toast(Texts.get("no_disc"));
            pickDisc();
            return;
        }
        // The permission may have been taken back (the file moved, the card removed): check before the game's process starts.
        try (android.os.ParcelFileDescriptor p = getContentResolver().openFileDescriptor(store.disc(edition), "r")) {
            if (p == null) throw new java.io.IOException();
        } catch (Exception ex) {
            toast(Texts.get("disc_lost"));
            store.forgetDisc(edition);
            refresh();
            return;
        }
        store.setEdition(edition);
        // Model B: the game is built here from the disc the first time (an APK with the game inside, model A, needs nothing)
        if (Generator.bundled(this, edition) == null && !Generator.ready(this, edition)) {
            generate(edition, setup);
            return;
        }
        getSharedPreferences("tekken5", MODE_PRIVATE).edit().putLong("started", System.currentTimeMillis()).apply();
        Intent i = new Intent(this, GameActivity.class);
        i.putExtra(GameActivity.EXTRA_EDITION, edition);
        i.putExtra(GameActivity.EXTRA_SETUP, setup);
        startActivity(i);
    }

    // ---- model B: building the game from the disc

    private void generate(String edition, boolean setup) {
        if (GenService.state.running) {
            progress(edition, setup);
            return;
        }
        int cores = Runtime.getRuntime().availableProcessors();
        final int[] jobs = {Math.min(4, cores), Math.max(1, cores), Math.min(2, cores)};
        String[] speeds = {Texts.get("gen_normal") + " (" + jobs[0] + ")", Texts.get("gen_fast") + " (" + jobs[1] + ")", Texts.get("gen_gentle") + " (" + jobs[2] + ")"};
        final int[] pick = {0};
        dialog(Texts.get("gen_title")).setSingleChoiceItems(speeds, 0, (d, w) -> pick[0] = w)
            .setMessage(null).setPositiveButton(Texts.get("gen_start"), (d, w) -> {
                if (Build.VERSION.SDK_INT >= 33 && checkSelfPermission("android.permission.POST_NOTIFICATIONS") != android.content.pm.PackageManager.PERMISSION_GRANTED)
                    requestPermissions(new String[] {"android.permission.POST_NOTIFICATIONS"}, 7);  // the generation goes on without it
                GenService.start(this, edition, jobs[pick[0]]);
                progress(edition, setup);
            }).setNegativeButton(Texts.get("cancel"), null).show();
        toast(Texts.get("gen_explain"));
    }

    private void progress(String edition, boolean setup) {
        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        int pad = dp(this, 20);
        box.setPadding(pad, pad, pad, pad);
        TextView text = new TextView(this);
        text.setText(Texts.get("gen_explain"));
        ProgressBar bar = new ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal);
        bar.setMax(1000);
        TextView step = new TextView(this);
        box.addView(text);
        box.addView(bar);
        box.addView(step);
        AlertDialog d = dialog(Texts.get("gen_title")).setView(box).setCancelable(false)
            .setPositiveButton(Texts.get("gen_background"), null)
            .setNegativeButton(Texts.get("cancel"), (x, w) -> GenService.cancel(this)).create();
        GenService.Watcher watch = s -> {
            bar.setProgress((int) (1000L * s.done / Math.max(1, s.total)));
            long min = (android.os.SystemClock.elapsedRealtime() - s.started) / 60000;
            step.setText(GenService.stepText(s) + "\n" + min + " min");
            if (s.finished) {
                GenService.watcher = null;
                if (d.isShowing()) d.dismiss();
                refresh();
                if (s.ok) {
                    toast(Texts.get("gen_done"));
                    start(edition, setup);
                } else if (!"cancelled".equals(s.error)) {
                    dialog(Texts.get("gen_failed")).setMessage(s.error).setPositiveButton(Texts.get("diagnostics"), (x, w) -> exportDiagnostics())
                        .setNegativeButton(Texts.get("close"), null).show();
                }
            }
        };
        d.setOnDismissListener(x -> {
            if (GenService.watcher == watch) GenService.watcher = null;
            refresh();
        });
        GenService.watcher = watch;
        d.show();
        watch.changed(GenService.state);
    }

    private void chooseEdition() {
        String[] names = {Store.editionName(Store.PAL), Store.editionName(Store.US)};
        int now = Store.US.equals(store.edition()) ? 1 : 0;
        dialog(Texts.get("edition")).setSingleChoiceItems(names, now, (d, which) -> {
            store.setEdition(which == 1 ? Store.US : Store.PAL);
            d.dismiss();
            refresh();
        }).show();
    }

    private void pickDisc() {
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        i.addCategory(Intent.CATEGORY_OPENABLE);
        i.setType("*/*");
        i.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION);
        try {
            startActivityForResult(i, PICK_DISC);
        } catch (Exception e) {
            toast(Texts.get("failed"));
        }
    }

    private void discChosen(Uri uri) {
        try {
            getContentResolver().takePersistableUriPermission(uri, Intent.FLAG_GRANT_READ_URI_PERMISSION);
        } catch (Exception ignored) {  // some providers give only a temporary permission: it still works for now
        }
        int[] why = new int[1];
        String e = Disc.edition(this, uri, why);
        if (e == null) {
            toast(Texts.get(why[0] == Disc.UNREADABLE ? "disc_unreadable" : "disc_unknown"));
            try {
                getContentResolver().releasePersistableUriPermission(uri, Intent.FLAG_GRANT_READ_URI_PERMISSION);
            } catch (Exception ignored) {
            }
            return;
        }
        Uri old = store.disc(e);
        if (old != null && !old.equals(uri)) {
            try {
                getContentResolver().releasePersistableUriPermission(old, Intent.FLAG_GRANT_READ_URI_PERMISSION);
            } catch (Exception ignored) {
            }
        }
        store.setDisc(e, uri, Disc.name(this, uri));
        refresh();
        toast(Store.editionName(e));
    }

    // ---- touch controls

    private void touchSettings() {
        LinearLayout v = new LinearLayout(this);
        v.setOrientation(LinearLayout.VERTICAL);
        v.setPadding(dp(this, 20), dp(this, 8), dp(this, 20), 0);
        v.addView(label(Texts.get("touch_mode"), 14, DIM, false));
        RadioGroup mode = new RadioGroup(this);
        String[] modes = {"auto", "on", "off"};
        String now = store.prefs().getString("touch_mode", "auto");
        for (int n = 0; n < modes.length; n++) {
            RadioButton r = new RadioButton(this);
            r.setId(100 + n);
            r.setText(Texts.get("touch_" + modes[n]));
            mode.addView(r);
            if (modes[n].equals(now)) mode.check(100 + n);
        }
        v.addView(mode);
        v.addView(label(Texts.get("opacity"), 14, DIM, false));
        SeekBar opacity = new SeekBar(this);
        opacity.setMax(90);
        opacity.setProgress(store.prefs().getInt("touch_opacity", 45) - 10);
        v.addView(opacity);
        v.addView(label(Texts.get("size"), 14, DIM, false));
        SeekBar size = new SeekBar(this);
        size.setMax(100);
        size.setProgress(store.prefs().getInt("touch_size", 100) - 60);
        v.addView(size);
        CheckBox stick = new CheckBox(this);
        stick.setText(Texts.get("stick"));
        stick.setChecked(store.prefs().getBoolean("touch_stick", false));
        v.addView(stick);
        Button edit = styled(this, Texts.get("edit_layout"));
        v.addView(edit);
        ScrollView s = new ScrollView(this);
        s.addView(v);
        Runnable save = () -> store.prefs().edit().putString("touch_mode", modes[Math.max(0, mode.getCheckedRadioButtonId() - 100)]).putInt("touch_opacity", opacity.getProgress() + 10)
                                  .putInt("touch_size", size.getProgress() + 60).putBoolean("touch_stick", stick.isChecked()).apply();
        AlertDialog d = dialog(Texts.get("touch")).setView(s).setPositiveButton(Texts.get("save"), (x, w) -> save.run())
                            .setNegativeButton(Texts.get("cancel"), null).create();
        edit.setOnClickListener(x -> {
            save.run();
            d.dismiss();
            startActivity(new Intent(this, TouchEditorActivity.class));
        });
        d.show();
    }

    // ---- saved games

    private File card() { return new File(store.userDir(store.edition()), "memcard1.ps2"); }

    private void saves() {
        String[] items = {Texts.get("export_card"), Texts.get("import_card")};
        dialog(Texts.get("saves") + " · " + Store.editionName(store.edition())).setItems(items, (d, which) -> {
            if (which == 0) {
                if (!card().isFile()) {
                    toast(Texts.get("no_card"));
                    return;
                }
                Intent i = new Intent(Intent.ACTION_CREATE_DOCUMENT);
                i.addCategory(Intent.CATEGORY_OPENABLE);
                i.setType("application/octet-stream");
                i.putExtra(Intent.EXTRA_TITLE, "tekken5-" + store.edition() + "-memcard1.ps2");
                startActivityForResult(i, EXPORT_CARD);
            } else {
                dialog(Texts.get("import_card")).setMessage(Texts.get("import_confirm")).setPositiveButton(Texts.get("yes"), (x, w) -> {
                    Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
                    i.addCategory(Intent.CATEGORY_OPENABLE);
                    i.setType("*/*");
                    startActivityForResult(i, IMPORT_CARD);
                }).setNegativeButton(Texts.get("no"), null).show();
            }
        }).show();
    }

    private void exportCard(Uri to) {
        try (InputStream in = new FileInputStream(card()); OutputStream out = getContentResolver().openOutputStream(to)) {
            Diagnostics.copy(in, out);
            toast(Texts.get("done"));
        } catch (Exception e) {
            toast(Texts.get("failed"));
        }
    }

    private void importCard(Uri from) {
        byte[] data = new byte[CARD_BYTES];
        try (InputStream in = getContentResolver().openInputStream(from)) {
            int got = 0;
            for (int n; got < data.length && (n = in.read(data, got, data.length - got)) > 0;) got += n;
            if (got != data.length || in.read() != -1) throw new IllegalArgumentException();
            byte[] magic = "Sony PS2 Memory Card Format".getBytes(StandardCharsets.US_ASCII);
            boolean formatted = true, blank = true;
            for (int k = 0; k < magic.length; k++) formatted &= data[k] == magic[k];
            for (int k = 0; k < 512; k++) blank &= data[k] == (byte) 0xff;
            if (!formatted && !blank) throw new IllegalArgumentException();
        } catch (IllegalArgumentException e) {
            toast(Texts.get("bad_card"));
            return;
        } catch (Exception e) {
            toast(Texts.get("failed"));
            return;
        }
        File card = card(), bak = new File(card.getPath() + ".bak"), part = new File(card.getPath() + ".part");
        try {
            if (card.isFile()) {
                try (InputStream in = new FileInputStream(card); OutputStream out = new FileOutputStream(bak)) {
                    Diagnostics.copy(in, out);
                }
            }
            try (FileOutputStream out = new FileOutputStream(part)) {
                out.write(data);
                out.getFD().sync();
            }
            if (!part.renameTo(card)) throw new java.io.IOException();
            toast(Texts.get("done"));
        } catch (Exception e) {
            part.delete();
            toast(Texts.get("failed"));
        }
    }

    // ---- diagnostics, language, about

    private void exportDiagnostics() {
        Intent i = new Intent(Intent.ACTION_CREATE_DOCUMENT);
        i.addCategory(Intent.CATEGORY_OPENABLE);
        i.setType("application/zip");
        i.putExtra(Intent.EXTRA_TITLE, "tekken5-android-diagnostics.zip");
        startActivityForResult(i, EXPORT_DIAG);
    }

    private void chooseLanguage() {
        int now = 1;
        for (int n = 0; n < Texts.LANGUAGES.length; n++) if (Texts.LANGUAGES[n].equals(Texts.lang)) now = n;
        dialog(Texts.get("language")).setSingleChoiceItems(Texts.LANGUAGE_NAMES, now, (d, which) -> {
            store.setLanguage(Texts.LANGUAGES[which]);
            d.dismiss();
            build();
            refresh();
        }).show();
    }

    private void about() {
        StringBuilder s = new StringBuilder();
        s.append(Texts.get("about_text")).append("\n\n");
        s.append(Texts.get("controls_help")).append("\n\n");
        String pads = Diagnostics.controllers();
        s.append(Texts.get("controllers_seen")).append(": ").append(pads.isEmpty() ? Texts.get("none") : "\n" + pads).append("\n\n");
        s.append(Diagnostics.device()).append("\nVulkan ").append(Diagnostics.vulkanText(Diagnostics.vulkanVersion(this))).append("\n\n");
        s.append(BuildInfo.VERSION).append("\n").append(BuildInfo.SOURCE);
        dialog(Texts.get("about")).setMessage(s.toString()).setPositiveButton(Texts.get("close"), null)
            .setNeutralButton(Texts.get("licenses"), (d, w) -> licenses()).show();
    }

    private void licenses() {
        StringBuilder s = new StringBuilder();
        for (String f : new String[] {"NOTICE", "LICENSE", "licenses/SDL3-Zlib.txt", "licenses/ps2-web-recomp-MIT.txt", "licenses/ps2-web-recomp-ipu-tables-BSD-2-Clause.txt"}) {
            try (BufferedReader r = new BufferedReader(new InputStreamReader(getAssets().open(f), StandardCharsets.UTF_8))) {
                s.append("==== ").append(f).append(" ====\n");
                for (String line; (line = r.readLine()) != null;) s.append(line).append("\n");
                s.append("\n");
            } catch (Exception ignored) {
            }
        }
        TextView t = label(s.toString(), 11, TEXT, false);
        t.setTypeface(Typeface.MONOSPACE);
        t.setPadding(dp(this, 16), dp(this, 8), dp(this, 16), dp(this, 8));
        ScrollView sv = new ScrollView(this);
        sv.addView(t);
        dialog(Texts.get("licenses")).setView(sv).setPositiveButton(Texts.get("close"), null).show();
    }

    /** The game's process ended by a crash since it was last started from here: say so once, and offer the diagnostics. */
    private void crashNotice() {
        if (Build.VERSION.SDK_INT < 30) return;
        List<ApplicationExitInfo> exits = Diagnostics.exits(this);
        if (exits == null || exits.isEmpty()) return;
        long seen = store.prefs().getLong("crash_seen", 0);
        for (ApplicationExitInfo x : exits) {
            if (x.getTimestamp() <= seen) break;
            if (!x.getProcessName().endsWith(":game")) continue;
            store.prefs().edit().putLong("crash_seen", exits.get(0).getTimestamp()).apply();
            if (Diagnostics.isCrash(x)) {
                dialog(Texts.get("diagnostics")).setMessage(Texts.get("crashed")).setPositiveButton(Texts.get("diagnostics"), (d, w) -> exportDiagnostics())
                    .setNegativeButton(Texts.get("close"), null).show();
            }
            return;
        }
    }

    @Override
    protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if (result != RESULT_OK || data == null || data.getData() == null) return;
        Uri uri = data.getData();
        switch (request) {
        case PICK_DISC: discChosen(uri); break;
        case EXPORT_CARD: exportCard(uri); break;
        case IMPORT_CARD: importCard(uri); break;
        case EXPORT_DIAG:
            try {
                Diagnostics.export(this, store, uri);
                toast(Texts.get("done"));
            } catch (Exception e) {
                toast(Texts.get("failed"));
            }
            break;
        default: break;
        }
    }
}
