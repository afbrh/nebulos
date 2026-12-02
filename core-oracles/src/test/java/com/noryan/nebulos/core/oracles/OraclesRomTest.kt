package com.noryan.nebulos.core.oracles

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class OraclesRomTest {
    @Test fun aKnownDumpNamesItsGame() {
        val rom = ByteArray(64) { it.toByte() }
        assertEquals("ages-eu", OraclesRom.game(rom, mapOf(OraclesRom.sha1(rom) to "ages-eu")))
        assertNull(OraclesRom.game(rom))
        assertEquals(setOf("ages", "seasons"), OraclesRom.KNOWN.values.toSet())
        assertEquals("Oracle of Ages", OraclesRom.title("ages-eu"))
        assertEquals("Oracle of Seasons", OraclesRom.title("seasons"))
    }

    @Test fun titles() {
        assertTrue(OraclesCore.isOracleTitle("The Legend of Zelda - Oracle of Ages"))
        assertTrue(OraclesCore.isOracleTitle("The Legend of Zelda - Oracle of Seasons"))
        assertFalse(OraclesCore.isOracleTitle("The Legend of Zelda - Link's Awakening"))
        assertFalse(OraclesCore.isOracleTitle("Ocarina of Time"))
    }
}
