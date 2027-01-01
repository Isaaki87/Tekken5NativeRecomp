// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
package org.tekken5nativerecomp;

import android.content.Context;
import android.content.SharedPreferences;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.RectF;
import android.view.HapticFeedbackConstants;
import android.view.MotionEvent;
import android.view.View;

/**
 * The on-screen controller: a view of its own above the game's surface, so the game's picture never carries it and, hidden,
 * it costs nothing (it is removed from the layout). Every finger is followed on its own; each change sends the whole state
 * to the game at once, as a real controller would, with no made-up sequences.
 *
 * In edit mode the same view moves the controls instead of pressing them; the layout is kept as fractions of the screen.
 */
final class TouchOverlay extends View {
    interface Sink {
        void state(int buttons, float x, float y);
    }

    // Bit numbers are SDL_GamepadButton values; 15 and 16 are the triggers (see host/play/android.cpp).
    static final int SOUTH = 0, EAST = 1, WEST = 2, NORTH = 3, BACK = 4, GUIDE = 5, START = 6, L1 = 9, R1 = 10, UP = 11, DOWN = 12,
                     LEFT = 13, RIGHT = 14, L2 = 15, R2 = 16;

    static final class Control {
        final String id, label;
        final int bit;      // -1: the directional pad or the stick
        final float dx, dy, dr;  // default centre (fractions of width and height) and radius (fraction of the height)
        final int shape;    // 0 round, 1 rounded rectangle
        float x, y;

        Control(String id, String label, int bit, float dx, float dy, float dr, int shape) {
            this.id = id;
            this.label = label;
            this.bit = bit;
            this.dx = dx;
            this.dy = dy;
            this.dr = dr;
            this.shape = shape;
        }
    }

    final Control[] controls = {
        new Control("pad", "", -1, 0.14f, 0.68f, 0.17f, 0),
        new Control("north", "\u25B3", NORTH, 0.87f, 0.53f, 0.066f, 0),
        new Control("west", "\u25A1", WEST, 0.80f, 0.68f, 0.066f, 0),
        new Control("east", "\u25CB", EAST, 0.94f, 0.68f, 0.066f, 0),
        new Control("south", "\u2715", SOUTH, 0.87f, 0.83f, 0.066f, 0),
        new Control("l1", "L1", L1, 0.07f, 0.31f, 0.055f, 1),
        new Control("l2", "L2", L2, 0.07f, 0.14f, 0.055f, 1),
        new Control("r1", "R1", R1, 0.93f, 0.31f, 0.055f, 1),
        new Control("r2", "R2", R2, 0.93f, 0.14f, 0.055f, 1),
        new Control("select", "SELECT", BACK, 0.41f, 0.93f, 0.042f, 1),
        new Control("start", "START", START, 0.59f, 0.93f, 0.042f, 1),
        new Control("menu", "\u2261", GUIDE, 0.50f, 0.07f, 0.042f, 0),
    };

    private final SharedPreferences prefs;
    private final Paint fill = new Paint(Paint.ANTI_ALIAS_FLAG), edge = new Paint(Paint.ANTI_ALIAS_FLAG), text = new Paint(Paint.ANTI_ALIAS_FLAG);
    private Sink sink;
    private boolean editing, stick;
    private float opacity = 0.45f, scale = 1.0f;
    private int sent = -1;
    private float sentX, sentY;
    // The finger on the pad, by pointer id (-1: none); its offset from the pad's centre.
    private int padPointer = -1;
    private float padX, padY;
    private Control dragged;
    private int dragPointer = -1;
    private final boolean vibrate;

    TouchOverlay(Context c, SharedPreferences prefs, Sink sink) {
        super(c);
        this.prefs = prefs;
        this.sink = sink;
        vibrate = prefs.getBoolean("touch_vibrate", true);
        load();
        text.setTextAlign(Paint.Align.CENTER);
        text.setFakeBoldText(true);
        edge.setStyle(Paint.Style.STROKE);
        setHapticFeedbackEnabled(true);
    }

    void load() {
        opacity = prefs.getInt("touch_opacity", 45) / 100f;
        scale = prefs.getInt("touch_size", 100) / 100f;
        stick = prefs.getBoolean("touch_stick", false);
        for (Control k : controls) {
            k.x = prefs.getFloat("touch_" + k.id + "_x", k.dx);
            k.y = prefs.getFloat("touch_" + k.id + "_y", k.dy);
        }
        invalidate();
    }

    void saveLayout() {
        SharedPreferences.Editor e = prefs.edit();
        for (Control k : controls) e.putFloat("touch_" + k.id + "_x", k.x).putFloat("touch_" + k.id + "_y", k.y);
        e.apply();
    }

