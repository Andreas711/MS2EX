package io.github.andreas711.ms2ex;

import android.content.Context;
import android.content.pm.ApplicationInfo;
import android.graphics.Rect;
import android.hardware.display.DisplayManager;
import android.os.Build;
import android.os.Bundle;
import android.view.Display;
import android.view.DisplayCutout;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowManager;

import org.libsdl.app.SDLActivity;
import org.libsdl.app.SDLSurface;

import java.util.Collections;

/** SDL's activity, which starts the game (src/platform/sdl3/main.cpp), and what only Java can ask a phone for. */
public final class GameActivity extends SDLActivity {
    private static final int FAST_SCREEN = COMMAND_USER;       // phone.cpp

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        if (mSurface == null) return;       // SDL could not start and says why
        // Android would lay a grey veil over the game as soon as a key or a gamepad is used.
        mSurface.setDefaultFocusHighlightEnabled(false);
        View all = getWindow().getDecorView();
        // The thumb on the stick is close to the edge, where a phone takes it for its own gesture.
        if (Build.VERSION.SDK_INT >= 29) {
            all.addOnLayoutChangeListener((view, left, top, right, bottom, a, b, c, d) ->
                    view.setSystemGestureExclusionRects(Collections.singletonList(new Rect(0, 0, right - left, bottom - top))));
        }
        getSystemService(DisplayManager.class).registerDisplayListener(new DisplayManager.DisplayListener() {
            private float rate = 0.0f;

            @Override
            public void onDisplayAdded(int id) {}

            @Override
            public void onDisplayRemoved(int id) {}

            // SDL looks at the screen's rate only when the surface changes.
            @Override
            public void onDisplayChanged(int id) {
                Display display = getWindowManager().getDefaultDisplay();
                if (mSurface == null || display.getRefreshRate() == rate || mSurface.getWidth() == 0) return;
                rate = display.getRefreshRate();
                android.util.DisplayMetrics screen = new android.util.DisplayMetrics();
                display.getRealMetrics(screen);
                nativeSetScreenResolution(mSurface.getWidth(), mSurface.getHeight(), screen.widthPixels, screen.heightPixels, screen.density, rate);
                onNativeResize();
            }
        }, null);
    }

    @Override
    protected SDLSurface createSDLSurface(Context context) {
        return new SDLSurface(context) {
            // SDL would keep the controls away from the phone's bars as well, which are hidden during the game. Only a camera is in the way.
            @Override
            public WindowInsets onApplyWindowInsets(View view, WindowInsets insets) {
                DisplayCutout camera = Build.VERSION.SDK_INT >= 28 ? insets.getDisplayCutout() : null;
                if (camera == null) onNativeInsetsChanged(0, 0, 0, 0);
                else onNativeInsetsChanged(camera.getSafeInsetLeft(), camera.getSafeInsetRight(), camera.getSafeInsetTop(), camera.getSafeInsetBottom());
                return insets;
            }
        };
    }

    @Override
    protected boolean onUnhandledMessage(int command, Object param) {
        if (command != FAST_SCREEN) return false;
        WindowManager.LayoutParams window = getWindow().getAttributes();
        window.preferredDisplayModeId = 0;
        if (param instanceof Integer && (Integer) param != 0) {
            Display display = getWindowManager().getDefaultDisplay();
            Display.Mode best = display.getMode();
            for (Display.Mode mode : display.getSupportedModes()) {
                if (mode.getPhysicalWidth() == best.getPhysicalWidth() && mode.getPhysicalHeight() == best.getPhysicalHeight()
                        && mode.getRefreshRate() > best.getRefreshRate()) best = mode;
            }
            window.preferredDisplayModeId = best.getModeId();
        }
        getWindow().setAttributes(window);
        return true;
    }

    /** The options of the command line, for tests: am start ... --es args "--periods 600". Only in builds that can be debugged. */
    @Override
    protected String[] getArguments() {
        String given = getIntent().getStringExtra("args");
        if (given == null || (getApplicationInfo().flags & ApplicationInfo.FLAG_DEBUGGABLE) == 0) return new String[0];
        return given.trim().split("\\s+");
    }
}
