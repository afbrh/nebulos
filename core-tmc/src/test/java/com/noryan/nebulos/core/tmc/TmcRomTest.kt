package com.noryan.nebulos.core.tmc

import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

class TmcRomTest {
    @Test fun onlyTheListedDump() {
        val rom = byteArrayOf(1, 2, 3)
        assertTrue(TmcRom.isSupported(rom, TmcRom.sha1(rom)))
        assertFalse(TmcRom.isSupported(rom))
    }

    @Test fun titles() {
        assertTrue(TmcCore.isMinishCapTitle("The Legend of Zelda - The Minish Cap"))
        assertFalse(TmcCore.isMinishCapTitle("The Legend of Zelda - Oracle of Ages"))
    }
}
