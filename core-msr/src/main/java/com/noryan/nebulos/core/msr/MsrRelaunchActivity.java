// Adapted from msr2ds (native/android: RelaunchActivity.java), GPL-3.0-or-later; changed for Nebulos on 2026-11-29. See core-msr/NOTICE and core-msr/LICENSE.
package com.noryan.nebulos.core.msr;

import android.app.Activity;
import android.content.Intent;
import android.os.Bundle;

/**
 * In a process of its own (":msrrelaunch"): ends the game's process and starts {@link MsrActivity} again with the intent it was given, then ends its
 * own, so that each start of the port's program has a fresh process.
 */
public class MsrRelaunchActivity extends Activity {
    static final String EXTRA_PID = "nebulos.msr.pid";
    static final String EXTRA_NEXT = "nebulos.msr.next";

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        final int pid = getIntent().getIntExtra(EXTRA_PID, -1);
        if (pid > 0) {
            android.os.Process.killProcess(pid);   // the program ends it too (_exit), whichever comes first
        }
        final Intent next = getIntent().getParcelableExtra(EXTRA_NEXT);
        if (next != null) {
            next.setClass(this, MsrActivity.class);
            next.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_CLEAR_TASK);
            startActivity(next);
        }
        finish();
        Runtime.getRuntime().exit(0);
    }
}
