package com.noryan.nebulos

import android.app.Application
import android.content.Context
import android.content.Intent
import android.net.Uri
import android.os.Environment
import android.os.storage.StorageManager
import android.widget.Toast
import androidx.lifecycle.AndroidViewModel
import androidx.lifecycle.viewModelScope
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System
import com.noryan.nebulos.api.crash.AutoRetry
import com.noryan.nebulos.api.crash.CrashText
import com.noryan.nebulos.api.crash.NebulosCrashGuard
import com.noryan.nebulos.api.crash.RunMarker
import com.noryan.nebulos.api.menu.ResumePoint
import com.noryan.nebulos.api.save.SaveMigration
import com.noryan.nebulos.api.save.SaveRoot
import kotlinx.coroutines.sync.Mutex
import kotlinx.coroutines.sync.withLock
import kotlinx.coroutines.withTimeoutOrNull
import com.noryan.nebulos.data.*
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import java.io.File
import kotlinx.coroutines.flow.*
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext

/** State of the collection editor: new (collectionId == null) or editing an existing one. */
data class CollectionEditor(val collectionId: Long?, val name: String, val selection: SelectionState, val error: String? = null)

/** First-run / re-pick flow. The screen shown is a pure function of this state plus the All files grant. */
sealed interface Setup {
    data class Searching(val kind: FolderSearch.Kind) : Setup
    data class Choose(val kind: FolderSearch.Kind, val candidates: List<FolderSearch.Candidate>, val cancellable: Boolean) : Setup
    /** Nothing found for [kind]: offer the folder picker (ROMs only; a missing BIOS folder is skipped silently). */
    data class NotFound(val kind: FolderSearch.Kind, val cancellable: Boolean) : Setup
    /** Several `_Nebulos` folders were found: pick one. [cancellable] = a folder is already in use (keep it). */
    data class ChooseSave(val candidates: List<SaveDiscovery.Candidate>, val cancellable: Boolean) : Setup
    data object Ready : Setup
}

data class LaunchProgress(val title: String, val fraction: Float, val message: String, val steps: List<String>)

class MainViewModel(app: Application) : AndroidViewModel(app) {
    private val ra = app as NebulosApp
    private val dao = ra.db.games()
    private val cdao = ra.db.collections()
    val prefs = ra.prefs

