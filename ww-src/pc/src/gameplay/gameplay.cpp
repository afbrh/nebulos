// Gameplay and comfort options for the PC port, in the spirit of Wind Waker HD.
//
// They are read from <userPath>/gameplay.ini, created with comments on first run; on Windows
// that's %APPDATA%\The Wind Waker\gameplay.ini. Changes to the file apply while the game runs.
// WWPC_GAMEPLAY_INI=path reads (and creates) another file instead, for tests. WWPC_LOG_SHIP=1
// logs the boat's speed and the wind, WWPC_LOG_RUMBLE=1 the motor starts.
// The game code that uses them is guarded with TARGET_PC (d_a_ship, d_kankyo_wether,
// f_op_msg_mng, d_msg, JUTGamePad).
#include "pc/gameplay.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>

namespace {

const char kDefaultIni[] =
    "; Wind Waker PC - gameplay options\n"
    ";\n"
    "; 1 = on, 0 = off. Changes to this file apply while the game runs.\n"
    "\n"
    "; Swift sail (like Wind Waker HD, without having to get the item): while sailing with the\n"
    "; sail up, the wind always blows in the boat's direction and the boat goes faster.\n"
    "; The Wind Waker song still sets the wind when the sail is down. Cyclones, whirlpools and\n"
    "; cutscenes keep the original behaviour.\n"
    "swift_sail = 1\n"
    "; Top speed with the swift sail, as a multiple of the normal top speed (1.0 to 3.0; HD ~ 2).\n"
    "swift_sail_speed = 2.0\n"
    "\n"
    "; Dialogue text speed: 0 = original, 1 = fast, 2 = instant (each text box at once).\n"
    "; Text boxes still wait for you to press A; timed text in cutscenes keeps its timing.\n"
    "fast_text = 1\n"
    "\n"
    "; Controller vibration (also needs Vibration ON in the game's Options menu).\n"
    "rumble = 1\n"
    "; Vibration strength in percent (1 to 100).\n"
    "rumble_strength = 100\n"
    "\n"
    "; Autosave: going through a door or arriving somewhere saves the game to one of three automatic\n"
    "; snapshots (Select menu, and \"last door\" on the Game Over screen), at most once every\n"
    "; autosave_interval minutes (1 to 30). The memory card saves are never touched.\n"
    "autosave = 1\n"
    "autosave_interval = 5\n";

struct Settings {
    bool swiftSail = true;
    float swiftSailSpeed = 2.0f;
    int fastText = 1;
    bool rumble = true;
    int rumbleStrength = 100;
    bool autosave = true;
    int autosaveInterval = 5;
};

Settings g_settings;
std::string g_iniPath;
std::filesystem::file_time_type g_iniTime;

unsigned g_frame = 0;
unsigned g_headingFrame = 0;
bool g_headingSet = false;
short g_heading = 0;

std::string trim(const std::string& s) {
    size_t b = 0, e = s.size();
    while (b < e && std::isspace((unsigned char)s[b])) b++;
    while (e > b && std::isspace((unsigned char)s[e - 1])) e--;
    return s.substr(b, e - b);
}

std::string upper(std::string s) {
    for (char& c : s) c = (char)std::toupper((unsigned char)c);
    return s;
}

bool parse_bool(const std::string& v) {
    return v == "1" || v == "YES" || v == "ON" || v == "TRUE";
}

void parse_ini(FILE* f) {
    char line[256];
    int lineNo = 0;
    while (std::fgets(line, sizeof(line), f) != nullptr) {
        lineNo++;
        std::string s = trim(line);
        if (s.empty() || s[0] == ';' || s[0] == '#') {
            continue;
        }
        size_t eq = s.find('=');
        if (eq == std::string::npos) {
            std::fprintf(stderr, "[pc] gameplay.ini:%d: expected 'key = value'\n", lineNo);
            continue;
        }
        std::string key = upper(trim(s.substr(0, eq)));
        std::string value = upper(trim(s.substr(eq + 1)));
        if (key == "SWIFT_SAIL") {
            g_settings.swiftSail = parse_bool(value);
        } else if (key == "SWIFT_SAIL_SPEED") {
            float v = (float)std::atof(value.c_str());
            g_settings.swiftSailSpeed = v < 1.0f ? 1.0f : v > 3.0f ? 3.0f : v;
        } else if (key == "FAST_TEXT") {
            int v = std::atoi(value.c_str());
            g_settings.fastText = v < 0 ? 0 : v > 2 ? 2 : v;
        } else if (key == "RUMBLE") {
            g_settings.rumble = parse_bool(value);
        } else if (key == "RUMBLE_STRENGTH") {
            int v = std::atoi(value.c_str());
            g_settings.rumbleStrength = v < 1 ? 1 : v > 100 ? 100 : v;
        } else if (key == "AUTOSAVE") {
            g_settings.autosave = parse_bool(value);
        } else if (key == "AUTOSAVE_INTERVAL") {
            int v = std::atoi(value.c_str());
            g_settings.autosaveInterval = v < 1 ? 1 : v > 30 ? 30 : v;
        } else {
            std::fprintf(stderr, "[pc] gameplay.ini:%d: unknown option '%s'\n", lineNo, s.c_str());
        }
    }
}

void log_settings() {
    std::fprintf(stderr, "[pc] gameplay: swift_sail=%d (x%.2f) fast_text=%d rumble=%d (%d%%)\n",
                 g_settings.swiftSail, g_settings.swiftSailSpeed, g_settings.fastText, g_settings.rumble,
                 g_settings.rumbleStrength);
}

}  // namespace

