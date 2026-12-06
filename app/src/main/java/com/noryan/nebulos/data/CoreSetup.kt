package com.noryan.nebulos.data

import android.content.Context

/**
 * Helpers that individual cores expose, reached by reflection so :app still builds with a subset of cores
 * (-Pnebulos.cores=...).
 */
object CoreSetup {
    private fun obj(cls: String): Any? = runCatching { Class.forName(cls).getField("INSTANCE").get(null) }.getOrNull()

    private fun call(o: Any?, name: String, vararg a: Any?): Any? {
        if (o == null) return null
        val m = o.javaClass.methods.firstOrNull { it.name == name && it.parameterCount == a.size } ?: return null
        return runCatching { m.invoke(o, *a) }.getOrNull()
    }

    /** Wii U unpacked-title-folder test (code + content + meta); falls back to the same rule if :core-cemu is absent. */
    fun isWiiUTitleFolder(childNames: Collection<String>): Boolean {
        val r = call(obj("com.noryan.nebulos.core.cemu.CemuCore"), "isTitleFolder", childNames) as? Boolean
        if (r != null) return r
        return false
    }

    fun cemuPresent() = obj("com.noryan.nebulos.core.cemu.CemuCore") != null

    /** PrimeHack's own title rule (covers "Metroid - Prime Trilogy", "Metroid Prime 2", ...). */
    fun isPrimeTitle(title: String): Boolean =
        (call(obj("com.noryan.nebulos.core.primehack.PrimeHackCore"), "isPrimeTitle", title) as? Boolean)
            ?: Regex("metroid\\s*[-:._ ]*\\s*prime|prime\\s*(2|3)\\b|prime trilogy", RegexOption.IGNORE_CASE).containsMatchIn(title)
}

/**
 * One-game cores: Dark Cloud is recognised by its disc ID, Wind Waker HD by its title (a Wii U `.wua` has no
 * cheap disc ID). Each core's own descriptor decides (reflective, optional modules); the plain rules below are the fallback.
 */
object GameSpecificCores {
    private val TP_GC_IDS = setOf("GZ2E01", "GZ2P01", "GZ2J01")
    private val MM_TITLE = Regex("majora", RegexOption.IGNORE_CASE)
    private val OOT_TITLE = Regex("ocarina\\s*of\\s*time", RegexOption.IGNORE_CASE)
    private val WWHD_TITLE = Regex("wind\\s*waker", RegexOption.IGNORE_CASE)   // only reached for Wii U games (candidates are per system), where it is always the HD version

    /** Cores that can only run particular discs, id -> predicate on the 6-char disc game ID (null = unknown ID). */
    private val JAK_SERIALS = setOf("SCUS-97124", "SCES-50361", "SCPS-15021", "SCPS-56003", "SCUS-97265", "SCES-51608", "SCPS-15057",
        "SCKA-20010", "SCUS-97330", "SCUS-97516", "SCKA-20040", "SCES-52460")
    private val matchers: Map<String, (String?) -> Boolean> = mapOf("smg2" to ::isSuperMarioGalaxy2, "dusklight" to ::isTwilightPrincess, "jak" to ::isJakAndDaxter, "sotc" to ::isShadowOfTheColossus, "gow" to ::isGodOfWar, "darkcloud" to ::isDarkCloud, "darkchronicle" to ::isDarkChronicle, "sly" to ::isSly, "melee" to ::isMelee, "ico" to ::isIco, "galaxy" to ::isSuperMarioGalaxy, "sunshine" to ::isSuperMarioSunshine, "echoes" to ::isMetroidPrime2Echoes, "corruption" to ::isMetroidPrime3, "nsmbw" to ::isNsmbw, "rac2" to ::isRac2)

