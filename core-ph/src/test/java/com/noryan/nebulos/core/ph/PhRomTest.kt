package com.noryan.nebulos.core.ph

import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class PhRomTest {
    private fun image() = ByteArray(0x5000) { (it % 251).toByte() }
    private fun cleared() = image().also { it.fill(0, 0x200, 0x4000) }

    @Test fun aKnownDumpIsTakenAsItIs() {
        val rom = image()
        val m = PhRom.match(rom, mapOf(PhRom.sha1(image()) to "azee"))!!
        assertEquals("azee", m.code); assertFalse(m.cleared); assertArrayEquals(image(), rom)
    }

    @Test fun onlyTheUnusedAreaIsClearedToMatch() {
        val rom = image()
        val m = PhRom.match(rom, mapOf(PhRom.sha1(cleared()) to "azep"))!!
        assertEquals("azep", m.code); assertTrue(m.cleared); assertArrayEquals(cleared(), rom)
    }

    @Test fun anUnknownDumpIsLeftUntouched() {
        val rom = image()
        assertNull(PhRom.match(rom, emptyMap()))
        assertArrayEquals(image(), rom)
        assertNull(PhRom.match(ByteArray(16), emptyMap()))
    }

    @Test fun titles() {
        assertTrue(PhCore.isPhantomHourglassTitle("The Legend of Zelda - Phantom Hourglass"))
        assertFalse(PhCore.isPhantomHourglassTitle("The Legend of Zelda - Spirit Tracks"))
    }
}
