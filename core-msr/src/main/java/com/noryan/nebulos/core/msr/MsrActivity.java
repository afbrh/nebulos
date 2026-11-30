// Adapted from msr2ds (native/android: MsrActivity.java), GPL-3.0-or-later; changed for Nebulos on 2026-11-29. See core-msr/NOTICE and core-msr/LICENSE.
package com.noryan.nebulos.core.msr;

import android.app.AlertDialog;
import android.app.Application;
import android.content.Intent;
import android.os.Bundle;
import android.system.ErrnoException;
import android.system.Os;
import android.util.Log;
import android.view.WindowManager;

import com.noryan.nebulos.api.crash.NebulosCrashGuard;
import com.noryan.nebulos.api.save.SaveRoot;
import com.noryan.nebulos.core.msr.sdl.SDLActivity;

import java.io.File;
import java.util.concurrent.CountDownLatch;

/**
 * Samus Returns (`:msr` process): the port's SDL2 program (libmsr_main.so, built from msr-src) with the port's own in-game menu and controls. The
 * game first runs "--direct" (the port reads its settings), which starts this screen again in a fresh process with the game's arguments
 * ({@link #relaunch}, as msr-native's own app does); the game's Quit ends it and returns to Nebulos.
 */
public class MsrActivity extends SDLActivity {
    private static final String TAG = "MsrActivity";
    static final String EXTRA_ARGS = "nebulos.msr.args";

    private final CountDownLatch ready = new CountDownLatch(1);

    @Override
    protected String[] getLibraries() {
        return new String[] {"msr_main"};   // SDL2 is inside it
    }

    /** SDL's thread, before the program starts; it stays here when the game cannot be started. */
    @Override
    protected String[] getArguments() {
        try {
            ready.await();
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
        }
        final String[] args = getIntent().getStringArrayExtra(EXTRA_ARGS);
        return args != null ? args : new String[] {"--direct"};
    }

    @Override
    protected void onCreate(Bundle state) {
        env("SDL_ACCELEROMETER_AS_JOYSTICK", "0");   // the accelerometer is not a controller
        SaveRoot.adopt(getIntent());
        final String problem = MsrFiles.prepare(this, getIntent().getStringExtra(MsrCore.EXTRA_ROM_PATH), this::env);
        if (problem == null) GpuDrivers.installBundled(this);   // before the program starts
        super.onCreate(state);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        if (problem == null) {
            ready.countDown();
        } else {
            Log.e(TAG, problem);
            new AlertDialog.Builder(this).setTitle(MsrCore.GAME_TITLE).setMessage(problem).setCancelable(false)
                .setPositiveButton("Close", (d, w) -> leave()).show();
        }
    }

    private void env(String name, String value) {
        try {
            Os.setenv(name, value, true);
        } catch (ErrnoException e) {
            Log.e(TAG, "setenv " + name + ": " + e);
        }
    }

    /** From the program (native/runtime/android.c): the screen again, in a new process, with these arguments; this process ends after it. */
    public void relaunch(String[] args) {
        final Intent next = new Intent(getIntent()).putExtra(EXTRA_ARGS, args);
        // to Nebulos' crash guard the next screen is a new launch, and this one ends here on purpose
        final String launch = next.getStringExtra(NebulosCrashGuard.EXTRA_LAUNCH_ID);
        if (launch != null) {
            NebulosCrashGuard.INSTANCE.store(this).finishClean(Application.getProcessName(), launch);
            NebulosCrashGuard.stamp(next, "msr", MsrCore.GAME_TITLE);
        }
        final Intent intent = new Intent(this, MsrRelaunchActivity.class);
        intent.putExtra(MsrRelaunchActivity.EXTRA_NEXT, next);
        intent.putExtra(MsrRelaunchActivity.EXTRA_PID, android.os.Process.myPid());
        intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
        startActivity(intent);
    }

    /** From the program: the game's Quit, back to Nebulos. */
    public void leave() {
        runOnUiThread(this::finishAndRemoveTask);
    }

    // What the port's own app offers its launcher and bug reports; not offered inside Nebulos (nothing is sent anywhere).
    public void pickGpuDriver() {}

    public void openUrl(String url) {}

    public int httpRequest(String method, String url, String headers, String bodyPath, String outPath) {
        return -1;
    }
}
