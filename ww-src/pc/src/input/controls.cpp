// Gamepad layout for the PC port.
//
// The default follows the button *names* of Xbox-style pads: Xbox B = GameCube B (sword),
// Xbox X = GameCube X. (Aurora's own default is positional: the left face button is GameCube B.)
// The layout can be changed in <userPath>/controls.ini, created with comments on first run; on
// Windows that's %APPDATA%\The Wind Waker\controls.ini.
#include "pc/controls.h"

#include <dolphin/pad.h>
#include <SDL3/SDL_gamepad.h>

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>

namespace {

struct NativeName {
    const char* name;
    u32 button;
};

// Names accepted in controls.ini for the pad's buttons (Xbox labels and SDL's positional names).
const NativeName kNativeNames[] = {
    {"A", SDL_GAMEPAD_BUTTON_SOUTH},
    {"B", SDL_GAMEPAD_BUTTON_EAST},
    {"X", SDL_GAMEPAD_BUTTON_WEST},
    {"Y", SDL_GAMEPAD_BUTTON_NORTH},
    {"SOUTH", SDL_GAMEPAD_BUTTON_SOUTH},
    {"EAST", SDL_GAMEPAD_BUTTON_EAST},
    {"WEST", SDL_GAMEPAD_BUTTON_WEST},
    {"NORTH", SDL_GAMEPAD_BUTTON_NORTH},
    {"LB", SDL_GAMEPAD_BUTTON_LEFT_SHOULDER},
    {"RB", SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER},
    {"LS", SDL_GAMEPAD_BUTTON_LEFT_STICK},
    {"RS", SDL_GAMEPAD_BUTTON_RIGHT_STICK},
    {"BACK", SDL_GAMEPAD_BUTTON_BACK},
    {"START", SDL_GAMEPAD_BUTTON_START},
    {"GUIDE", SDL_GAMEPAD_BUTTON_GUIDE},
    {"DPAD_UP", SDL_GAMEPAD_BUTTON_DPAD_UP},
    {"DPAD_DOWN", SDL_GAMEPAD_BUTTON_DPAD_DOWN},
    {"DPAD_LEFT", SDL_GAMEPAD_BUTTON_DPAD_LEFT},
    {"DPAD_RIGHT", SDL_GAMEPAD_BUTTON_DPAD_RIGHT},
    {"NONE", PAD_NATIVE_BUTTON_INVALID},
};

struct GcName {
    const char* name;
    PADButton button;
};

// GameCube buttons, in the order of Aurora's mapping tables.
const GcName kGcButtons[PAD_BUTTON_COUNT] = {
    {"A", PAD_BUTTON_A},         {"B", PAD_BUTTON_B},         {"X", PAD_BUTTON_X},
    {"Y", PAD_BUTTON_Y},         {"START", PAD_BUTTON_START}, {"Z", PAD_TRIGGER_Z},
    {"L", PAD_TRIGGER_L},        {"R", PAD_TRIGGER_R},        {"UP", PAD_BUTTON_UP},
    {"DOWN", PAD_BUTTON_DOWN},   {"LEFT", PAD_BUTTON_LEFT},   {"RIGHT", PAD_BUTTON_RIGHT},
};

// Default layout, by name. L and R stay on the analog triggers (Aurora's axis mapping).
const u32 kDefaultLayout[PAD_BUTTON_COUNT] = {
    SDL_GAMEPAD_BUTTON_SOUTH,          // A
    SDL_GAMEPAD_BUTTON_EAST,           // B
    SDL_GAMEPAD_BUTTON_WEST,           // X
    SDL_GAMEPAD_BUTTON_NORTH,          // Y
    SDL_GAMEPAD_BUTTON_START,          // START
    SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, // Z
    SDL_GAMEPAD_BUTTON_LEFT_SHOULDER,  // L: LB, besides the left trigger (targeting on either)
    PAD_NATIVE_BUTTON_INVALID,         // R (right trigger)
    SDL_GAMEPAD_BUTTON_DPAD_UP,        // UP
    SDL_GAMEPAD_BUTTON_DPAD_DOWN,      // DOWN
    SDL_GAMEPAD_BUTTON_DPAD_LEFT,      // LEFT
    SDL_GAMEPAD_BUTTON_DPAD_RIGHT,     // RIGHT
};
u32 g_layout[PAD_BUTTON_COUNT];
bool g_invertCameraX = false;
bool g_invertCameraY = false;
bool g_invertAimY = true;

const char kDefaultIni[] =
    "; Wind Waker PC - controller layout\n"
    ";\n"
    "; Each line maps a GameCube button to a button of your controller.\n"
    "; Controller buttons (Xbox labels): A B X Y LB RB LS RS BACK START GUIDE\n"
    ";   DPAD_UP DPAD_DOWN DPAD_LEFT DPAD_RIGHT, or NONE.\n"
    "; L and R are the analog triggers (LT / RT); a button mapped to them works too.\n"
    ";\n"
    "; layout = name     : Xbox B = GameCube B (default)\n"
    "; layout = position : the left face button (Xbox X) = GameCube B, like the GameCube pad\n"
    "; Lines below 'layout' override single buttons.\n"
    "\n"
    "layout = name\n"
    "\n"
    "; A = A\n"
    "; B = B\n"
    "; X = X\n"
    "; Y = Y\n"
    "; Z = RB\n"
    "; START = START\n"
    "; L = LB\n"
    "; R = NONE\n"
    "\n"
    "; Camera (right stick): 1 inverts the horizontal / vertical direction.\n"
    "; Changes to this file apply while the game runs.\n"
    "invert_camera_x = 0\n"
    "invert_camera_y = 0\n"
    "; Aiming (first person, telescope, bow, hookshot...): 1 = pushing up looks up.\n"
    "invert_aim_y = 1\n"
    "\n"
    "; Button icons on screen: xbox (default) or gamecube.\n"
    "button_icons = xbox\n"
    "\n"
    "; Stick dead zones (0-32767). Leave commented out for the defaults.\n"
    "; stick_deadzone = 7849\n"
    "; cstick_deadzone = 8689\n";

void build_mapping(PADButtonMapping out[PAD_BUTTON_COUNT]) {
    for (int i = 0; i < PAD_BUTTON_COUNT; i++) {
        out[i].nativeButton = g_layout[i];
        out[i].padButton = kGcButtons[i].button;
    }
}

// Aurora's default axes (sticks, analog triggers for L/R); PADSetDefaultMapping replaces both
// tables, so pass them along unchanged.
const PADAxisMapping kDefaultAxes[PAD_AXIS_COUNT] = {
    {{SDL_GAMEPAD_AXIS_LEFTX, AXIS_SIGN_POSITIVE}, SDL_GAMEPAD_BUTTON_INVALID, PAD_AXIS_LEFT_X_POS},
    {{SDL_GAMEPAD_AXIS_LEFTX, AXIS_SIGN_NEGATIVE}, SDL_GAMEPAD_BUTTON_INVALID, PAD_AXIS_LEFT_X_NEG},
    // SDL's gamepad y axis is inverted from the GameCube's.
    {{SDL_GAMEPAD_AXIS_LEFTY, AXIS_SIGN_NEGATIVE}, SDL_GAMEPAD_BUTTON_INVALID, PAD_AXIS_LEFT_Y_POS},
    {{SDL_GAMEPAD_AXIS_LEFTY, AXIS_SIGN_POSITIVE}, SDL_GAMEPAD_BUTTON_INVALID, PAD_AXIS_LEFT_Y_NEG},
    {{SDL_GAMEPAD_AXIS_RIGHTX, AXIS_SIGN_POSITIVE}, SDL_GAMEPAD_BUTTON_INVALID, PAD_AXIS_RIGHT_X_POS},
    {{SDL_GAMEPAD_AXIS_RIGHTX, AXIS_SIGN_NEGATIVE}, SDL_GAMEPAD_BUTTON_INVALID, PAD_AXIS_RIGHT_X_NEG},
    {{SDL_GAMEPAD_AXIS_RIGHTY, AXIS_SIGN_NEGATIVE}, SDL_GAMEPAD_BUTTON_INVALID, PAD_AXIS_RIGHT_Y_POS},
    {{SDL_GAMEPAD_AXIS_RIGHTY, AXIS_SIGN_POSITIVE}, SDL_GAMEPAD_BUTTON_INVALID, PAD_AXIS_RIGHT_Y_NEG},
    {{SDL_GAMEPAD_AXIS_LEFT_TRIGGER, AXIS_SIGN_POSITIVE}, SDL_GAMEPAD_BUTTON_INVALID, PAD_AXIS_TRIGGER_L},
    {{SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, AXIS_SIGN_POSITIVE}, SDL_GAMEPAD_BUTTON_INVALID, PAD_AXIS_TRIGGER_R},
};

// The axes with the camera inversion settings applied (the right stick's directions swapped).
void build_axes(PADAxisMapping out[PAD_AXIS_COUNT]) {
    std::memcpy(out, kDefaultAxes, sizeof(kDefaultAxes));
    for (int i = 0; i < PAD_AXIS_COUNT; i++) {
        const PADAxis axis = out[i].padAxis;
        const bool flip = ((axis == PAD_AXIS_RIGHT_X_POS || axis == PAD_AXIS_RIGHT_X_NEG) && g_invertCameraX) ||
                          ((axis == PAD_AXIS_RIGHT_Y_POS || axis == PAD_AXIS_RIGHT_Y_NEG) && g_invertCameraY);
        if (flip) {
            out[i].nativeAxis.sign =
                out[i].nativeAxis.sign == AXIS_SIGN_POSITIVE ? AXIS_SIGN_NEGATIVE : AXIS_SIGN_POSITIVE;
        }
    }
}

void install_defaults() {
    PADDefaultMapping mapping{};
    build_mapping(mapping.buttons);
    build_axes(mapping.axes);
    for (PADControllerType type : {PAD_TYPE_STANDARD, PAD_TYPE_XBOX360, PAD_TYPE_XBOXONE}) {
        PADSetDefaultMapping(&mapping, type);
    }
}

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

bool native_from_name(const std::string& name, u32* out) {
    for (const NativeName& n : kNativeNames) {
        if (name == n.name) {
            *out = n.button;
            return true;
        }
    }
    return false;
}

void set_position_layout() {
    g_layout[1] = SDL_GAMEPAD_BUTTON_WEST;  // GameCube B on the left face button
    g_layout[2] = SDL_GAMEPAD_BUTTON_EAST;  // GameCube X on the right face button
}

bool g_xboxIcons = true;
int g_stickDeadzone = -1;
int g_cstickDeadzone = -1;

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
            std::fprintf(stderr, "[pc] controls.ini:%d: expected 'key = value'\n", lineNo);
            continue;
        }
        std::string key = upper(trim(s.substr(0, eq)));
        std::string rawValue = trim(s.substr(eq + 1));
        std::string value = upper(rawValue);
        if (pc_kbm_parse(key, rawValue, lineNo)) {  // keyboard, mouse and gyro (keyboard_mouse.cpp)
            continue;
        }
        if (key == "LAYOUT") {
            if (value == "POSITION") {
                set_position_layout();
            } else if (value != "NAME") {
                std::fprintf(stderr, "[pc] controls.ini:%d: layout must be 'name' or 'position'\n", lineNo);
            }
            continue;
        }
        if (key == "INVERT_AIM_Y") {
            g_invertAimY = value == "1" || value == "YES" || value == "ON" || value == "TRUE";
            continue;
        }
        if (key == "INVERT_CAMERA_X" || key == "INVERT_CAMERA_Y") {
            const bool on = value == "1" || value == "YES" || value == "ON" || value == "TRUE";
            (key == "INVERT_CAMERA_X" ? g_invertCameraX : g_invertCameraY) = on;
            continue;
        }
        if (key == "BUTTON_ICONS") {
            if (value == "XBOX" || value == "GAMECUBE") {
                g_xboxIcons = value == "XBOX";
            } else {
                std::fprintf(stderr, "[pc] controls.ini:%d: button_icons must be 'xbox' or 'gamecube'\n", lineNo);
            }
            continue;
        }
        if (key == "STICK_DEADZONE" || key == "CSTICK_DEADZONE") {
            int v = std::atoi(value.c_str());
            (key == "STICK_DEADZONE" ? g_stickDeadzone : g_cstickDeadzone) = v;
            continue;
        }
        int gc = -1;
        for (int i = 0; i < PAD_BUTTON_COUNT; i++) {
            if (key == kGcButtons[i].name) {
                gc = i;
            }
        }
        u32 native;
        if (gc < 0 || !native_from_name(value, &native)) {
            std::fprintf(stderr, "[pc] controls.ini:%d: unknown button in '%s'\n", lineNo, s.c_str());
            continue;
        }
        g_layout[gc] = native;
    }
}

