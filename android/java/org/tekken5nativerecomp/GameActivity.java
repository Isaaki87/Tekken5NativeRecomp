// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
package org.tekken5nativerecomp;

import android.content.Context;
import android.content.Intent;
import android.hardware.input.InputManager;
import android.net.Uri;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.os.ParcelFileDescriptor;
import android.view.InputDevice;
import android.view.SurfaceHolder;
import android.view.ViewGroup;
import android.view.WindowManager;
import android.widget.Toast;

import org.libsdl.app.SDLActivity;
import org.libsdl.app.SDLSurface;

import java.io.File;
import java.util.ArrayList;

/**
 * The game, in a process of its own (":game"): each session starts from a clean process, as the game's code expects, and when it
 * ends the process goes with it. The launcher stays in the main process.
 *
 * Loads SDL3 and the edition's library (libtekken5pal.so or libtekken5us.so) and gives the game its arguments: the disc, opened
 * here through the storage access framework and handed over as a file descriptor (/proc/self/fd/N; the game never reopens it by
 * name), and the edition's own folder.
 */
public class GameActivity extends SDLActivity implements InputManager.InputDeviceListener {
    static final String EXTRA_EDITION = "edition", EXTRA_SETUP = "setup";

    static native void nativeTouch(int buttons, float x, float y);
    static native void nativeTouchOff();
    static native void nativeSurfaceLost();

    private static String edition = Store.PAL;
    private static boolean setup;
    private static String[] arguments = new String[0];
    private static volatile boolean loaded;

    private Store store;
    private File user;
    private TouchOverlay overlay;
    private boolean overlayShown;
    private InputManager inputs;
    private final Handler ui = new Handler(Looper.getMainLooper());

    /** IronGS must let the surface go while it still exists: before SDL's own handling. */
    static final class GameSurface extends SDLSurface {
        GameSurface(Context c) { super(c); }

        @Override
        public void surfaceDestroyed(SurfaceHolder holder) {
            if (loaded) {
                try {
                    nativeSurfaceLost();
                } catch (Throwable ignored) {
                }
            }
            super.surfaceDestroyed(holder);
        }
    }

    @Override
    protected void onCreate(Bundle saved) {
        Intent i = getIntent();
        edition = Store.US.equals(i.getStringExtra(EXTRA_EDITION)) ? Store.US : Store.PAL;
        setup = i.getBooleanExtra(EXTRA_SETUP, false);
        store = new Store(this);
        user = store.userDir(edition);
        Diagnostics.catchJavaCrashes(user);
        arguments = arguments();
        super.onCreate(saved);
        if (mBrokenLibraries) return;
        loaded = true;
        if (arguments.length == 0) {  // no disc: back to the launcher, which says why
            Toast.makeText(this, Texts.get("disc_lost"), Toast.LENGTH_LONG).show();
            finish();
            return;
        }
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        overlay = new TouchOverlay(this, store.prefs(), (b, x, y) -> nativeTouch(b, x, y));
        inputs = (InputManager) getSystemService(Context.INPUT_SERVICE);
        if (inputs != null) inputs.registerInputDeviceListener(this, ui);
        updateOverlay();
    }

    private String[] arguments() {
        Uri disc = store.disc(edition);
        if (disc == null) return new String[0];
        int fd;
        try {
            ParcelFileDescriptor pfd = getContentResolver().openFileDescriptor(disc, "r");
            if (pfd == null) return new String[0];
            fd = pfd.detachFd();  // this process owns it until it ends
        } catch (Exception e) {
            return new String[0];
        }
        ArrayList<String> a = new ArrayList<>();
        a.add("--iso");
        a.add("/proc/self/fd/" + fd);
        a.add("--user-dir");
        a.add(user.getAbsolutePath());
        if (setup) a.add("--setup");
        return a.toArray(new String[0]);
    }

    /** The game's library: inside the APK (model A) or built on this device from the disc (model B, Generator). */
    private String gameLibrary() {
        File inside = Generator.bundled(this, edition);
        return inside != null ? inside.getAbsolutePath() : Generator.library(this, edition).getAbsolutePath();
    }

    @Override
    public void loadLibraries() {
        System.loadLibrary("SDL3");
        System.load(gameLibrary());
    }

    @Override
    protected String getMainSharedObject() { return gameLibrary(); }

    @Override
    protected String[] getLibraries() {
        return new String[] {"SDL3", Store.US.equals(edition) ? "tekken5us" : "tekken5pal"};
    }

    @Override
    protected String[] getArguments() { return arguments; }

    @Override
    protected SDLSurface createSDLSurface(Context context) { return new GameSurface(context); }

    // Touch controls: Automatic shows them only while no controller is connected; a controller arriving hides them at once.

    static boolean controllerConnected() {
        for (int id : InputDevice.getDeviceIds()) {
            InputDevice d = InputDevice.getDevice(id);
            if (d == null || d.isVirtual()) continue;
            int s = d.getSources();
            if ((s & InputDevice.SOURCE_GAMEPAD) == InputDevice.SOURCE_GAMEPAD || (s & InputDevice.SOURCE_JOYSTICK) == InputDevice.SOURCE_JOYSTICK) return true;
        }
        return false;
    }

    private void updateOverlay() {
        if (overlay == null) return;
        String mode = store.prefs().getString("touch_mode", "auto");
        boolean want = "on".equals(mode) || ("auto".equals(mode) && !controllerConnected());
        if (want == overlayShown) return;
        overlayShown = want;
        ViewGroup layout = (ViewGroup) mLayout;
        if (want) {
            layout.addView(overlay, new ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        } else {
            overlay.release();
            layout.removeView(overlay);
            try {
                nativeTouchOff();
            } catch (Throwable ignored) {
            }
        }
    }

    @Override
    public void onInputDeviceAdded(int id) { updateOverlay(); }

    @Override
    public void onInputDeviceRemoved(int id) { updateOverlay(); }

    @Override
    public void onInputDeviceChanged(int id) { updateOverlay(); }

    @Override
    public void onWindowFocusChanged(boolean focus) {
        super.onWindowFocusChanged(focus);
        if (!focus && overlay != null && overlayShown) overlay.release();
    }

    @Override
    protected void onDestroy() {
        if (inputs != null) inputs.unregisterInputDeviceListener(this);
        super.onDestroy();
        if (mBrokenLibraries) return;
        // The game asked to start again (a new profile or graphics backend): the launcher starts a new process for it.
        File again = new File(user, "reiniciar");
        if (again.exists()) {
            again.delete();
            Intent i = new Intent(this, LauncherActivity.class);
            i.putExtra(LauncherActivity.EXTRA_PLAY_AGAIN, edition);
            i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_CLEAR_TOP | Intent.FLAG_ACTIVITY_SINGLE_TOP);
            startActivity(i);
        }
        android.os.Process.killProcess(android.os.Process.myPid());
    }
}
