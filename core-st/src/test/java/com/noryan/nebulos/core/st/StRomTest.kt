package com.noryan.nebulos.core.st

import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class StRomTest {
    private fun image() = ByteArray(0x5000) { (it % 251).toByte() }
    private fun cleared() = image().also { it.fill(0, 0x200, 0x4000) }

    @Test fun aKnownDumpIsTakenAsItIs() {
        val rom = image()
        val m = StRom.match(rom, mapOf(StRom.sha1(image()) to "bkie"))!!
        assertEquals("bkie", m.config); assertEquals("bkie", m.code); assertFalse(m.cleared); assertArrayEquals(image(), rom)
    }

    @Test fun onlyTheUnusedAreaIsClearedToMatch() {
        val rom = image()
        val m = StRom.match(rom, mapOf(StRom.sha1(cleared()) to "bkip1"))!!
        assertEquals("bkip1", m.config); assertEquals("bkip", m.code); assertTrue(m.cleared); assertArrayEquals(cleared(), rom)
    }

    @Test fun anUnknownDumpIsLeftUntouched() {
        val rom = image()
        assertNull(StRom.match(rom, emptyMap()))
        assertArrayEquals(image(), rom)
        assertNull(StRom.match(ByteArray(16), emptyMap()))
    }

    @Test fun theUsaSecondReleaseIsNamedInTheRefusal() {
        val rom = image()
        "BKIE".toByteArray().copyInto(rom, 0x0C)
        rom[0x1E] = 1
        assertTrue(StRom.refusal(rom).startsWith("This is the USA 1.1 release"))
        rom[0x1E] = 0
        assertTrue(StRom.refusal(rom).startsWith("This is not a supported dump"))
        assertTrue(StRom.refusal(ByteArray(4)).startsWith("This is not a supported dump"))
    }

    @Test fun titles() {
        assertTrue(StCore.isSpiritTracksTitle("The Legend of Zelda - Spirit Tracks"))
        assertFalse(StCore.isSpiritTracksTitle("The Legend of Zelda - Phantom Hourglass"))
    }
}