    val games: StateFlow<List<GameEntity>> = dao.observeAll().stateIn(viewModelScope, SharingStarted.Eagerly, emptyList())
    /** Collections in tab order; null until the first DB read (so a saved collection tab is not dropped too early). */
    val collections: StateFlow<List<CollectionEntity>?> =
        cdao.observeCollections().map<List<CollectionEntity>, List<CollectionEntity>?> { it }.stateIn(viewModelScope, SharingStarted.Eagerly, null)
    /** collection id -> ids of its games (membership rows are removed by the DB when a game or collection disappears). */
    val members: StateFlow<Map<Long, Set<Long>>> =
        cdao.observeMembers().map { rows -> rows.groupBy({ it.collectionId }, { it.gameId }).mapValues { it.value.toSet() } }
            .stateIn(viewModelScope, SharingStarted.Eagerly, emptyMap())
    /** Saved selected tab (0 = GAMES or a collection id); UI resolves it through [CollectionRules.resolveTab]. */
    val selectedTab = MutableStateFlow(prefs.selectedTab)
    /** "list" or "boxart" (Settings > VIEW). */
    /** Nebulos always opens in the Art view; List can be picked in Settings, for that visit only. */
    /** "art", "list" or "timeline" (Settings > VIEW); Nebulos always opens in Art. */
    // Two switches decide the view: TIMELINE VIEW on = the timeline (with names instead of covers when ART is off); off = the cover grid when ART is on, else the plain text list.
    val timelineView = MutableStateFlow(prefs.timelineView)
    val showArt = MutableStateFlow(prefs.showArt)
    private fun modeOf() = if (timelineView.value) "timeline" else if (showArt.value) "art" else "list"
    val viewMode = MutableStateFlow(modeOf())
    fun setTimelineView(on: Boolean) { timelineView.value = on; prefs.timelineView = on; viewMode.value = modeOf() }
    fun setShowArt(on: Boolean) { showArt.value = on; prefs.showArt = on; viewMode.value = modeOf() }
    /** The Art view's collection tabs (key to label), shown in the top HUD bar; [artSel] is the selected key. The game list publishes them and clears them when it leaves. */
    val artTabs = MutableStateFlow<List<Pair<String, String>>>(emptyList())
    val artSel = MutableStateFlow<String?>(null)
    /** Settings > DEPTH EFFECT: the covers (Art view and Timeline view) float their logo over the art as the device tilts. Remembered. */
    val depthMode = MutableStateFlow(prefs.depthMode)      // 0 off, 1 on, 2 only the games that are not selected
    fun setDepthMode(m: Int) { depthMode.value = m; prefs.depthMode = m }
    /** The Settings screen replaces the games area while true. */
    val settingsOpen = MutableStateFlow(false)
    /** Shoulder-button presses for the game list's category tabs: (direction -1/+1, press count). The count keeps repeated presses distinct. */
    val catStep = MutableStateFlow(0 to 0)
    fun stepCategory(dir: Int) { catStep.value = dir to catStep.value.second + 1 }
    /** The device's launcher apps list (X on the home screen). */
    /** The NEW COLLECTION / EDIT GAMES screen; null = closed. */
    val editor = MutableStateFlow<CollectionEditor?>(null)
    // A computer-prepared library (PreparedLibrary) reads no ROMs folder: it needs no All files access.
    val accessGranted = MutableStateFlow(Environment.isExternalStorageManager() || BuildConfig.COMPUTER_LIBRARY_ONLY)
    val romDir = MutableStateFlow(prefs.romDir)
    val biosDir = MutableStateFlow(prefs.biosDir)
    val setup = MutableStateFlow<Setup>(Setup.Ready)
    val scanning = MutableStateFlow(false)
    val scanProgress = MutableStateFlow(0)
    val status = MutableStateFlow("")
    val launching = MutableStateFlow(false)
    /** The pre-launch loading screen (heavy cores only): the game title, progress 0..1 and the steps so far; null when none is showing. */
    val launchProgress = MutableStateFlow<LaunchProgress?>(null)
    private var launchJob: Job? = null
    /** Set while Accreator is syncing this device (it keeps a small marker file fresh): game name, number, total. Null = no sync. */
    val syncInfo = MutableStateFlow<SyncInfo?>(null)
    data class SyncInfo(val game: String, val n: Int, val total: Int)
    private fun startSyncWatch() {
        viewModelScope.launch {
            var was = false
            while (true) {
                val info = withContext(Dispatchers.IO) {
                    runCatching {
                        val f = File(getApplication<Application>().getExternalFilesDir(null), "syncing.json")
                        if (!f.isFile || java.lang.System.currentTimeMillis() - f.lastModified() > 90_000) null
                        else org.json.JSONObject(f.readText()).let { SyncInfo(it.optString("game"), it.optInt("n"), it.optInt("total")) }
                    }.getOrNull()
                }
                if (info != syncInfo.value) syncInfo.value = info
                if (was && info == null) rescan()      // the sync is over: read the new game list
                was = info != null
                kotlinx.coroutines.delay(1500)
            }
        }
    }
    /** Back/B on the loading screen: stop preparing and do not start the game. */
    fun cancelLaunch() { launchJob?.cancel() }
    /** Quiet inline BIOS import results ("SWITCH KEYS: IMPORTED ...") and a one-line note for the BIOS search. */
    val biosLines = MutableStateFlow<List<String>>(emptyList())
    val biosNote = MutableStateFlow("")
    /** Inline "GAME CLOSED UNEXPECTEDLY" notice on the list (title line, hint line); null = none. Dismissed with A. */
    val crashNotice = MutableStateFlow<Pair<String, String>?>(null)
    /** Bumped when per-system overrides change so the UI re-reads prefs. */
    val prefsTick = MutableStateFlow(0)

    /** Debug builds only: search these roots instead of the mounted volumes (adb: --es nebulos.debug.roots /a:/b). */
    @Volatile var debugRoots: List<File>? = null
    private var searchJob: Job? = null

    // ---- portable save-data folder (see nebulos-api/SAVEDATA.md) ----
    /** The folder in use: path + size/count (null until resolved). */
    val saveInfo = MutableStateFlow<SaveDiscovery.Candidate?>(null)
    /** One-line status for Settings ("READY", "SEARCHING", "MIGRATED 12 FILES"...). */
    val saveStatus = MutableStateFlow("")
    /** Non-null: the portable folder could not be created/used, app storage is used instead. */
    val saveWarning = MutableStateFlow<String?>(null)
    /** Other copies of the folder found while one is in use: offered in Settings, never forced. */
    val saveOthers = MutableStateFlow<List<SaveDiscovery.Candidate>>(emptyList())
    private var saveJob: Job? = null
    private var saveResolved = false
    private val migrateMutex = Mutex()

