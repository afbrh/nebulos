package com.noryan.nebulos.ui

import org.junit.Assert.assertEquals
import org.junit.Test

class FriendlyPathTest {
    @Test fun sdCard() = assertEquals("SD Card/_ROMS/_Nebulos", friendlyPath("/storage/6ADF-AE4E/_ROMS/_Nebulos"))
    @Test fun sdCardRoot() = assertEquals("SD Card", friendlyPath("/storage/6ADF-AE4E"))
    @Test fun internal() = assertEquals("Download/roms", friendlyPath("/storage/emulated/0/Download/roms"))
    @Test fun internalSdcardAlias() = assertEquals("roms", friendlyPath("/sdcard/roms"))
    @Test fun internalRoot() = assertEquals("Internal Storage", friendlyPath("/storage/emulated/0"))
    @Test fun saveFolderAtTheRoot() = assertEquals("_nebulos", friendlyPath("/storage/emulated/0/_nebulos"))
    @Test fun otherPathKeptWhole() = assertEquals("data/user/0", friendlyPath("/data/user/0"))
}
