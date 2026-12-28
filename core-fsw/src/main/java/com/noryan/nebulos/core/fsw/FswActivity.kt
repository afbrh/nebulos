package com.noryan.nebulos.core.fsw

import com.noryan.nebulos.recomp.GbaPortActivity

/** The Four Swords game screen (`:fsw` process): see [GbaPortActivity]. */
class FswActivity : GbaPortActivity() {
    override val coreId = "fsw"
    override val gameTitle = FswCore.GAME_TITLE
    override val romSha1 = "a272055abbbf6c26b0cd54c87395d01699589161"   // A Link to the Past & Four Swords (USA)
    override val engineId = "2"
    override val romPathExtra = FswCore.EXTRA_ROM_PATH
}