    void resetLayout() {
        SharedPreferences.Editor e = prefs.edit();
        for (Control k : controls) {
            k.x = k.dx;
            k.y = k.dy;
            e.remove("touch_" + k.id + "_x").remove("touch_" + k.id + "_y");
        }
        e.apply();
        invalidate();
    }

    void setEditing(boolean on) {
        editing = on;
        invalidate();
    }

    void setLook(float opacity, float scale, boolean stick) {
        this.opacity = opacity;
        this.scale = scale;
        this.stick = stick;
        invalidate();
    }

    /** Let every control go (the overlay is hidden or the game lost focus). */
    void release() {
        padPointer = -1;
        dragPointer = -1;
        dragged = null;
        send(0, 0, 0);
        invalidate();
    }

    private float radius(Control k) { return k.dr * getHeight() * scale; }

    private RectF box(Control k) {
        float r = radius(k), cx = k.x * getWidth(), cy = k.y * getHeight(), w = k.bit == BACK || k.bit == START ? r * 2.0f : r * 1.5f;
        return new RectF(cx - w, cy - r * 0.75f, cx + w, cy + r * 0.75f);
    }

    private boolean hit(Control k, float x, float y) {
        float cx = k.x * getWidth(), cy = k.y * getHeight(), r = radius(k);
        if (k.shape == 1) {
            RectF b = box(k);
            b.inset(-r * 0.25f, -r * 0.25f);
            return b.contains(x, y);
        }
        float reach = k.bit < 0 ? r * 1.25f : r * 1.2f;  // a little beyond the drawing: thumbs are wide
        return (x - cx) * (x - cx) + (y - cy) * (y - cy) <= reach * reach;
    }

    @Override
    protected void onDraw(Canvas c) {
        int a = Math.round(255 * (editing ? Math.max(opacity, 0.6f) : opacity));
        text.setTextSize(getHeight() * 0.035f * scale);
        edge.setStrokeWidth(Math.max(2f, getHeight() * 0.004f));
        int held = sent < 0 ? 0 : sent;
        for (Control k : controls) {
            float cx = k.x * getWidth(), cy = k.y * getHeight(), r = radius(k);
            boolean down = k.bit >= 0 ? (held & (1 << k.bit)) != 0 : padPointer >= 0;
            fill.setColor(down ? Color.argb(a, 200, 30, 30) : Color.argb(a * 2 / 3, 24, 24, 28));
            edge.setColor(editing && k == dragged ? Color.argb(255, 255, 80, 60) : Color.argb(a, 200, 200, 205));
            if (k.bit < 0) {
                c.drawCircle(cx, cy, r, fill);
                c.drawCircle(cx, cy, r, edge);
                if (stick) {
                    float kx = cx + (padPointer >= 0 ? sentX * r * 0.6f : 0), ky = cy + (padPointer >= 0 ? sentY * r * 0.6f : 0);
                    fill.setColor(Color.argb(a, 150, 150, 155));
                    c.drawCircle(kx, ky, r * 0.42f, fill);
                } else {
                    text.setColor(Color.argb(a, 230, 230, 235));
                    float t = text.getTextSize() * 0.35f;
                    c.drawText("\u25B2", cx, cy - r * 0.58f + t, text);
                    c.drawText("\u25BC", cx, cy + r * 0.58f + t, text);
                    c.drawText("\u25C0", cx - r * 0.58f, cy + t, text);
                    c.drawText("\u25B6", cx + r * 0.58f, cy + t, text);
                    for (int bit = UP; bit <= RIGHT; bit++) {
                        if ((held & (1 << bit)) == 0) continue;
                        float ox = bit == LEFT ? -0.58f : bit == RIGHT ? 0.58f : 0, oy = bit == UP ? -0.58f : bit == DOWN ? 0.58f : 0;
                        fill.setColor(Color.argb(a, 200, 30, 30));
                        c.drawCircle(cx + ox * r, cy + oy * r, r * 0.22f, fill);
                    }
                }
            } else if (k.shape == 1) {
                RectF b = box(k);
                c.drawRoundRect(b, r * 0.35f, r * 0.35f, fill);
                c.drawRoundRect(b, r * 0.35f, r * 0.35f, edge);
                text.setColor(Color.argb(a, 230, 230, 235));
                float size = text.getTextSize();
                if (k.label.length() > 3) text.setTextSize(size * 0.7f);
                c.drawText(k.label, cx, cy + text.getTextSize() * 0.35f, text);
                text.setTextSize(size);
            } else {
                c.drawCircle(cx, cy, r, fill);
                c.drawCircle(cx, cy, r, edge);
                text.setColor(Color.argb(a, 230, 230, 235));
                c.drawText(k.label, cx, cy + text.getTextSize() * 0.35f, text);
            }
        }
        if (editing) {
            text.setColor(Color.argb(230, 255, 255, 255));
            c.drawText(Texts.get("edit_hint"), getWidth() * 0.5f, getHeight() * 0.5f, text);
        }
    }