std::string g_iniPath;
std::filesystem::file_time_type g_iniTime;

}  // namespace

void pc_controls_set_defaults() {
    std::memcpy(g_layout, kDefaultLayout, sizeof(g_layout));
    install_defaults();
}

namespace {
void apply_to_pads();

void load_ini(const std::string& path) {
    // (Also a reload: back to the defaults, then the file.)
    std::memcpy(g_layout, kDefaultLayout, sizeof(g_layout));
    g_invertCameraX = g_invertCameraY = false;
    g_invertAimY = true;
    g_xboxIcons = true;
    g_stickDeadzone = g_cstickDeadzone = -1;
    pc_kbm_reset();
    if (!path.empty()) {
        g_iniPath = path;
        FILE* f = std::fopen(path.c_str(), "r");
        if (f == nullptr) {
            if (FILE* out = std::fopen(path.c_str(), "w")) {
                std::fputs(kDefaultIni, out);
                std::fputs(pc_kbm_ini_text(false).c_str(), out);
                std::fclose(out);
            }
        } else {
            parse_ini(f);
            std::fclose(f);
            // A file from an older version: append the settings it doesn't have yet, with their
            // defaults and comments (the rest of the file is left as it is).
            const std::string missing = pc_kbm_ini_text(true);
            if (missing.find(" = ") != std::string::npos) {
                if (FILE* out = std::fopen(path.c_str(), "a")) {
                    std::fputs(missing.c_str(), out);
                    std::fclose(out);
                    std::fprintf(stderr, "[pc] controls.ini: added the new keyboard/mouse settings\n");
                }
            }
        }
        std::error_code ec;
        g_iniTime = std::filesystem::last_write_time(std::filesystem::u8path(path), ec);
    }

    apply_to_pads();
}

}  // namespace