    /** Cores that can only run particular games recognised by name, id -> predicate on the game's title. */
    private val titleMatchers: Map<String, (String?) -> Boolean> = mapOf("tphd" to ::isTwilightPrincessHd, "longshot" to ::isOcarinaSwitch2, "wwhd" to ::isWindWakerHd, "shipwright" to ::isOcarinaOfTime, "twoship" to ::isMajorasMask, "botw" to ::isBotw, "totk" to ::isTotk, "smo" to ::isSmo, "dread" to ::isMetroidDread, "mp4" to ::isMetroidPrime4, "sm3dw" to ::isSuperMario3dWorld, "las" to ::isLinksAwakening, "sshd" to ::isSkywardSwordHd, "wonder" to ::isSuperMarioWonder, "eow" to ::isEchoesOfWisdom, "sm64" to ::isSuperMario64, "zelda3" to ::isLinkToThePast, "supermetroid" to ::isSuperMetroid, "smw" to ::isSuperMarioWorld, "zelda1" to ::isOriginalZelda, "metroid1" to ::isOriginalMetroid, "smb1" to ::isOriginalMarioBros, "albw" to ::isLinkBetweenWorlds, "msr" to ::isSamusReturns, "mzm" to ::isZeroMission, "mfusion" to ::isMetroidFusion, "nsmbu" to ::isNsmbuDeluxe, "otherm" to ::isMetroidOtherM, "ph" to ::isPhantomHourglass, "st" to ::isSpiritTracks, "oracles" to ::isOracleGame, "tmc" to ::isMinishCap, "emerald" to ::isPokemonEmerald, "swsh" to ::isPokemonShield, "ruby" to ::isPokemonRuby, "firered" to ::isPokemonFireRed, "gb" to ::isGbRecompGame, "ssb" to ::isSmash64, "smb3" to ::isMarioBros3, "zelda2" to ::isZelda2, "mpr" to ::isPrimeRemastered)

    fun isTwilightPrincess(gameId: String?): Boolean {
        if (gameId == null) return false
        val r = runCatching {
            Class.forName("com.noryan.nebulos.core.dusklight.DusklightCore").let { c ->
                c.getMethod("isTwilightPrincessGameId", String::class.java).invoke(c.getField("INSTANCE").get(null), gameId) as? Boolean
            }
        }.getOrNull()
        return r ?: (gameId in TP_GC_IDS)
    }

    /** Jak and Daxter trilogy PS2 discs (OpenGOAL core), recognised by the serial the scanner reads from SYSTEM.CNF. */
    fun isJakAndDaxter(serial: String?): Boolean {
        if (serial == null) return false
        val r = runCatching {
            Class.forName("com.noryan.nebulos.core.jak.JakCore").let { c ->
                c.getMethod("isJakSerial", String::class.java).invoke(c.getField("INSTANCE").get(null), serial) as? Boolean
            }
        }.getOrNull()
        return r ?: (serial in JAK_SERIALS)
    }

    /** Shadow of the Colossus, USA PS2 disc (Celosia core), recognised by the serial the scanner reads from SYSTEM.CNF. */
    fun isShadowOfTheColossus(serial: String?): Boolean {
        if (serial == null) return false
        val r = runCatching {
            Class.forName("com.noryan.nebulos.core.sotc.SotcCore").let { c ->
                c.getMethod("isSotcSerial", String::class.java).invoke(c.getField("INSTANCE").get(null), serial) as? Boolean
            }
        }.getOrNull()
        return r ?: (serial == "SCUS-97472")
    }

    /** God of War, USA PS2 disc (recomp core), recognised by the serial the scanner reads from SYSTEM.CNF. */
    fun isGodOfWar(serial: String?): Boolean {
        if (serial == null) return false
        val r = runCatching {
            Class.forName("com.noryan.nebulos.core.gow.GowCore").let { c ->
                c.getMethod("isGowSerial", String::class.java).invoke(c.getField("INSTANCE").get(null), serial) as? Boolean
            }
        }.getOrNull()
        return r ?: (serial == "SCUS-97399")
    }

    /** Dark Cloud (the first game), USA PS2 disc (Chronicle core), recognised by the serial the scanner reads from SYSTEM.CNF. */
    fun isDarkCloud(serial: String?): Boolean {
        if (serial == null) return false
        val r = runCatching {
            Class.forName("com.noryan.nebulos.core.darkcloud.DarkCloudCore").let { c ->
                c.getMethod("isDarkCloudSerial", String::class.java).invoke(c.getField("INSTANCE").get(null), serial) as? Boolean
            }
        }.getOrNull()
        return r ?: (serial == "SCUS-97111")
    }

    /** Dark Cloud 2 / Dark Chronicle, PAL PS2 disc only (ChronicleTwo core), recognised by the serial the scanner reads from SYSTEM.CNF. */
    fun isDarkChronicle(serial: String?): Boolean {
        if (serial == null) return false
        val r = runCatching {
            Class.forName("com.noryan.nebulos.core.darkchronicle.DarkChronicleCore").let { c ->
                c.getMethod("isDarkChronicleSerial", String::class.java).invoke(c.getField("INSTANCE").get(null), serial) as? Boolean
            }
        }.getOrNull()
        return r ?: (serial == "SCES-51190")
    }

