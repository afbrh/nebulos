package com.noryan.nebulos.core.mfusion

import com.noryan.nebulos.recomp.GbaPortActivity

/** The Metroid Fusion game screen (`:mfusion` process): see [GbaPortActivity]. */
class MFusionActivity : GbaPortActivity() {
    override val coreId = "mfusion"
    override val gameTitle = MFusionCore.GAME_TITLE
    override val romSha1 = "ca33f4348c2c05dd330d37b97e2c5a69531dfe87"   // US
    override val engineId = "1"
    override val romPathExtra = MFusionCore.EXTRA_ROM_PATH
}