void pc_controls_load(const char* userPath) {
    pc_kbm_init();
    // WWPC_CONTROLS_INI=path: another controls.ini (tests; the player's own file stays untouched).
    const char* overridePath = std::getenv("WWPC_CONTROLS_INI");
    if (overridePath != nullptr && overridePath[0] != '\0') {
        load_ini(overridePath);
    } else {
        load_ini(userPath != nullptr ? std::string(userPath) + "controls.ini" : std::string());
    }
}

namespace {
void apply_to_pads() {
    // The default mapping (for controllers attached later) can only be set before PADInit: on a
    // reload only the connected controllers are updated.
    static bool s_loaded = false;
    if (!s_loaded) {
        install_defaults();
        s_loaded = true;
    }
    PADButtonMapping mapping[PAD_BUTTON_COUNT];
    build_mapping(mapping);
    for (u32 port = 0; port < PAD_CHANMAX; port++) {
        if (PADGetIndexForPort(port) < 0) {
            continue;
        }
        // (PADSetAllButtonMappings is declared without the const its definition has in Aurora,
        // so it isn't exported with C linkage; set the buttons one by one.)
        for (int i = 0; i < PAD_BUTTON_COUNT; i++) {
            PADSetButtonMapping(port, mapping[i]);
        }
        PADAxisMapping axes[PAD_AXIS_COUNT];
        build_axes(axes);
        for (int i = 0; i < PAD_AXIS_COUNT; i++) {
            PADSetAxisMapping(port, axes[i]);
        }
        if (PADDeadZones* dz = PADGetDeadZones(port)) {
            if (g_stickDeadzone >= 0) dz->stickDeadZone = (u16)g_stickDeadzone;
            if (g_cstickDeadzone >= 0) dz->substickDeadZone = (u16)g_cstickDeadzone;
        }
    }
}

}  // namespace