    val cores: List<CoreDescriptor> get() = CoreRegistry.all()

    init { if (accessGranted.value) begin(); startSyncWatch() }

    /** Called on every resume: the All files switch is flipped in a system screen outside the app. */
    /** Called on every resume / new intent: report core processes that died without a clean Close Game. */
    fun checkCrashes() {
        val ctx: Context = getApplication()
        // The save folder vanished (SD card pulled, folder deleted/moved): search again.
        if (saveResolved && saveJob?.isActive != true) viewModelScope.launch {
            val gone = withContext(Dispatchers.IO) { SaveRoot.persisted(ctx)?.let { !File(it).isDirectory } ?: !SaveRoot.isFallback(ctx) }
            if (gone) { saveStatus.value = "FOLDER MISSING - SEARCHING"; resolveSaveRoot() }
        }
        viewModelScope.launch {
            val reports = withContext(Dispatchers.IO) { runCatching { NebulosCrashGuard.scan(ctx) }.getOrDefault(emptyList()) }
            val r = reports.firstOrNull() ?: return@launch
            val retryPrefs = ctx.getSharedPreferences("nebulos_auto_retry", Context.MODE_PRIVATE)
            val now = java.lang.System.currentTimeMillis()
            val retry = AutoRetry.shouldRetry(r.reason, r.marker.startedAt, r.diedAt, r.marker.title,
                retryPrefs.getString("title", null), retryPrefs.getLong("at", 0), now)
            val game = if (retry) withContext(Dispatchers.IO) { dao.all().firstOrNull { it.title == r.marker.title } } else null
            if (game != null) {
                // Killed for low memory right after starting: try the same game once more, automatically.
                retryPrefs.edit().putString("title", r.marker.title).putLong("at", now).apply()
                crashNotice.value = CrashText.title(r.marker) to "Out of memory. Starting it again automatically..."
                launch(ctx, game)
            } else {
                // The system took a backgrounded game away: put it back at the resume point written when it left the screen.
                val lost = r.reason?.startsWith("Out of memory") == true || r.reason?.startsWith("Killed") == true
                val back = if (lost) withContext(Dispatchers.IO) { resumableGame(ctx, r.marker) } else null
                if (back != null) {
                    ResumePoint.clear(ctx, r.marker.core, back.second)
                    crashNotice.value = CrashText.title(r.marker) to "The system closed it in the background. Restoring where you left off..."
                    launch(ctx, back.first, resume = true)
                } else crashNotice.value = CrashText.title(r.marker) to CrashText.hint(r.reason)
            }
        }
    }

    /** The library entry and ROM path of a dead game that left a resume point, or null. */
    private suspend fun resumableGame(ctx: Context, m: RunMarker): Pair<GameEntity, String>? {
        val g = dao.all().firstOrNull { it.title == m.title } ?: return null
        val path = (PreparedLibrary.preparedPath(ctx, g)?.path ?: RomResolver.resolve(ctx, g)?.path) ?: return null
        return if (ResumePoint.exists(ctx, m.core, path)) g to path else null
    }

    fun dismissCrashNotice() { crashNotice.value = null }

    fun refreshAccess() {
        val g = Environment.isExternalStorageManager() || BuildConfig.COMPUTER_LIBRARY_ONLY
        if (g == accessGranted.value) return
        accessGranted.value = g
        if (g) begin()
    }

    private fun begin() {
        if (PreparedLibrary.active(getApplication())) {
            setup.value = Setup.Ready
            rescan()
            resolveSaveRoot()
            return
        }
        val rd = prefs.romDir
        if (rd != null && File(rd).isDirectory) {
            setup.value = Setup.Ready
            rescan()
            resolveSaveRoot()
            if (!prefs.biosSearched) searchBios(first = true) else runBiosImport()
        } else startRomSearch(cancellable = false)
    }

    private fun roots(): List<File> {
        debugRoots?.let { return it }
        val ctx: Context = getApplication()
        val sm = ctx.getSystemService(Context.STORAGE_SERVICE) as StorageManager
        val vols = sm.storageVolumes.filter { it.state == Environment.MEDIA_MOUNTED || it.state == Environment.MEDIA_MOUNTED_READ_ONLY }
            .mapNotNull { it.directory }
        return (vols + Environment.getExternalStorageDirectory()).distinctBy { it.path }
    }

