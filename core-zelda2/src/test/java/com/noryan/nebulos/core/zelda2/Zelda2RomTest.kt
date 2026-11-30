package com.noryan.nebulos.core.zelda2

import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

class Zelda2RomTest {
    @Test fun onlyTheListedDump() {
        assertFalse(Zelda2Rom.isSupported(ByteArray(3)))
        val sized = ByteArray(Zelda2Rom.SIZE.toInt()).apply { this[0] = 'N'.code.toByte(); this[1] = 'E'.code.toByte(); this[2] = 'S'.code.toByte(); this[3] = 0x1a }
        assertFalse(Zelda2Rom.isSupported(sized))
    }

    @Test fun titles() {
        assertTrue(Zelda2Core.isZelda2Title("Zelda II - The Adventure of Link"))
        assertTrue(Zelda2Core.isZelda2Title("The Legend of Zelda II - The Adventure of Link (USA)"))
        assertTrue(Zelda2Core.isZelda2Title("Zelda 2"))
        assertFalse(Zelda2Core.isZelda2Title("The Legend of Zelda"))
        assertFalse(Zelda2Core.isZelda2Title("The Legend of Zelda - A Link to the Past"))
        assertFalse(Zelda2Core.isZelda2Title("The Legend of Zelda - Link's Awakening"))
    }
}