void pc_controls_log() {
    for (u32 port = 0; port < PAD_CHANMAX; port++) {
        if (PADGetIndexForPort(port) < 0) {
            continue;
        }
        u32 count = 0;
        if (PADButtonMapping* cur = PADGetButtonMappings(port, &count)) {
            u32 b = 0, x = 0;
            for (u32 i = 0; i < count; i++) {
                if (cur[i].padButton == PAD_BUTTON_B) b = cur[i].nativeButton;
                if (cur[i].padButton == PAD_BUTTON_X) x = cur[i].nativeButton;
            }
            std::fprintf(stderr, "[pc] controls: port %u '%s': GameCube B <- %s, X <- %s\n", port + 1,
                         PADGetName(port), PADGetNativeButtonName(b), PADGetNativeButtonName(x));
        }
    }
}

bool pc_controls_xbox_icons() {
    return g_xboxIcons;
}

void pc_controls_poll() {
    // Every ~second: reload controls.ini when it was saved since the last load.
    static int s_frames = 0;
    if (g_iniPath.empty() || ++s_frames % 60 != 0) {
        return;
    }
    std::error_code ec;
    const auto t = std::filesystem::last_write_time(std::filesystem::u8path(g_iniPath), ec);
    if (ec || t == g_iniTime) {
        return;
    }
    load_ini(g_iniPath);
    std::fprintf(stderr, "[pc] controls.ini reloaded (camera inverted x=%d y=%d)\n", g_invertCameraX, g_invertCameraY);
}

bool pc_controls_invert_camera_x() {
    return g_invertCameraX;
}

bool pc_controls_invert_camera_y() {
    return g_invertCameraY;
}

bool pc_controls_invert_aim_y() {
    return g_invertAimY;
}
