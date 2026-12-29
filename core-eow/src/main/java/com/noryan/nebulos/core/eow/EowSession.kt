package com.noryan.nebulos.core.eow

import com.noryan.nebulos.api.CoreSession
import com.noryan.nebulos.api.ToggleOptionSupport
import com.noryan.nebulos.api.menu.StateSlotProvider
import com.noryan.nebulos.api.menu.StateSupport
import com.noryan.nebulos.recomp.RecompSession
import java.io.File

/**
 * The shared recomp session plus the "40 FPS" switch of Echoes of Wisdom. The switch is the file `fps40` in the game's data root: the runtime
 * looks at it once a second, so it acts while the game runs and stays for the next launch. Off: the game runs at 60.
 */
class EowSession(private val recomp: RecompSession, private val onTarget: (Int) -> Unit) :
    CoreSession by recomp, StateSlotProvider by recomp, StateSupport by recomp, ToggleOptionSupport {
    @Volatile private var flag: File? = null

    /** The data root is known once the game files are ready. */
    fun dataRoot(root: File) {
        flag = File(root, "fps40")
        onTarget(if (toggleValue()) 40 else 60)
    }

    override val toggleLabel = "40 FPS"
    override val toggleAvailable get() = flag != null
    override val toggleIsSwitch = true
    override fun toggleValue() = flag?.exists() == true
    override fun toggle(): Boolean {
        val f = flag ?: return false
        val ok = runCatching { if (f.exists()) f.delete() else f.createNewFile() }.getOrDefault(false)
        onTarget(if (f.exists()) 40 else 60)
        return ok
    }
}