    fun startRomSearch(cancellable: Boolean = true) {
        searchJob?.cancel()
        setup.value = Setup.Searching(FolderSearch.Kind.ROMS)
        searchJob = viewModelScope.launch {
            val dec = withContext(Dispatchers.IO) { FolderSearch.decide(FolderSearch.search(roots(), FolderSearch.Kind.ROMS, SystemDetector.scanExtensions())) }
            when (dec) {
                is FolderSearch.Decision.Single -> chooseRom(dec.candidate.path)
                is FolderSearch.Decision.Multiple -> setup.value = Setup.Choose(FolderSearch.Kind.ROMS, dec.candidates, cancellable && prefs.romDir != null)
                FolderSearch.Decision.None -> setup.value = Setup.NotFound(FolderSearch.Kind.ROMS, cancellable && prefs.romDir != null)
            }
        }
    }

    fun searchBios(first: Boolean) {
        searchJob?.cancel()
        biosNote.value = ""
        setup.value = Setup.Searching(FolderSearch.Kind.BIOS)
        searchJob = viewModelScope.launch {
            val dec = withContext(Dispatchers.IO) { FolderSearch.decide(FolderSearch.search(roots(), FolderSearch.Kind.BIOS, emptySet())) }
            when (dec) {
                is FolderSearch.Decision.Single -> chooseBios(dec.candidate.path)
                is FolderSearch.Decision.Multiple -> setup.value = Setup.Choose(FolderSearch.Kind.BIOS, dec.candidates, cancellable = !first)
                FolderSearch.Decision.None -> {
                    // BIOS is optional until a game needs it: no prompt, no screen.
                    prefs.biosSearched = true
                    if (!first) biosNote.value = "NO BIOS FOLDER FOUND"
                    setup.value = Setup.Ready
                }
            }
        }
    }

    fun chooseRom(path: String) {
        searchJob?.cancel()
        val f = File(path)
        if (!f.isDirectory || f.listFiles() == null) { status.value = "CAN'T READ THAT FOLDER"; setup.value = Setup.NotFound(FolderSearch.Kind.ROMS, prefs.romDir != null); return }
        prefs.romDir = path; romDir.value = path
        rescan()
        resolveSaveRoot()
        if (!prefs.biosSearched) searchBios(first = true) else setup.value = Setup.Ready
    }

    /** From the SAF picker: a tree uri is only used to learn its real path. */
    fun pickRom(uri: Uri) {
        val p = SafPathUtils.realPathFromDocumentUri(uri)
        if (p == null) { status.value = "CAN'T READ THAT FOLDER"; return }
        chooseRom(p)
    }

    fun chooseBios(path: String) {
        searchJob?.cancel()
        prefs.biosDir = path; biosDir.value = path; prefs.biosSearched = true
        setup.value = Setup.Ready
        runBiosImport()
    }

    fun pickBios(uri: Uri) {
        val p = SafPathUtils.realPathFromDocumentUri(uri)
        if (p == null || !File(p).isDirectory) { biosNote.value = "CAN'T READ THAT FOLDER"; return }
        chooseBios(p)
    }

    fun skipBios() { searchJob?.cancel(); prefs.biosSearched = true; setup.value = Setup.Ready }

    // ---- save-data folder: discovery, selection, migration ----

    /** Automatic: runs on every start once the ROM folder is known (and when the folder vanished). */
    fun resolveSaveRoot() {
        saveJob?.cancel()
        val ctx: Context = getApplication()
        saveJob = viewModelScope.launch {
            saveStatus.value = "SEARCHING"
            // a computer-prepared library says where its saves go; nothing else is searched for
            if (PreparedLibrary.active(ctx)) {
                val listed = withContext(Dispatchers.IO) {
                    PreparedLibrary.load(ctx)?.saves?.let(::File)?.also(::moveOldSavesTo)?.takeIf { SaveRoot.ensureLayout(it) }
                }
                saveOthers.value = emptyList()
                if (listed != null) useSaveRoot(listed.path) else saveStatus.value = "WAITING FOR THE COMPUTER"
                return@launch
            }
            val persisted = withContext(Dispatchers.IO) { SaveRoot.persisted(ctx)?.let(::File)?.takeIf { it.isDirectory }?.let(SaveDiscovery::describe) }
            val dec = withContext(Dispatchers.IO) { SaveDiscovery.decide(persisted, SaveDiscovery.search(roots())) }
            when (dec) {
                is SaveDiscovery.Decision.Keep -> { saveOthers.value = dec.others; useSaveRoot(persisted!!.path, autoMove = true) }
                is SaveDiscovery.Decision.Use -> { saveOthers.value = dec.others; useSaveRoot(dec.candidate.path, autoMove = true) }
                is SaveDiscovery.Decision.Choose -> {
                    saveOthers.value = emptyList()
                    if (persisted != null) useSaveRoot(persisted.path) // keep working while the user decides
                    setup.first { it is Setup.Ready }
                    setup.value = Setup.ChooseSave(dec.candidates, cancellable = persisted != null)
                }
                SaveDiscovery.Decision.Create -> createSaveRoot()
            }
        }
    }

