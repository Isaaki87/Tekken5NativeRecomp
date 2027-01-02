// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
package org.tekken5nativerecomp;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.app.Service;
import android.content.Context;
import android.content.Intent;
import android.content.pm.ServiceInfo;
import android.net.Uri;
import android.os.Build;
import android.os.Handler;
import android.os.IBinder;
import android.os.Looper;
import android.os.PowerManager;
import android.os.SystemClock;

import java.io.File;

/**
 * The generation (Generator) in a foreground service: Android does not end it while the player does something else, a partial
 * wake lock keeps the processor running with the screen off, and the notification shows where it is. One at a time.
 */
public class GenService extends Service {
    static final String EXTRA_EDITION = "edition", EXTRA_JOBS = "jobs", ACTION_CANCEL = "cancel";
    private static final String CHANNEL = "generate";
    private static final int ID = 5;

    /** What the launcher shows. Read on the main thread. */
    static final class State {
        String edition, step = "kit", error;
        int done, total = 1;
        boolean running, finished, ok;
        long started;
    }

    interface Watcher {
        void changed(State s);
    }

    static final State state = new State();
    static Watcher watcher;
    private static final Handler ui = new Handler(Looper.getMainLooper());

    private Generator generator;
    private PowerManager.WakeLock wake;
    private long lastNotified;

    static void start(Context c, String edition, int jobs) {
        Intent i = new Intent(c, GenService.class).putExtra(EXTRA_EDITION, edition).putExtra(EXTRA_JOBS, jobs);
        if (Build.VERSION.SDK_INT >= 26) c.startForegroundService(i);
        else c.startService(i);
    }

    static void cancel(Context c) {
        c.startService(new Intent(c, GenService.class).setAction(ACTION_CANCEL));
    }

    @Override
    public IBinder onBind(Intent i) { return null; }

    @Override
    public int onStartCommand(Intent intent, int flags, int id) {
        if (intent != null && ACTION_CANCEL.equals(intent.getAction())) {
            if (generator != null) generator.cancel();
            else stopSelf();
            return START_NOT_STICKY;
        }
        if (intent == null || state.running) return START_NOT_STICKY;
        String ed = Store.US.equals(intent.getStringExtra(EXTRA_EDITION)) ? Store.US : Store.PAL;
        int jobs = intent.getIntExtra(EXTRA_JOBS, 4);
        Store store = new Store(this);
        Uri disc = store.disc(ed);
        channel();
        Notification n = notification(Texts.get("gen_title"), Texts.get("gen_step_kit"), 0, 0);
        if (Build.VERSION.SDK_INT >= 29) startForeground(ID, n, ServiceInfo.FOREGROUND_SERVICE_TYPE_DATA_SYNC);
        else startForeground(ID, n);
        set(s -> {
            s.edition = ed;
            s.running = true;
            s.finished = false;
            s.ok = false;
            s.error = null;
            s.step = "kit";
            s.done = 0;
            s.total = 1;
            s.started = SystemClock.elapsedRealtime();
        });
        PowerManager pm = (PowerManager) getSystemService(Context.POWER_SERVICE);
        wake = pm.newWakeLock(PowerManager.PARTIAL_WAKE_LOCK, "tekken5:generate");
        wake.acquire(4 * 3600 * 1000L);
        File records = new File(store.userDir(ed), "registros");
        records.mkdirs();
        File log = new File(records, "generar.log");
        generator = new Generator(this, ed, disc, jobs, log, (step, done, total) -> progress(step, done, total));
        new Thread(() -> {
            String error = null;
            if (disc == null) error = Texts.get("no_disc");
            else {
                try {
                    generator.run();
                } catch (Generator.Failure f) {
                    error = f.getMessage();
                } catch (Throwable t) {
                    error = t.toString();
                }
            }
            final String e = error;
            ui.post(() -> done(e));
        }, "t5gen").start();
        return START_NOT_STICKY;
    }

    private void progress(String step, int done, int total) {
        ui.post(() -> {
            set(s -> {
                s.step = step;
                s.done = done;
                s.total = Math.max(1, total);
            });
            long now = SystemClock.elapsedRealtime();
            if (now - lastNotified < 1000 && done < total) return;
            lastNotified = now;
            manager().notify(ID, notification(Texts.get("gen_title"), stepText(state), done, total));
        });
    }

    private void done(String error) {
        set(s -> {
            s.running = false;
            s.finished = true;
            s.ok = error == null;
            s.error = error;
        });
        if (wake != null && wake.isHeld()) wake.release();
        stopForeground(true);
        manager().notify(ID + 1, notification(Texts.get("gen_title"), error == null ? Texts.get("gen_done") : Texts.get("gen_failed") + " " + error, 0, 0));
        generator = null;
        stopSelf();
    }

    static String stepText(State s) {
        switch (s.step) {
            case "compile":
                return Texts.get("gen_step_compile") + " " + s.done + " / " + s.total + " (" + (100 * s.done / Math.max(1, s.total)) + " %)";
            case "disc": return Texts.get("gen_step_disc");
            case "translate": return Texts.get("gen_step_translate");
            case "check": return Texts.get("gen_step_check");
            case "link": return Texts.get("gen_step_link");
            default: return Texts.get("gen_step_kit");
        }
    }

    private interface Edit {
        void apply(State s);
    }

    private static void set(Edit e) {
        e.apply(state);
        if (watcher != null) watcher.changed(state);
    }

    private NotificationManager manager() { return (NotificationManager) getSystemService(Context.NOTIFICATION_SERVICE); }

    private void channel() {
        if (Build.VERSION.SDK_INT >= 26)
            manager().createNotificationChannel(new NotificationChannel(CHANNEL, Texts.get("gen_title"), NotificationManager.IMPORTANCE_LOW));
    }

    private Notification notification(String title, String text, int done, int total) {
        Notification.Builder b = Build.VERSION.SDK_INT >= 26 ? new Notification.Builder(this, CHANNEL) : new Notification.Builder(this);
        PendingIntent open = PendingIntent.getActivity(this, 0, new Intent(this, LauncherActivity.class).addFlags(Intent.FLAG_ACTIVITY_SINGLE_TOP),
                                                       PendingIntent.FLAG_IMMUTABLE | PendingIntent.FLAG_UPDATE_CURRENT);
        b.setSmallIcon(android.R.drawable.stat_sys_download).setContentTitle(title).setContentText(text).setContentIntent(open).setOnlyAlertOnce(true);
        if (total > 0) b.setProgress(total, done, false).setOngoing(true);
        return b.build();
    }
}