    /** Super Smash Bros. Melee (NTSC 1.02, GALE01): the Melee Unlocked Source Port core. */
    fun isMelee(gameId: String?): Boolean {
        if (gameId == null) return false
        val r = runCatching {
            Class.forName("com.noryan.nebulos.core.melee.MeleeCore").let { c ->
                c.getMethod("isMeleeGameId", String::class.java).invoke(c.getField("INSTANCE").get(null), gameId) as? Boolean
            }
        }.getOrNull()
        return r ?: (gameId.uppercase() == "GALE01")
    }

    /** The Sly Cooper trilogy (PS2), by disc serial: the SafeHouse core (US discs of all three, the European Sly 2). */
    fun isSly(serial: String?): Boolean {
        if (serial == null) return false
        val r = runCatching {
            Class.forName("com.noryan.nebulos.core.sly.SlyCore").let { c ->
                c.getMethod("isSlySerial", String::class.java).invoke(c.getField("INSTANCE").get(null), serial) as? Boolean
            }
        }.getOrNull()
        return r ?: (serial.uppercase().replace('_', '-').replace(".", "") in setOf("SCUS-97198", "SCUS-97316", "SCES-52529", "SCUS-97464"))
    }

    /** Ratchet & Clank 2 / Going Commando (PS2), by disc serial: the rac-rs2 core (USA v2.00 and PAL). */
    fun isRac2(serial: String?): Boolean {
        if (serial == null) return false
        val r = runCatching {
            Class.forName("com.noryan.nebulos.core.rac2.Rac2Core").let { c ->
                c.getMethod("isRac2Serial", String::class.java).invoke(c.getField("INSTANCE").get(null), serial) as? Boolean
            }
        }.getOrNull()
        return r ?: (serial.uppercase().replace('_', '-').replace(".", "") in setOf("SCUS-97268", "SCES-51607"))
    }

    /** ICO (any of the seven discs ico-pc accepts), recognised by the serial the scanner reads from SYSTEM.CNF. */
    fun isIco(serial: String?): Boolean {
        if (serial == null) return false
        val r = runCatching {
            Class.forName("com.noryan.nebulos.core.ico.IcoCore").let { c ->
                c.getMethod("isIcoSerial", String::class.java).invoke(c.getField("INSTANCE").get(null), serial) as? Boolean
            }
        }.getOrNull()
        return r ?: (serial == "SCUS-97113")
    }

    /** Super Mario Galaxy 2 (USA SB4E01 revision 0 only: Astral Italian, the native port core), recognised by the Wii disc's game ID. */
    fun isSuperMarioGalaxy2(gameId: String?): Boolean {
        if (gameId == null) return false
        val r = runCatching {
            Class.forName("com.noryan.nebulos.core.smg2.Smg2Core").let { c ->
                c.getMethod("isSmg2GameId", String::class.java).invoke(c.getField("INSTANCE").get(null), gameId) as? Boolean
            }
        }.getOrNull()
        return r ?: (gameId.uppercase() == "SB4E01")
    }

    /** Super Mario Galaxy (revision 0: RMGE01 / RMGP01 / RMGJ01; Nebula core), recognised by the Wii disc's game ID. */
    fun isSuperMarioGalaxy(gameId: String?): Boolean {
        if (gameId == null) return false
        val r = runCatching {
            Class.forName("com.noryan.nebulos.core.galaxy.GalaxyCore").let { c ->
                c.getMethod("isGalaxyGameId", String::class.java).invoke(c.getField("INSTANCE").get(null), gameId) as? Boolean
            }
        }.getOrNull()
        return r ?: (gameId.uppercase() in setOf("RMGE01", "RMGP01", "RMGJ01"))
    }

    /** Super Mario Sunshine (US revision 0: GMSE01; PC port core), recognised by the GameCube disc's game ID. */
    fun isSuperMarioSunshine(gameId: String?): Boolean {
        if (gameId == null) return false
        val r = runCatching {
            Class.forName("com.noryan.nebulos.core.sunshine.SunshineCore").let { c ->
                c.getMethod("isSunshineGameId", String::class.java).invoke(c.getField("INSTANCE").get(null), gameId) as? Boolean
            }
        }.getOrNull()
        return r ?: (gameId.uppercase() == "GMSE01")
    }