    private suspend fun createSaveRoot() {
        val ctx: Context = getApplication()
        // the save folder sits at the top of the internal storage: /storage/emulated/0/_nebulos
        val target = File(android.os.Environment.getExternalStorageDirectory(), SaveRoot.FOLDER_NAME)
        if (withContext(Dispatchers.IO) { SaveRoot.ensureLayout(target) }) useSaveRoot(target.path)
        else useFallbackRoot("Could not create $target - using app storage until it can be created")
    }

    private suspend fun useFallbackRoot(why: String) {
        val ctx: Context = getApplication()
        withContext(Dispatchers.IO) { SaveRoot.clear(ctx); SaveRoot.ensureLayout(SaveRoot.fallbackRoot(ctx)) }
        saveWarning.value = why.uppercase()
        saveResolved = true
        refreshSaveInfo()
        migrateSaves()
    }

    /**
     * The save folder an older build put inside the ROM folder (`/storage/emulated/0/_ROMS/_Nebulos`) moves to the top of the internal storage
     * (`/storage/emulated/0/_nebulos`): one rename on the same volume, so it is instant. Only done automatically for the folder in use, never
     * over an existing `_nebulos`, and never for a folder on an SD card or one the user picked by hand elsewhere (see [chooseSave]).
     */
    private fun moveToTop(dir: File): File {
        val top = android.os.Environment.getExternalStorageDirectory()
        if (!SaveDiscovery.isSaveFolderName(dir.name) || dir.parentFile == null || dir.parentFile == top) return dir
        if (!dir.path.startsWith(top.path + "/") || !dir.isDirectory) return dir
        val target = File(top, SaveRoot.FOLDER_NAME)
        if (target.exists()) return dir
        return runCatching { java.nio.file.Files.move(dir.toPath(), target.toPath()); target }
            .onFailure { android.util.Log.w("Nebulos", "could not move ${dir.path} to ${target.path}", it) }.getOrDefault(dir)
    }

    /**
     * The computer's game list now names a new place for the save folder, and nothing is there yet: the folder in use so far (same name, an older
     * place such as `_ROMS/_Nebulos`) is renamed into it, so the saves come along. Same volume only (a rename); an existing target is never touched.
     */
    private fun moveOldSavesTo(target: File) {
        val old = SaveRoot.persisted(getApplication())?.let(::File) ?: return
        if (target.exists() || old.path == target.path || !old.isDirectory || !SaveDiscovery.isSaveFolderName(old.name)) return
        runCatching { java.nio.file.Files.move(old.toPath(), target.toPath()) }
            .onFailure { android.util.Log.w("Nebulos", "could not move ${old.path} to ${target.path}", it) }
    }

    private suspend fun useSaveRoot(path: String, autoMove: Boolean = false) {
        val ctx: Context = getApplication()
        val dir = withContext(Dispatchers.IO) { SaveDiscovery.upgradeLegacyName(File(path)).let { if (autoMove) moveToTop(it) else it } }   // `_nebulos-save-data` -> `_Nebulos`
        val ok = withContext(Dispatchers.IO) { SaveRoot.set(ctx, dir) }
        if (!ok) { useFallbackRoot("Could not use ${dir.path} - using app storage"); return }
        saveWarning.value = null
        saveResolved = true
        refreshSaveInfo()
        migrateSaves()
    }

    private suspend fun refreshSaveInfo() {
        val ctx: Context = getApplication()
        val i = withContext(Dispatchers.IO) { SaveDiscovery.describe(SaveRoot.current(ctx)) }
        saveInfo.value = i
        saveStatus.value = if (saveWarning.value != null) "USING APP STORAGE" else "READY"
    }