void pc_gameplay_load(const char* userPath) {
    g_settings = Settings{};
    if (userPath == nullptr) {
        return;
    }
    // WWPC_GAMEPLAY_INI=path: use that file instead (tests, so they never touch the player's file).
    const char* overridePath = std::getenv("WWPC_GAMEPLAY_INI");
    std::string path = overridePath != nullptr && overridePath[0] != '\0' ? std::string(overridePath)
                                                                          : std::string(userPath) + "gameplay.ini";
    g_iniPath = path;
    std::error_code ec;
    FILE* f = std::fopen(path.c_str(), "r");
    if (f == nullptr) {
        if (FILE* out = std::fopen(path.c_str(), "w")) {
            std::fputs(kDefaultIni, out);
            std::fclose(out);
        }
    } else {
        parse_ini(f);
        std::fclose(f);
    }
    g_iniTime = std::filesystem::last_write_time(std::filesystem::u8path(path), ec);
    log_settings();
}

void pc_gameplay_poll() {
    g_frame++;
    // Every ~second: reload gameplay.ini when it was saved since the last load.
    if (g_iniPath.empty() || g_frame % 60 != 0) {
        return;
    }
    std::error_code ec;
    const auto t = std::filesystem::last_write_time(std::filesystem::u8path(g_iniPath), ec);
    if (ec || t == g_iniTime) {
        return;
    }
    // (pc_gameplay_load ignores the directory when WWPC_GAMEPLAY_INI is set.)
    const std::string dir = g_iniPath.size() >= std::strlen("gameplay.ini")
                                ? g_iniPath.substr(0, g_iniPath.size() - std::strlen("gameplay.ini"))
                                : std::string();
    pc_gameplay_load(dir.c_str());
}

bool pc_gameplay_swift_sail() {
    return g_settings.swiftSail;
}

float pc_gameplay_swift_sail_speed() {
    return g_settings.swiftSailSpeed;
}

void pc_gameplay_swift_sail_set_heading(short angle) {
    g_heading = angle;
    g_headingFrame = g_frame;
    g_headingSet = true;
}

bool pc_gameplay_swift_sail_heading(short* angle) {
    if (!g_settings.swiftSail || !g_headingSet || g_frame - g_headingFrame > 3) {
        return false;
    }
    *angle = g_heading;
    return true;
}

int pc_gameplay_fast_text() {
    return g_settings.fastText;
}

bool pc_gameplay_rumble() {
    return g_settings.rumble;
}

int pc_gameplay_rumble_strength() {
    return g_settings.rumbleStrength;
}

bool pc_gameplay_autosave() {
    return g_settings.autosave;
}

int pc_gameplay_autosave_interval() {
    return g_settings.autosaveInterval;
}