    /** Metroid Prime 2: Echoes, the GameCube discs only (G2ME01 / G2MP01; PC port core), recognised by the disc's game ID. The Trilogy stays with PrimeHack. */
    fun isMetroidPrime2Echoes(gameId: String?): Boolean {
        if (gameId == null) return false
        val r = runCatching {
            Class.forName("com.noryan.nebulos.core.echoes.EchoesCore").let { c ->
                c.getMethod("isEchoesGameId", String::class.java).invoke(c.getField("INSTANCE").get(null), gameId) as? Boolean
            }
        }.getOrNull()
        return r ?: (gameId.uppercase() in setOf("G2ME01", "G2MP01"))
    }

    /** New Super Mario Bros. Wii, the USA disc (SMNE01; recompiled core), recognised by the disc's game ID. */
    fun isNsmbw(gameId: String?): Boolean {
        if (gameId == null) return false
        val r = runCatching {
            Class.forName("com.noryan.nebulos.core.nsmbw.NsmbwCore").let { c ->
                c.getMethod("isNsmbwGameId", String::class.java).invoke(c.getField("INSTANCE").get(null), gameId) as? Boolean
            }
        }.getOrNull()
        return r ?: (gameId.uppercase() == "SMNE01")
    }

    /** Metroid Prime 3: Corruption, the USA disc only (RM3E01; recompiled core), recognised by the disc's game ID. The Trilogy stays with PrimeHack. */
    fun isMetroidPrime3(gameId: String?): Boolean {
        if (gameId == null) return false
        val r = runCatching {
            Class.forName("com.noryan.nebulos.core.corruption.CorruptionCore").let { c ->
                c.getMethod("isCorruptionGameId", String::class.java).invoke(c.getField("INSTANCE").get(null), gameId) as? Boolean
            }
        }.getOrNull()
        return r ?: (gameId.uppercase() == "RM3E01")
    }

    /** Twilight Princess HD (Wii U; recompiled core), recognised by title: only Wii U games are asked. */
    fun isTwilightPrincessHd(title: String?): Boolean = title != null && Regex("twilight\\W*princess", RegexOption.IGNORE_CASE).containsMatchIn(title)

    /** Ocarina of Time, Switch 2 (Longshot), recognised by title: only Switch 2 games are asked, so the N64 ROM stays with Ship of Harkinian. */
    fun isOcarinaSwitch2(title: String?): Boolean = title != null && Regex("ocarina\\W*of\\W*time", RegexOption.IGNORE_CASE).containsMatchIn(title)

    /** Ship of Harkinian runs only the N64 Ocarina of Time ROMs (recognised by title: an N64 ROM has no disc ID the scanner stores). */
    fun isOcarinaOfTime(title: String?): Boolean {
        if (title == null) return false
        val r = runCatching {
            Class.forName("com.noryan.nebulos.core.shipwright.ShipwrightCore").let { c ->
                c.getMethod("isOcarinaOfTimeTitle", String::class.java).invoke(c.getField("INSTANCE").get(null), title) as? Boolean
            }
        }.getOrNull()
        return r ?: OOT_TITLE.containsMatchIn(title)
    }

    /** 2 Ship 2 Harkinian runs only the N64 Majora's Mask ROMs (recognised by title, like Ocarina of Time). */
    fun isMajorasMask(title: String?): Boolean {
        if (title == null) return false
        val r = runCatching {
            Class.forName("com.noryan.nebulos.core.twoship.TwoshipCore").let { c ->
                c.getMethod("isMajorasMaskTitle", String::class.java).invoke(c.getField("INSTANCE").get(null), title) as? Boolean
            }
        }.getOrNull()
        return r ?: MM_TITLE.containsMatchIn(title)
    }

    fun isWindWakerHd(title: String?): Boolean {
        if (title == null) return false
        val r = runCatching {
            Class.forName("com.noryan.nebulos.core.wwhd.WwhdCore").let { c ->
                c.getMethod("isWindWakerHdTitle", String::class.java).invoke(c.getField("INSTANCE").get(null), title) as? Boolean
            }
        }.getOrNull()
        return r ?: WWHD_TITLE.containsMatchIn(title)
    }