    /** Manual SEARCH AGAIN from Settings: always lets the user choose when more than one folder exists. */
    fun searchSaveAgain() {
        saveJob?.cancel()
        val ctx: Context = getApplication()
        saveJob = viewModelScope.launch {
            saveStatus.value = "SEARCHING"
            val (cands, cur) = withContext(Dispatchers.IO) {
                val cur = SaveRoot.persisted(ctx)?.let(::File)?.takeIf { it.isDirectory }?.let(SaveDiscovery::describe)
                (SaveDiscovery.search(roots()) + listOfNotNull(cur)).distinctBy { it.path } to cur
            }
            when {
                cands.isEmpty() -> createSaveRoot()
                cands.size == 1 -> { useSaveRoot(cands[0].path); saveStatus.value = if (cur?.path == cands[0].path) "NO OTHER FOLDER FOUND" else "READY" }
                else -> { setup.first { it is Setup.Ready }; setup.value = Setup.ChooseSave(SaveDiscovery.order(cands), cancellable = cur != null) ; saveStatus.value = "READY" }
            }
        }
    }

    fun chooseSave(path: String) {
        saveJob?.cancel()
        setup.value = Setup.Ready
        saveJob = viewModelScope.launch { useSaveRoot(path) }
    }

    fun pickSave(uri: Uri) {
        val p = SafPathUtils.realPathFromDocumentUri(uri)
        if (p == null || !File(p).isDirectory) { saveStatus.value = "CAN'T READ THAT FOLDER"; return }
        chooseSave(SaveDiscovery.resolvePicked(File(p)).path)
    }

    /** Move older app-private save data into the root (idempotent; also refreshes the game-key table the cores read). */
    private fun migrateSaves() {
        val ctx: Context = getApplication()
        viewModelScope.launch(Dispatchers.IO) {
            migrateMutex.withLock {
                runCatching {
                    val keys = SaveRoot.refreshGameKeys(ctx, dao.all().map { g ->
                        val p = g.realPath ?: g.uri
                        SaveRoot.KeyInput(p, g.isDir, g.sizeBytes) { SaveRoot.quickHash(File(p)) }
                    })
                    val rep = SaveMigration.run(ctx, SaveRoot.current(ctx), keys.entries.associate { SaveRoot.legacyHash(it.key) to it.value })
                    refreshSaveInfo()
                    if (rep.changed || rep.failed > 0) saveStatus.value = (if (rep.failed > 0) "MIGRATION: ${rep.failed} FAILED, " else "MIGRATED ") +
                        "${rep.moved + rep.conflicts} FILES" + if (rep.conflicts > 0) " (${rep.conflicts} CONFLICTS KEPT)" else ""
                }
            }
        }
    }

    fun cancelSetup() { searchJob?.cancel(); setup.value = Setup.Ready }

    fun runBiosImport() {
        val dir = prefs.biosDir ?: return
        viewModelScope.launch {
            val r = withContext(Dispatchers.IO) { BiosImporter.import(getApplication(), File(dir)) }
            biosLines.value = r.lines
            prefsTick.value++
        }
    }

    fun rescan() {
        val computerPrepared = PreparedLibrary.active(getApplication())
        val root = romDir.value?.let(::File)
        if (root == null && !computerPrepared) return
        if (scanning.value) return
        viewModelScope.launch {
            scanning.value = true; scanProgress.value = 0; status.value = "SCANNING"
            try {
                val prev = withContext(Dispatchers.IO) { dao.all() }
                val prevMap = HashMap<String, GameEntity>().also { m -> prev.forEach { m[it.realPath ?: it.uri] = it } }
                val res = if (computerPrepared) {
                    // A list that parsed is the truth even when it holds no games (the computer removed them all); only an unreadable one is not trusted.
                    val lib = withContext(Dispatchers.IO) { PreparedLibrary.load(getApplication()) }
                    ScanResult(lib?.entities(prevMap).orEmpty(), trustworthy = lib != null)
                } else RomScanner.scan(root!!, prevMap, prefs.detectVersion == SystemDetector.VERSION) { scanProgress.value = it }
                withContext(Dispatchers.IO) {
                    val (existing, fresh) = res.games.partition { it.id != 0L }
                    dao.updateAll(existing); dao.insertAll(fresh)
                    if (res.trustworthy) {
                        val keep = res.games.filter { it.id != 0L }.map { it.id }.toSet()
                        dao.deleteIds(prev.filter { it.id !in keep }.map { it.id })
                    }
                }
                if (res.trustworthy && computerPrepared && res.games.all { it.coreOverride != null }) withContext(Dispatchers.IO) {
                    runCatching { LibraryCleanup.run(getApplication(), res.games.mapNotNull { it.coreOverride }.toSet()) }
                }
                if (res.trustworthy) prefs.detectVersion = SystemDetector.VERSION
                if (saveResolved) migrateSaves()
                status.value = if (res.trustworthy) "${res.games.size} GAMES" else "FOLDER EMPTY OR UNREADABLE"
            } catch (t: Throwable) {
                status.value = "SCAN FAILED"
            } finally { scanning.value = false }
        }
    }

