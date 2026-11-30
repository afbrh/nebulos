package com.noryan.nebulos.core.albw

import java.io.File
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Test

class AlbwRomTest {
    private fun image(product: String, magic: String = "NCSD"): File = File.createTempFile("albw", ".cci").apply {
        deleteOnExit()
        val b = ByteArray(0x4200)
        magic.toByteArray().copyInto(b, 0x100)
        b[0x120] = 0x20                       // the first partition starts at 0x20 * 0x200 = 0x4000
        "NCCH".toByteArray().copyInto(b, 0x4100)
        product.toByteArray().copyInto(b, 0x4150)
        writeBytes(b)
    }

    @Test fun readsTheProductCode() {
        assertEquals(AlbwRom.PRODUCT, AlbwRom.productCode(image("CTR-P-BZLE")))
        assertEquals("CTR-P-BZLP", AlbwRom.productCode(image("CTR-P-BZLP")))
    }

    @Test fun refusesOtherFiles() {
        assertNull(AlbwRom.productCode(image("CTR-P-BZLE", magic = "NOPE")))
        assertNull(AlbwRom.productCode(File.createTempFile("short", ".cci").apply { deleteOnExit() }))
    }
}