    /** Super Mario 64 (N64; Ghostship core), recognised by title (the N64 list has no disc ID); the ROM hash is checked when the game starts. */
    fun isSuperMario64(title: String?): Boolean {
        if (title == null) return false
        val r = runCatching {
            Class.forName("com.noryan.nebulos.core.sm64.Sm64Core").let { c ->
                c.getMethod("isSuperMario64Title", String::class.java).invoke(c.getField("INSTANCE").get(null), title) as? Boolean
            }
        }.getOrNull()
        return r ?: Regex("super\\s*mario\\s*64(?!\\s*ds)", RegexOption.IGNORE_CASE).containsMatchIn(title)
    }

    /** The Legend of Zelda: A Link to the Past (SNES; zelda3 core), recognised by title (the SNES list has no disc ID); the ROM hash is checked when the game starts. */
    fun isLinkToThePast(title: String?): Boolean = title != null && Regex("link\\W+to\\W+the\\W+past", RegexOption.IGNORE_CASE).containsMatchIn(title)

    /** Metroid (NES; metroid1 core): the first game by its plain title only (Metroid II, Fusion, Prime and the rest have their own cores). */
    fun isOriginalMetroid(title: String?): Boolean = title != null && Regex("^\\s*metroid\\s*([(\\[].*)?$", RegexOption.IGNORE_CASE).containsMatchIn(title)

    /** The Legend of Zelda (NES; zelda1 core): the first game's own title only (not Zelda II or other consoles' subtitled games); the ROM is checked when the game starts. */
    fun isOriginalZelda(title: String?): Boolean = title != null && Regex("^\\s*(the\\s+)?legend\\s+of\\s+zelda(,\\s*the)?\\s*([(\\[].*)?$", RegexOption.IGNORE_CASE).containsMatchIn(title)

    /** Zelda II: The Adventure of Link (NES; zelda2 core), recognised by title; the ROM is checked when the game starts. */
    fun isZelda2(title: String?): Boolean = title != null && Regex("zelda\\W*(ii|2)\\b|zelda\\b.*\\badventure\\W+of\\W+link", RegexOption.IGNORE_CASE).containsMatchIn(title)

    /** Super Mario Bros. (NES; smb1 core): the first game's own title only (not 2, 3, Deluxe or Wonder); the ROM is checked when the game starts. */
    fun isOriginalMarioBros(title: String?): Boolean = title != null && Regex("^\\s*super\\s+mario\\s+bros\\.?\\s*([(\\[].*)?$", RegexOption.IGNORE_CASE).containsMatchIn(title)

    /** New Super Mario Bros. U Deluxe (Switch; the 32-bit native port, nsmbu core), recognised by title (not the Wii U New Super Mario Bros. U). */
    fun isNsmbuDeluxe(title: String?): Boolean = title != null && Regex("mario\\W*bros\\W*u\\W*deluxe", RegexOption.IGNORE_CASE).containsMatchIn(title)

    /** Metroid: Other M (Wii; the native port, otherm core), recognised by title; the disc is checked when its files are unpacked. */
    fun isMetroidOtherM(title: String?): Boolean = title != null && Regex("metroid\\W+other\\W*m\\b", RegexOption.IGNORE_CASE).containsMatchIn(title)

    /** The Legend of Zelda: Phantom Hourglass (DS; the native recompilation, ph core), recognised by title; the ROM's SHA-1 is checked when the game starts. */
    fun isPhantomHourglass(title: String?): Boolean = title != null && Regex("phantom\\W*hourglass", RegexOption.IGNORE_CASE).containsMatchIn(title)

    /** The Legend of Zelda: Spirit Tracks (DS; the native recompilation, st core), recognised by title; the ROM's SHA-1 is checked when the game starts. */
    fun isSpiritTracks(title: String?): Boolean = title != null && Regex("spirit\\W*tracks", RegexOption.IGNORE_CASE).containsMatchIn(title)

    /** Oracle of Ages / Oracle of Seasons (Game Boy Color; the native port, oracles core), recognised by title; the ROM's SHA-1 is checked when a game starts. */
    fun isOracleGame(title: String?): Boolean = title != null && Regex("oracle\\W+of\\W+(ages|seasons)", RegexOption.IGNORE_CASE).containsMatchIn(title)

    /** The Legend of Zelda: The Minish Cap (GBA; tmc core), recognised by title; the ROM's SHA-1 is checked when the game starts. */
    fun isMinishCap(title: String?): Boolean = title != null && Regex("minish\\W*cap", RegexOption.IGNORE_CASE).containsMatchIn(title)

