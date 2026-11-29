package com.noryan.nebulos.recomp

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.File

class SwitchXciDumpTest {
    @Test fun readsTitleAndContentTypeFromHactoolLines() {
        val i = SwitchXciDump.parseNcaInfo(File("a.nca"), listOf("Title ID:                           0100f2c0115b6000", "Content Type:                       Program"))
        assertTrue(i.titleId.equals("0100F2C0115B6000", ignoreCase = true))
        assertEquals("Program", i.contentType)
        assertEquals("", SwitchXciDump.parseNcaInfo(File("b.nca"), emptyList()).contentType)
    }

    @Test fun readsTheDisplayVersionFromControlData() {
        val nacp = ByteArray(0x4000)
        "1.4.3".toByteArray().copyInto(nacp, 0x3060)
        assertEquals("1.4.3", SwitchXciDump.nacpDisplayVersion(nacp))
        assertNull(SwitchXciDump.nacpDisplayVersion(ByteArray(0x4000)))
        assertNull(SwitchXciDump.nacpDisplayVersion(ByteArray(16)))
    }

    @Test fun ordersVersionsByNumber() {
        assertEquals("1.10.0", listOf("1.0.0", "1.10.0", "1.9.0").maxWithOrNull(SwitchXciDump::compareVersions))
        assertEquals(0, SwitchXciDump.compareVersions("1.6", "1.6.0"))
    }
}