    // ---- collections ----
    fun selectTab(id: Long) { selectedTab.value = id; prefs.selectedTab = id; settingsOpen.value = false }
    fun toggleSettings() { settingsOpen.value = !settingsOpen.value }
    /** The Home button while Nebulos is the home app: back to the games list. */
    fun showHome() { settingsOpen.value = false; editor.value = null }

    private fun names(except: Long? = null) = collections.value.orEmpty().filter { it.id != except }.map { it.name }

    fun newCollection() {
        editor.value = CollectionEditor(null, CollectionRules.defaultName(names()), SelectionState())
        settingsOpen.value = false
    }

    fun editCollection(id: Long) {
        val c = collections.value.orEmpty().firstOrNull { it.id == id } ?: return
        val live = games.value.map { it.id }.toSet()
        editor.value = CollectionEditor(id, c.name, SelectionState(CollectionRules.prune(members.value[id].orEmpty(), live)))
        settingsOpen.value = false
    }

    fun updateEditor(f: (CollectionEditor) -> CollectionEditor) { editor.value = editor.value?.let(f)?.let { it.copy(error = null) } }
    fun cancelEditor() { editor.value = null }

    /** Validates and stores the editor; on a problem the editor stays open with [CollectionEditor.error] set. */
    fun saveEditor() {
        val e = editor.value ?: return
        val cols = collections.value.orEmpty()
        val err = CollectionRules.validateName(e.name, cols.map { it.id to it.name }, e.collectionId)?.text
            ?: if (!e.selection.canSave()) "PICK AT LEAST 1 GAME" else null
        if (err != null) { editor.value = e.copy(error = err); return }
        val name = CollectionRules.clean(e.name)
        val ids = CollectionRules.prune(e.selection.selected, games.value.map { it.id }.toSet())
        if (ids.isEmpty()) { editor.value = e.copy(error = "PICK AT LEAST 1 GAME"); return }
        editor.value = null
        viewModelScope.launch {
            if (e.collectionId == null) {
                val id = withContext(Dispatchers.IO) { cdao.create(name, ids) }
                selectTab(id)
            } else withContext(Dispatchers.IO) { cdao.update(e.collectionId, name, ids) }
        }
    }

    /** Rename only. Returns an error text or null. */
    fun renameCollection(id: Long, raw: String): String? {
        CollectionRules.validateName(raw, collections.value.orEmpty().map { it.id to it.name }, id)?.let { return it.text }
        val name = CollectionRules.clean(raw)
        viewModelScope.launch(Dispatchers.IO) { cdao.rename(id, name) }
        return null
    }

    fun deleteCollection(id: Long) {
        if (selectedTab.value == id) selectTab(CollectionRules.GAMES_TAB)
        viewModelScope.launch(Dispatchers.IO) { cdao.delete(id) }
    }

    fun setMember(cid: Long, gid: Long, on: Boolean) {
        viewModelScope.launch(Dispatchers.IO) { if (on) cdao.addMember(cid, gid) else cdao.removeMember(cid, gid) }
    }

    fun setGameCore(g: GameEntity, id: String?) { viewModelScope.launch(Dispatchers.IO) { dao.setCore(g.id, id) } }
    fun toggleFavorite(g: GameEntity) { viewModelScope.launch(Dispatchers.IO) { dao.setFavorite(g.id, !g.favorite) } }

    fun coreFor(g: GameEntity): CoreChoice? = CoreRouter.choose(g, prefs)