    /** Pokemon Ruby (GBA; ruby core) and FireRed (firered core), by title; the ROM's SHA-1 is checked when the game starts. */
    fun isPokemonRuby(title: String?): Boolean = title != null && Regex("pok.mon\\W*ruby", RegexOption.IGNORE_CASE).containsMatchIn(title)
    fun isPokemonFireRed(title: String?): Boolean = title != null && Regex("pok.mon\\W*fire\\W*red", RegexOption.IGNORE_CASE).containsMatchIn(title)

    /** Pokemon Emerald (GBA; emerald core), recognised by title; the ROM's SHA-1 is checked when the game starts. */
    fun isPokemonEmerald(title: String?): Boolean = title != null && Regex("pok.mon\\W*emerald", RegexOption.IGNORE_CASE).containsMatchIn(title)

    /** Super Mario Bros. 3 (NES; smb3 core): the NES game only; the ROM is checked when it starts. */
    fun isMarioBros3(title: String?): Boolean = title != null && Regex("^\\s*super\\s+mario\\s+bros\\.?\\s*3\\s*([(\\[].*)?$", RegexOption.IGNORE_CASE).containsMatchIn(title)

    /** Super Smash Bros. for the Nintendo 64 (ssb core): the first game only (not Melee, Brawl, Ultimate or the 3DS / Wii U games); the ROM hash is checked when it starts. */
    fun isSmash64(title: String?): Boolean = title != null && Regex("^\\s*super\\s+smash\\s+bros\\.?\\s*([(\\[].*)?$", RegexOption.IGNORE_CASE).containsMatchIn(title)

    /** Game Boy games the gb core runs (Pokemon Red/Blue/Yellow/Gold/Silver/Crystal, Super Mario Land 1 and 2, Link's Awakening DX), recognised by title; keep in step with GbCore.GAMES. */
    fun isGbRecompGame(title: String?): Boolean = title != null && Regex("^\\s*pok.mon\\W+(red|blue|yellow|gold|silver|crystal)\\b|^\\s*super\\W*mario\\W*land\\b|^\\s*metroid\\W*(ii|2)\\b|link.?s\\W*awakening\\W*dx", RegexOption.IGNORE_CASE).containsMatchIn(title)

    /** The Legend of Zelda: A Link Between Worlds (3DS; 32-bit native port, albw core), recognised by title. */
    fun isLinkBetweenWorlds(title: String?): Boolean = title != null && Regex("link\\W+between\\W+worlds", RegexOption.IGNORE_CASE).containsMatchIn(title)

    /** Metroid: Samus Returns (3DS; native port, msr core), recognised by title (not Metroid II: Return of Samus). */
    fun isSamusReturns(title: String?): Boolean = title != null && Regex("samus\\W+returns", RegexOption.IGNORE_CASE).containsMatchIn(title)

    /** Metroid: Zero Mission (GBA; mzm core), recognised by title; the ROM's SHA-1 is checked when the game starts. */
    fun isZeroMission(title: String?): Boolean = title != null && Regex("metroid\\W+zero\\W+mission|zero\\W+mission", RegexOption.IGNORE_CASE).containsMatchIn(title)

    /** Metroid Fusion (GBA; mfusion core), recognised by title; the ROM's SHA-1 is checked when the game starts. */
    fun isMetroidFusion(title: String?): Boolean = title != null && Regex("metroid\\W+fusion", RegexOption.IGNORE_CASE).containsMatchIn(title)

    /** Super Metroid (SNES; the sm decompilation core), recognised by title; the ROM hash is checked when the game starts. */
    fun isSuperMetroid(title: String?): Boolean = title != null && Regex("super\\W*metroid", RegexOption.IGNORE_CASE).containsMatchIn(title)

    /** Super Mario World (SNES; smw core), recognised by title (not "World 2", Yoshi's Island); the ROM hash is checked when the game starts. */
    fun isSuperMarioWorld(title: String?): Boolean = title != null && Regex("super\\W*mario\\W*world(?!\\W*2)", RegexOption.IGNORE_CASE).containsMatchIn(title)

    fun isBotw(title: String?): Boolean = title != null && Regex("breath\\s*of\\s*the\\s*wild", RegexOption.IGNORE_CASE).containsMatchIn(title)

    fun isSmo(title: String?): Boolean = title != null && Regex("super\\s*mario\\s*odyssey", RegexOption.IGNORE_CASE).containsMatchIn(title)

