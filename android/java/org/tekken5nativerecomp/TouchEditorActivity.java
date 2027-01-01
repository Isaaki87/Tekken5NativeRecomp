// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
package org.tekken5nativerecomp;

import android.app.Activity;
import android.graphics.Color;
import android.os.Bundle;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;

/** Moving the touch controls: the same overlay the game shows, in edit mode, over a plain background. */
public class TouchEditorActivity extends Activity {
    private TouchOverlay overlay;

    @Override
    protected void onCreate(Bundle saved) {
        super.onCreate(saved);
        Store store = new Store(this);
        FrameLayout root = new FrameLayout(this);
        root.setBackgroundColor(Color.rgb(14, 14, 17));
        overlay = new TouchOverlay(this, store.prefs(), null);
        overlay.setEditing(true);
        root.addView(overlay, new FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        LinearLayout bar = new LinearLayout(this);
        bar.setOrientation(LinearLayout.HORIZONTAL);
        bar.addView(button(Texts.get("save"), v -> {
            overlay.saveLayout();
            finish();
        }));
        bar.addView(button(Texts.get("reset_layout"), v -> overlay.resetLayout()));
        bar.addView(button(Texts.get("cancel"), v -> finish()));
        FrameLayout.LayoutParams lp = new FrameLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT, Gravity.CENTER_HORIZONTAL | Gravity.TOP);
        lp.topMargin = (int) (getResources().getDisplayMetrics().density * 56);
        root.addView(bar, lp);
        setContentView(root);
        LauncherActivity.immersive(this);
    }

    private Button button(String text, View.OnClickListener l) {
        Button b = LauncherActivity.styled(this, text);
        b.setOnClickListener(l);
        return b;
    }
}