    @Override
    public boolean onTouchEvent(MotionEvent e) {
        return editing ? edit(e) : press(e);
    }

    private boolean edit(MotionEvent e) {
        int i = e.getActionIndex();
        switch (e.getActionMasked()) {
        case MotionEvent.ACTION_DOWN:
        case MotionEvent.ACTION_POINTER_DOWN:
            if (dragged != null) break;
            for (int n = controls.length - 1; n >= 0; n--) {
                if (hit(controls[n], e.getX(i), e.getY(i))) {
                    dragged = controls[n];
                    dragPointer = e.getPointerId(i);
                    break;
                }
            }
            break;
        case MotionEvent.ACTION_MOVE:
            if (dragged == null) break;
            int p = e.findPointerIndex(dragPointer);
            if (p < 0) break;
            dragged.x = Math.min(1f, Math.max(0f, e.getX(p) / getWidth()));
            dragged.y = Math.min(1f, Math.max(0f, e.getY(p) / getHeight()));
            invalidate();
            break;
        case MotionEvent.ACTION_UP:
        case MotionEvent.ACTION_POINTER_UP:
        case MotionEvent.ACTION_CANCEL:
            if (e.getActionMasked() == MotionEvent.ACTION_CANCEL || e.getPointerId(i) == dragPointer) {
                dragged = null;
                dragPointer = -1;
                invalidate();
            }
            break;
        default: break;
        }
        return true;
    }

    private boolean press(MotionEvent e) {
        int action = e.getActionMasked(), lifted = -1;
        if (action == MotionEvent.ACTION_UP || action == MotionEvent.ACTION_POINTER_UP) lifted = e.getActionIndex();
        if (action == MotionEvent.ACTION_CANCEL) {
            release();
            return true;
        }
        if (action == MotionEvent.ACTION_DOWN || action == MotionEvent.ACTION_POINTER_DOWN) {
            int i = e.getActionIndex();
            if (padPointer < 0 && hit(controls[0], e.getX(i), e.getY(i))) padPointer = e.getPointerId(i);
        }
        int buttons = 0;
        float sx = 0, sy = 0;
        Control pad = controls[0];
        for (int i = 0; i < e.getPointerCount(); i++) {
            if (i == lifted) {
                if (e.getPointerId(i) == padPointer) padPointer = -1;
                continue;
            }
            float x = e.getX(i), y = e.getY(i);
            if (e.getPointerId(i) == padPointer) {
                float r = radius(pad);
                float vx = (x - pad.x * getWidth()) / r, vy = (y - pad.y * getHeight()) / r;
                float len = (float) Math.hypot(vx, vy);
                if (stick) {
                    if (len > 1f) {
                        vx /= len;
                        vy /= len;
                    }
                    sx = vx;
                    sy = vy;
                } else if (len > 0.28f) {
                    // Eight directions, 45 degrees each: the diagonals are as wide as the straight ones.
                    double angle = Math.toDegrees(Math.atan2(vy, vx));
                    int sector = (int) Math.floor(((angle + 360 + 22.5) % 360) / 45);
                    switch (sector) {
                    case 0: buttons |= 1 << RIGHT; break;
                    case 1: buttons |= (1 << RIGHT) | (1 << DOWN); break;
                    case 2: buttons |= 1 << DOWN; break;
                    case 3: buttons |= (1 << LEFT) | (1 << DOWN); break;
                    case 4: buttons |= 1 << LEFT; break;
                    case 5: buttons |= (1 << LEFT) | (1 << UP); break;
                    case 6: buttons |= 1 << UP; break;
                    default: buttons |= (1 << RIGHT) | (1 << UP); break;
                    }
                }
                continue;
            }
            // A finger between two face buttons presses both, as a thumb does on a real controller (Tekken's 1+2, 3+4).
            for (int n = 1; n < controls.length; n++) if (hit(controls[n], x, y)) buttons |= 1 << controls[n].bit;
        }
        send(buttons, sx, sy);
        return true;
    }

    private void send(int buttons, float x, float y) {
        if (buttons == sent && x == sentX && y == sentY) return;
        if (vibrate && sent >= 0 && (buttons & ~sent) != 0) performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);
        sent = buttons;
        sentX = x;
        sentY = y;
        if (sink != null) sink.state(buttons, x, y);
        invalidate();
    }
}