    fun isMetroidDread(title: String?): Boolean = title != null && Regex("metroid\\W*dread", RegexOption.IGNORE_CASE).containsMatchIn(title)

    /** Metroid Prime 4: Beyond (Switch; its own core, the Prime 4 runtime), recognised by title. */
    /** The Legend of Zelda: Echoes of Wisdom (Switch; its own core, the Odyssey runtime), recognised by title. */
    fun isEchoesOfWisdom(title: String?): Boolean = title != null && Regex("echoes\\W*of\\W*wisdom", RegexOption.IGNORE_CASE).containsMatchIn(title)

    /** The Legend of Zelda: Skyward Sword HD (Switch; its own core, the Odyssey runtime), recognised by title (the Wii game is another system). */
    /** Pokemon Shield (Switch; swsh core), recognised by title; the dump's build id is checked when the game is prepared. */
    fun isPokemonShield(title: String?): Boolean = title != null && Regex("pok.mon\\W*shield", RegexOption.IGNORE_CASE).containsMatchIn(title)
    fun isSkywardSwordHd(title: String?): Boolean = title != null && Regex("skyward\\W*sword", RegexOption.IGNORE_CASE).containsMatchIn(title)

    /** The Legend of Zelda: Link's Awakening (Switch remake; the native runtime core claims it by title). */
    fun isLinksAwakening(title: String?): Boolean = title != null && Regex("link.?s\\W*awakening", RegexOption.IGNORE_CASE).containsMatchIn(title)

    fun isSuperMario3dWorld(title: String?): Boolean = title != null && Regex("3d\\W*world|bowser", RegexOption.IGNORE_CASE).containsMatchIn(title)
    /** Metroid Prime Remastered: also under the plain name "Metroid Prime" (asked only about Switch games, so no GameCube disc gets here). */
    fun isPrimeRemastered(title: String?): Boolean = title != null && Regex("metroid\\W*prime(\\W*remaster|\\s*([(\\[].*)?$)", RegexOption.IGNORE_CASE).containsMatchIn(title)
    fun isMetroidPrime4(title: String?): Boolean = title != null && Regex("metroid\\W*prime\\W*4", RegexOption.IGNORE_CASE).containsMatchIn(title)
    /** Super Mario Bros. Wonder (Switch; its own core, the Odyssey runtime), recognised by title. */
    fun isSuperMarioWonder(title: String?): Boolean = title != null && Regex("mario\\W*bros\\W*wonder", RegexOption.IGNORE_CASE).containsMatchIn(title)

    fun isTotk(title: String?): Boolean = title != null && Regex("tears\\s*of\\s*the\\s*kingdom", RegexOption.IGNORE_CASE).containsMatchIn(title)

    /** Cores that run a game as a native port / recompilation instead of emulating the console (their games are tinted cyan in the list). */
    private val NATIVE_PORTS = setOf("swsh", "ruby", "firered", "smg2", "darkcloud", "darkchronicle", "sly", "melee", "ico", "smo", "jak", "sotc", "gow", "botw", "totk", "wwhd", "dusklight", "shipwright", "twoship", "galaxy", "sunshine", "echoes", "corruption", "tphd", "longshot", "dread", "mp4", "sshd", "sm64", "wonder", "sm3dw", "las", "eow", "zelda3", "supermetroid", "smw", "zelda1", "metroid1", "smb1", "albw", "msr", "mzm", "mfusion", "nsmbu", "otherm", "ph", "mpr", "st", "oracles", "tmc", "emerald", "gb", "ssb", "smb3", "zelda2", "nsmbw", "rac2")
    fun isNativePort(coreId: String) = coreId in NATIVE_PORTS

    fun isGameSpecific(coreId: String) = coreId in matchers || coreId in titleMatchers

    /** True when [coreId] may run this game (cores that are not game-specific can run anything). [title] is the game's name. */
    fun canRun(coreId: String, gameId: String?, title: String? = null): Boolean =
        matchers[coreId]?.invoke(gameId) ?: titleMatchers[coreId]?.invoke(title) ?: true

    /** True when [coreId] is a one-game core and this IS its game: it then wins the automatic choice. */
    fun claims(coreId: String, gameId: String?, title: String?): Boolean =
        matchers[coreId]?.let { gameId != null && it(gameId) } ?: titleMatchers[coreId]?.invoke(title) ?: false
}