    /** True when [g] has a Save State to resume with the core it would launch on (checked just before the launch panel opens). */
    fun hasSaveState(ctx: Context, g: GameEntity): Boolean {
        val core = coreFor(g)?.core ?: return false
        return runCatching {
            com.noryan.nebulos.api.save.QuickState.exists(SaveRoot.current(ctx), core.id, SaveRoot.gameKey(ctx, g.realPath ?: g.uri))
        }.getOrDefault(false)
    }

    fun launch(ctx: Context, g: GameEntity, resume: Boolean = false, fresh: Boolean = false) {
        if (launching.value) return
        val choice = coreFor(g)
        val core = choice?.core
        val sys = runCatching { System.valueOf(g.system) }.getOrNull()
        if (core == null || sys == null) { toast(ctx, "No core installed for ${g.system}"); return }
        launchJob = viewModelScope.launch {
            launching.value = true
            var started = false
            try {
                // Idempotent copy of the user's BIOS / keys / firmware into the cores before they start.
                if (prefs.biosDir != null && !PreparedLibrary.active(ctx)) withContext(Dispatchers.IO) { runCatching { BiosImporter.import(ctx, File(prefs.biosDir!!)) } }
                if (core.id in LaunchMemory.HEAVY_CORES) {
                    val steps = ArrayList<String>()
                    var last = ""
                    LaunchMemory.prepare(ctx) { fraction, message, step ->
                        // A new step adds a line to the log; more messages of the same step rewrite its line.
                        if (step != last) { last = step; steps.add(message) } else if (steps.isNotEmpty()) steps[steps.lastIndex] = message
                        launchProgress.value = LaunchProgress(g.title, fraction, message, steps.takeLast(6).toList())
                    }
                }
                // A game prepared on a computer has no ROM on the device: its core takes the listed path as a name.
                val listed = withContext(Dispatchers.IO) { PreparedLibrary.load(ctx)?.entry(g.realPath) }
                val r = if (listed?.prepared == true) RomResolver.Resolved(listed.path, "real") else RomResolver.resolve(ctx, g)
                if (r == null) { toast(ctx, "Can't open ROM file"); return@launch }
                if (r.kind == "fd") { toast(ctx, "Turn on ALL FILES ACCESS in SETTINGS so this core can open the ROM"); return@launch }
                // Real path: cores get the path alone (a null uri makes them use it). Only a cache copy keeps a uri fallback.
                val req = LaunchRequest(romPath = r.path, romUri = if (r.kind == "real") null else g.uri, system = sys,
                    resumeState = resume, subCoreId = choice.sub?.id, gameId = g.gameId)
                // The save folder must be decided before the core starts (a first-ever launch can race the discovery).
                withTimeoutOrNull(8000) { saveJob?.join() }
                val gameKey = withContext(Dispatchers.IO) { SaveRoot.gameKey(ctx, g.realPath ?: g.uri) }
                val intent = SaveRoot.stamp(ctx, NebulosCrashGuard.stamp(core.launchIntent(ctx, req), core.id, g.title), gameKey)
                if (fresh) intent.putExtra(com.noryan.nebulos.api.EXTRA_FRESH_START, true)
                listed?.dataDir?.let { intent.putExtra(com.noryan.nebulos.api.EXTRA_DATA_DIR, it) }
                crashNotice.value = null
                withContext(Dispatchers.IO) { dao.markPlayed(g.id, java.lang.System.currentTimeMillis()) }
                if (ctx !is android.app.Activity) intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
                // Restoring a game whose process died: its old task (a dead record of the same singleTask activity) would swallow this
                // launch and re-create the dead one, which the crash guard refuses. Clear it so the restore starts fresh.
                if (resume) intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK or Intent.FLAG_ACTIVITY_CLEAR_TASK)
                ctx.startActivity(intent)
                started = true
            } catch (e: kotlinx.coroutines.CancellationException) {
                throw e
            } catch (t: Throwable) {
                toast(ctx, "Launch failed: ${t.message ?: t.javaClass.simpleName}")
            } finally {
                // Keep the loading screen up a moment after the game's window is requested, so the list does not flash back first.
                val p = launchProgress.value
                if (p != null && started) {
                    launchProgress.value = p.copy(fraction = 1f, message = "Starting ${p.title}...")
                    kotlinx.coroutines.delay(1200)
                }
                launchProgress.value = null
                launching.value = false
            }
        }
    }

    private fun toast(ctx: Context, m: String) = Toast.makeText(ctx, m, Toast.LENGTH_LONG).show()
}
