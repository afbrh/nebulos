package com.noryan.nebulos.core.mzm

import com.noryan.nebulos.recomp.GbaPortActivity

/** The Metroid: Zero Mission game screen (`:mzm` process): see [GbaPortActivity]. */
class MzmActivity : GbaPortActivity() {
    override val coreId = "mzm"
    override val gameTitle = MzmCore.GAME_TITLE
    override val romSha1 = "5de8536afe1f0078ee6fe1089f890e8c7aa0a6e8"   // US
    override val engineId = "1"
    override val romPathExtra = MzmCore.EXTRA_ROM_PATH
}
