// Keyboard and mouse play, mouse aiming and gyro aiming for the PC port.
//
// The keyboard and mouse are merged into controller port 1 right after PADRead, so they work
// alongside a gamepad: buttons add up, and for each stick the input pushed further wins.
// Keys are SDL scancodes, i.e. physical positions: the default W A S D positions are Z Q S D on a
// French AZERTY keyboard. controls.ini names keys by the labels of the current layout, so the
// file written on an AZERTY keyboard says "Z", "Q", "S", "D".
//
// Mouse: click in the window to capture it (the cursor hides), Escape or leaving the window frees
// it. While captured the mouse turns the camera (as the C-stick) and, while aiming (first person,
// telescope, bow, hookshot...), moves the aim directly (dCamera_c::CalcSubjectAngle).
// Gyro (controls.ini gyro_aim): a controller's gyroscope moves the aim the same way.
//
// Test hooks: WWPC_KBM_TEST=NAME@FRAME[+HOLD],... presses keys / mouse buttons without a person
// (NAME = a key label, MOUSE_LEFT..., or MOVE:dx:dy for a mouse motion each frame, which also
// counts as captured). WWPC_LOG_INPUT=1 logs what the keyboard/mouse sends.
#include "pc/controls.h"
#include "pc/settings_menu.h"

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_video.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <string>
#include <vector>

namespace {

enum Action {
    ACT_STICK_UP,
    ACT_STICK_DOWN,
    ACT_STICK_LEFT,
    ACT_STICK_RIGHT,
    ACT_WALK,
    ACT_A,
    ACT_B,
    ACT_X,
    ACT_Y,
    ACT_Z,
    ACT_L,
    ACT_R,
    ACT_START,
    ACT_DPAD_UP,
    ACT_DPAD_DOWN,
    ACT_DPAD_LEFT,
    ACT_DPAD_RIGHT,
    ACT_CSTICK_UP,
    ACT_CSTICK_DOWN,
    ACT_CSTICK_LEFT,
    ACT_CSTICK_RIGHT,
    ACT_COUNT,
};

constexpr int kMaxInputs = 4;
constexpr s32 kNone = PAD_KEY_INVALID;

struct ActionDef {
    const char* key;      // controls.ini key (upper case; written in lower case)
    u16 padButton;        // GameCube button, 0 for stick directions
    const char* comment;  // written above the line, or nullptr
    s32 defaults[kMaxInputs];
};

const ActionDef kActions[ACT_COUNT] = {
    {"KEY_STICK_UP", 0, "; Main stick (move)", {SDL_SCANCODE_W, kNone}},
    {"KEY_STICK_DOWN", 0, nullptr, {SDL_SCANCODE_S, kNone}},
    {"KEY_STICK_LEFT", 0, nullptr, {SDL_SCANCODE_A, kNone}},
    {"KEY_STICK_RIGHT", 0, nullptr, {SDL_SCANCODE_D, kNone}},
    {"KEY_WALK", 0, "; Held with the stick keys: walk slowly (half tilt)", {SDL_SCANCODE_LCTRL, kNone}},
    {"KEY_A", PAD_BUTTON_A, "; GameCube buttons", {SDL_SCANCODE_SPACE, SDL_SCANCODE_E, kNone}},
    {"KEY_B", PAD_BUTTON_B, nullptr, {PAD_KEY_MOUSE_LEFT, SDL_SCANCODE_F, kNone}},
    {"KEY_X", PAD_BUTTON_X, nullptr, {SDL_SCANCODE_1, kNone}},
    {"KEY_Y", PAD_BUTTON_Y, nullptr, {SDL_SCANCODE_2, kNone}},
    {"KEY_Z", PAD_TRIGGER_Z, nullptr, {SDL_SCANCODE_3, kNone}},
    {"KEY_L", PAD_TRIGGER_L, nullptr, {PAD_KEY_MOUSE_RIGHT, SDL_SCANCODE_TAB, kNone}},
    {"KEY_R", PAD_TRIGGER_R, nullptr, {SDL_SCANCODE_LSHIFT, kNone}},
    {"KEY_START", PAD_BUTTON_START, nullptr, {SDL_SCANCODE_RETURN, kNone}},
    {"KEY_DPAD_UP", PAD_BUTTON_UP, nullptr, {SDL_SCANCODE_UP, kNone}},
    {"KEY_DPAD_DOWN", PAD_BUTTON_DOWN, nullptr, {SDL_SCANCODE_DOWN, kNone}},
    {"KEY_DPAD_LEFT", PAD_BUTTON_LEFT, nullptr, {SDL_SCANCODE_LEFT, kNone}},
    {"KEY_DPAD_RIGHT", PAD_BUTTON_RIGHT, nullptr, {SDL_SCANCODE_RIGHT, kNone}},
    {"KEY_CSTICK_UP", 0, "; C-stick (camera; the mouse does it too). C-stick up = first-person view.",
     {PAD_KEY_MOUSE_MIDDLE, SDL_SCANCODE_I, kNone}},
    {"KEY_CSTICK_DOWN", 0, nullptr, {SDL_SCANCODE_K, kNone}},
    {"KEY_CSTICK_LEFT", 0, nullptr, {SDL_SCANCODE_J, kNone}},
    {"KEY_CSTICK_RIGHT", 0, nullptr, {SDL_SCANCODE_L, kNone}},
};

struct Settings {
    bool keyboard = true;
    bool mouseCamera = true;
    float mouseSensitivity = 1.0f;
    bool mouseAim = true;
    float mouseAimSensitivity = 1.0f;
    bool invertMouseY = false;
    bool clickFires = true;
    bool keyPrompts = true;
    bool gyroAim = false;
    float gyroSensitivity = 1.0f;
};

struct Option {
    const char* key;
    const char* comment;
    const char* defaultValue;
};

// The non-key options, in the order they are written.
const Option kOptions[] = {
    {"KEYBOARD", "; 1 = keyboard and mouse play (alongside a controller; both work at any time).", "1"},
    {"MOUSE_CAMERA",
     "; Mouse: click in the window to capture it, Escape frees it.\n"
     "; mouse_camera: the captured mouse turns the camera.",
     "1"},
    {"MOUSE_SENSITIVITY", nullptr, "1.0"},
    {"MOUSE_AIM", "; mouse_aim: while aiming (first person, telescope, bow, hookshot...) the mouse moves the aim.",
     "1"},
    {"MOUSE_AIM_SENSITIVITY", nullptr, "1.0"},
    {"INVERT_MOUSE_Y", "; 1 = moving the mouse up looks down (camera and aiming).", "0"},
    {"CLICK_FIRES", "; While aiming, the left click uses the item you are aiming with (instead of B).", "1"},
    {"KEY_PROMPTS", "; 1 = while playing with the keyboard/mouse, the buttons on screen show your keys.", "1"},
    {"GYRO_AIM",
     "; Gyro aiming for controllers with a gyroscope (DualSense, DualShock 4, Switch Pro):\n"
     "; while aiming, tilting the controller moves the aim.",
     "0"},
    {"GYRO_SENSITIVITY", nullptr, "1.0"},
};

Settings g_set;
std::vector<s32> g_bind[ACT_COUNT];
std::set<std::string> g_seen;  // keys present in controls.ini

// ---- names ----

struct MouseName {
    const char* name;
    s32 code;
};
const MouseName kMouseNames[] = {
    {"MOUSE_LEFT", PAD_KEY_MOUSE_LEFT},     {"MOUSE_MIDDLE", PAD_KEY_MOUSE_MIDDLE},
    {"MOUSE_RIGHT", PAD_KEY_MOUSE_RIGHT},   {"MOUSE_X1", PAD_KEY_MOUSE_X1},
    {"MOUSE_X2", PAD_KEY_MOUSE_X2},
};

std::string upper(std::string s) {
    for (char& c : s) c = (char)std::toupper((unsigned char)c);
    return s;
}

std::string trim(const std::string& s) {
    size_t b = 0, e = s.size();
    while (b < e && std::isspace((unsigned char)s[b])) b++;
    while (e > b && std::isspace((unsigned char)s[e - 1])) e--;
    return s.substr(b, e - b);
}

// The label of a key on the current keyboard layout ("Z" for SDL_SCANCODE_W on AZERTY).
std::string input_name(s32 code) {
    for (const MouseName& m : kMouseNames) {
        if (m.code == code) return m.name;
    }
    if (code < 0) return "NONE";
    const SDL_Keycode key = SDL_GetKeyFromScancode((SDL_Scancode)code, SDL_KMOD_NONE, true);
    const char* name = key != SDLK_UNKNOWN ? SDL_GetKeyName(key) : "";
    if (name == nullptr || name[0] == '\0' || std::strchr(name, ',') != nullptr) {
        name = SDL_GetScancodeName((SDL_Scancode)code);
    }
    return name;
}

bool parse_input(const std::string& raw, s32* out) {
    const std::string name = trim(raw);
    const std::string up = upper(name);
    for (const MouseName& m : kMouseNames) {
        if (up == m.name) {
            *out = m.code;
            return true;
        }
    }
    // A label of the current layout first, then SDL's (US position) scancode names.
    std::string lookup = name;
    if (lookup.size() == 1) {
        lookup[0] = (char)std::tolower((unsigned char)lookup[0]);
    }
    const SDL_Keycode key = SDL_GetKeyFromName(lookup.c_str());
    if (key != SDLK_UNKNOWN) {
        const SDL_Scancode sc = SDL_GetScancodeFromKey(key, nullptr);
        if (sc != SDL_SCANCODE_UNKNOWN) {
            *out = sc;
            return true;
        }
    }
    const SDL_Scancode sc = SDL_GetScancodeFromName(name.c_str());
    if (sc != SDL_SCANCODE_UNKNOWN) {
        *out = sc;
        return true;
    }
    return false;
}

bool parse_bool(const std::string& v) {
    const std::string u = upper(trim(v));
    return u == "1" || u == "YES" || u == "ON" || u == "TRUE";
}

float parse_float(const std::string& v, float def, float lo, float hi) {
    char* end = nullptr;
    const float f = std::strtof(v.c_str(), &end);
    if (end == v.c_str() || !std::isfinite(f)) return def;
    return std::clamp(f, lo, hi);
}

// ---- runtime state ----

bool g_log = false;
bool g_initialized = false;
int g_keyLogCount = 0;
int g_lastPadErr = PAD_ERR_NONE;

bool g_aiming = false;
bool g_menuOpen = false;
bool g_keyboardLast = false;

// Mouse, accumulated by the event watch between two pc_kbm_apply calls.
float g_mouseDx = 0.0f;
float g_mouseDy = 0.0f;
float g_wheel = 0.0f;
bool g_captured = false;
bool g_autoCaptured = false;  // captured only for aiming (mouse_camera off)
bool g_wantCapture = false;
bool g_wantRelease = false;
SDL_MouseButtonFlags g_captureClick = 0;  // the click that captured the mouse (not a game input)

// What each mouse button means while it is held, decided when it was pressed.
enum MouseLatch { LATCH_NORMAL, LATCH_CONSUMED, LATCH_FIRE };
MouseLatch g_latch[8] = {};
bool g_prevDown[8] = {};

u16 g_lastItemButton = PAD_BUTTON_X;  // X/Y/Z: the item the player is aiming with
u16 g_prevButtons = 0;

float g_prevCamX = 0.0f;  // mouse speed last frame (smoothing)
float g_prevCamY = 0.0f;
int g_wheelFrames = 0;
float g_wheelDir = 0.0f;

bool g_aimValid = false;
float g_aimYaw = 0.0f;
float g_aimPitch = 0.0f;

bool g_gyroOn = false;
u64 g_lastTicks = 0;

// WWPC_KBM_TEST
struct TestEntry {
    s32 code;  // kNone for a mouse motion
    float dx, dy;
    u32 start, hold;
};
std::vector<TestEntry> g_test;
bool g_testActive = false;
u32 g_frame = 0;

void parse_test() {
    const char* env = std::getenv("WWPC_KBM_TEST");
    if (env == nullptr || env[0] == '\0') return;
    g_testActive = true;
    std::string all = env;
    size_t pos = 0;
    while (pos <= all.size()) {
        size_t comma = all.find(',', pos);
        if (comma == std::string::npos) comma = all.size();
        std::string item = all.substr(pos, comma - pos);
        pos = comma + 1;
        size_t at = item.find('@');
        if (at == std::string::npos) continue;
        TestEntry e{kNone, 0.0f, 0.0f, 0, 6};
        std::string name = item.substr(0, at);
        if (upper(name).rfind("MOVE:", 0) == 0) {
            std::sscanf(name.c_str() + 5, "%f:%f", &e.dx, &e.dy);
        } else if (!parse_input(name, &e.code)) {
            std::fprintf(stderr, "[pc] WWPC_KBM_TEST: unknown key '%s'\n", name.c_str());
            continue;
        }
        std::string when = item.substr(at + 1);
        e.start = (u32)std::strtoul(when.c_str(), nullptr, 10);
        size_t plus = when.find('+');
        if (plus != std::string::npos) e.hold = (u32)std::strtoul(when.c_str() + plus + 1, nullptr, 10);
        g_test.push_back(e);
    }
    std::fprintf(stderr, "[pc] WWPC_KBM_TEST: %zu entries\n", g_test.size());
}

bool test_pressed(s32 code) {
    for (const TestEntry& e : g_test) {
        if (e.code == code && g_frame >= e.start && g_frame < e.start + e.hold) return true;
    }
    return false;
}

SDL_Window* focus_window() {
    return SDL_GetKeyboardFocus();
}

void set_capture(bool on) {
    SDL_Window* win = on ? focus_window() : nullptr;
    if (on && win == nullptr) return;
    if (!on) {
        // Release on every window we may have captured.
        if (SDL_Window* w = SDL_GetKeyboardFocus()) SDL_SetWindowRelativeMouseMode(w, false);
        if (SDL_Window* w = SDL_GetMouseFocus()) SDL_SetWindowRelativeMouseMode(w, false);
    } else {
        SDL_SetWindowRelativeMouseMode(win, true);
    }
    if (g_captured != on && g_log) {
        std::fprintf(stderr, "[pc] input: mouse %s\n", on ? "captured" : "released");
    }
    g_captured = on;
    g_mouseDx = g_mouseDy = 0.0f;
    if (!on) g_autoCaptured = false;
}

bool SDLCALL event_watch(void*, SDL_Event* ev) {
    switch (ev->type) {
    case SDL_EVENT_MOUSE_MOTION:
        if (g_captured) {
            g_mouseDx += ev->motion.xrel;
            g_mouseDy += ev->motion.yrel;
        }
        break;
    case SDL_EVENT_MOUSE_WHEEL:
        if (g_captured) {
            g_wheel += ev->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -ev->wheel.y : ev->wheel.y;
        }
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        if (!g_captured && g_set.keyboard && g_set.mouseCamera) {
            g_wantCapture = true;
            g_captureClick |= SDL_BUTTON_MASK(ev->button.button);
        }
        break;
    case SDL_EVENT_KEY_DOWN:
        if (ev->key.scancode == SDL_SCANCODE_ESCAPE && !ev->key.repeat && g_captured) {
            g_wantRelease = true;
        }
        // The first key presses always go to the log: tells "the keyboard does nothing" reports apart
        // (no key event at all, window not focused, keyboard play off...).
        if (!ev->key.repeat && g_keyLogCount < 12) {
            g_keyLogCount++;
            std::fprintf(stderr, "[pc] key down: %s (window focused %d, keyboard play %d)\n",
                         input_name(ev->key.scancode).c_str(), SDL_GetKeyboardFocus() != nullptr ? 1 : 0,
                         g_set.keyboard ? 1 : 0);
        }
        break;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        if (g_captured) g_wantRelease = true;
        break;
    default:
        break;
    }
    return true;
}

// Raw GameCube stick value for a tilt of n (0..1), past PADClamp's dead zone (15 of 127).
s8 stick_raw(float n) {
    if (n == 0.0f) return 0;
    const float a = std::min(std::fabs(n), 1.0f);
    const int v = (int)std::lround(16.0f + a * 111.0f);
    return (s8)(n < 0.0f ? -v : v);
}

bool pressed_code(s32 code, const bool* keys, int numKeys, SDL_MouseButtonFlags mouse, bool mouseOk,
                  bool* isFire) {
    if (code == kNone) return false;
    if (g_testActive && test_pressed(code)) {
        if (code < 0 && isFire != nullptr) {
            const int b = -code - 1;
            if (b >= 0 && b < 8 && g_latch[b] == LATCH_FIRE) *isFire = true;
            if (b >= 0 && b < 8 && g_latch[b] != LATCH_NORMAL) return false;
        }
        return true;
    }
    if (code >= 0) {
        return code < numKeys && keys[code];
    }
    const int b = -code - 1;  // PAD_KEY_MOUSE_LEFT (-2) -> SDL_BUTTON_LEFT (1)
    if (!mouseOk || b < 1 || b >= 8 || !(mouse & SDL_BUTTON_MASK(b))) return false;
    if (g_latch[b] == LATCH_FIRE) {
        if (isFire != nullptr) *isFire = true;
        return false;
    }
    return g_latch[b] == LATCH_NORMAL;
}

void update_gyro(float dt, float* yaw, float* pitch) {
    const bool want = g_set.gyroAim && g_aiming;
    if (!want) {
        if (g_gyroOn) {
            PADSetSensorEnabled(PAD_CHAN0, PAD_SENSOR_GYRO, FALSE);
            g_gyroOn = false;
        }
        return;
    }
    if (!g_gyroOn) {
        if (!PADHasSensor(PAD_CHAN0, PAD_SENSOR_GYRO) || !PADSetSensorEnabled(PAD_CHAN0, PAD_SENSOR_GYRO, TRUE)) {
            return;
        }
        g_gyroOn = true;
        if (g_log) std::fprintf(stderr, "[pc] input: gyro on (%s)\n", PADGetName(PAD_CHAN0));
        return;  // the first reading comes next frame
    }
    f32 g[3] = {};
    if (!PADGetSensorData(PAD_CHAN0, PAD_SENSOR_GYRO, g, 3)) return;
    // rad/s; x = pitch (tilting the top up is > 0), y = yaw (turning left is > 0). Small dead band
    // against drift while holding still.
    constexpr float kDeadband = 0.015f;
    const float gx = std::fabs(g[0]) < kDeadband ? 0.0f : g[0];
    const float gy = std::fabs(g[1]) < kDeadband ? 0.0f : g[1];
    constexpr float kRadToDeg = 57.29578f;
    *yaw += gy * dt * kRadToDeg * g_set.gyroSensitivity;
    *pitch += -gx * dt * kRadToDeg * g_set.gyroSensitivity;
}

}  // namespace

void pc_kbm_reset() {
    g_set = Settings{};
    for (int i = 0; i < ACT_COUNT; i++) {
        g_bind[i].clear();
        for (s32 code : kActions[i].defaults) {
            if (code == kNone) break;
            g_bind[i].push_back(code);
        }
    }
    g_seen.clear();
}

bool pc_kbm_parse(const std::string& key, const std::string& value, int lineNo) {
    for (int i = 0; i < ACT_COUNT; i++) {
        if (key != kActions[i].key) continue;
        g_seen.insert(key);
        g_bind[i].clear();
        size_t pos = 0;
        while (pos <= value.size()) {
            size_t comma = value.find(',', pos);
            if (comma == std::string::npos) comma = value.size();
            const std::string item = trim(value.substr(pos, comma - pos));
            pos = comma + 1;
            if (item.empty() || upper(item) == "NONE") continue;
            s32 code;
            if (!parse_input(item, &code)) {
                std::fprintf(stderr, "[pc] controls.ini:%d: unknown key '%s'\n", lineNo, item.c_str());
                continue;
            }
            if (g_bind[i].size() < kMaxInputs) g_bind[i].push_back(code);
        }
        return true;
    }
    for (const Option& o : kOptions) {
        if (key != o.key) continue;
        g_seen.insert(key);
        if (key == "KEYBOARD") g_set.keyboard = parse_bool(value);
        else if (key == "MOUSE_CAMERA") g_set.mouseCamera = parse_bool(value);
        else if (key == "MOUSE_SENSITIVITY") g_set.mouseSensitivity = parse_float(value, 1.0f, 0.05f, 20.0f);
        else if (key == "MOUSE_AIM") g_set.mouseAim = parse_bool(value);
        else if (key == "MOUSE_AIM_SENSITIVITY") g_set.mouseAimSensitivity = parse_float(value, 1.0f, 0.05f, 20.0f);
        else if (key == "INVERT_MOUSE_Y") g_set.invertMouseY = parse_bool(value);
        else if (key == "CLICK_FIRES") g_set.clickFires = parse_bool(value);
        else if (key == "KEY_PROMPTS") g_set.keyPrompts = parse_bool(value);
        else if (key == "GYRO_AIM") g_set.gyroAim = parse_bool(value);
        else if (key == "GYRO_SENSITIVITY") g_set.gyroSensitivity = parse_float(value, 1.0f, 0.05f, 20.0f);
        return true;
    }
    return false;
}

std::string pc_kbm_ini_text(bool onlyMissing) {
    std::string out;
    auto lower = [](std::string s) {
        for (char& c : s) c = (char)std::tolower((unsigned char)c);
        return s;
    };
    const bool azerty = SDL_GetKeyFromScancode(SDL_SCANCODE_Q, SDL_KMOD_NONE, false) == SDLK_A;
    if (!onlyMissing || g_seen.empty()) {
        out += "\n; ---- Keyboard and mouse ----\n";
        out += "; Keys are named by their label on your keyboard";
        out += azerty ? " (written for this AZERTY keyboard: Z Q S D to move).\n" : ".\n";
        out += "; Several keys for one input: separate them with commas. Mouse buttons: MOUSE_LEFT\n";
        out += "; MOUSE_RIGHT MOUSE_MIDDLE MOUSE_X1 MOUSE_X2. NONE = unbound.\n";
        out += "; Names: letters, digits, Space, Return, Tab, Escape, Backspace, Left Shift,\n";
        out += ";   Right Shift, Left Ctrl, Right Ctrl, Up, Down, Left, Right, F1..F12, Keypad 0...\n";
    } else {
        out += "\n; ---- Added by a newer version of the game ----\n";
    }
    for (const Option& o : kOptions) {
        if (onlyMissing && g_seen.count(o.key)) continue;
        if (o.comment != nullptr) out += std::string(o.comment) + "\n";
        out += lower(o.key) + " = " + o.defaultValue + "\n";
    }
    for (int i = 0; i < ACT_COUNT; i++) {
        const ActionDef& a = kActions[i];
        if (onlyMissing && g_seen.count(a.key)) continue;
        if (a.comment != nullptr) out += std::string(a.comment) + "\n";
        out += lower(a.key) + " = " + pc_kbm_default_keys(a.key) + "\n";
    }
    return out;
}

std::string pc_kbm_default_keys(const std::string& key) {
    const std::string up = upper(key);
    for (const ActionDef& a : kActions) {
        if (up != a.key) continue;
        std::string line;
        for (s32 code : a.defaults) {
            if (code == kNone) break;
            line += (line.empty() ? "" : ", ") + input_name(code);
        }
        return line.empty() ? "NONE" : line;
    }
    return "NONE";
}

std::string pc_kbm_input_name(s32 code) {
    return input_name(code);
}

std::string pc_kbm_first_key(const std::string& key) {
    const std::string up = upper(key);
    for (int i = 0; i < ACT_COUNT; i++) {
        if (up == kActions[i].key) return g_bind[i].empty() ? std::string() : input_name(g_bind[i][0]);
    }
    return std::string();
}

void pc_kbm_init() {
    if (g_initialized) return;
    g_initialized = true;
    g_log = std::getenv("WWPC_LOG_INPUT") != nullptr;
    SDL_AddEventWatch(event_watch, nullptr);
    parse_test();
    const bool azerty = SDL_GetKeyFromScancode(SDL_SCANCODE_Q, SDL_KMOD_NONE, false) == SDLK_A;
    std::fprintf(stderr, "[pc] keyboard layout: %s (move with %s %s %s %s)\n", azerty ? "AZERTY" : "other",
                 input_name(SDL_SCANCODE_W).c_str(), input_name(SDL_SCANCODE_A).c_str(),
                 input_name(SDL_SCANCODE_S).c_str(), input_name(SDL_SCANCODE_D).c_str());
}

void pc_input_set_game_state(bool aiming, bool menuOpen) {
    g_aiming = aiming;
    g_menuOpen = menuOpen;
}

bool pc_input_take_aim_delta(float* yaw, float* pitch) {
    *yaw = *pitch = 0.0f;
    if (!g_aimValid) return false;
    *yaw = g_aimYaw;
    *pitch = g_aimPitch;
    g_aimValid = false;
    if (g_log) std::fprintf(stderr, "[pc] input: aim applied yaw %.2f pitch %.2f deg\n", *yaw, *pitch);
    return true;
}

bool pc_input_keyboard_last() {
    return g_keyboardLast && g_set.keyboard;
}

bool pc_input_key_prompts() {
    return g_keyboardLast && g_set.keyboard && g_set.keyPrompts;
}

void pc_input_controller_used() {
    if (g_keyboardLast && g_log) std::fprintf(stderr, "[pc] input: controller in use\n");
    g_keyboardLast = false;
}

void pc_kbm_apply(PADStatus* pads) {
    g_frame++;
    g_aimValid = false;
    PADStatus& pad = pads[0];

    const u64 now = SDL_GetTicksNS();
    float dt = g_lastTicks != 0 ? (float)(now - g_lastTicks) * 1e-9f : 1.0f / 30.0f;
    dt = std::clamp(dt, 1.0f / 240.0f, 1.0f / 10.0f);
    g_lastTicks = now;

    // The settings menu is open (or just closed, buttons still held): the mouse is free and
    // nothing reaches the game. Clicks in the menu don't capture the mouse.
    if (pc_settings_menu_blocks_input()) {
        if (g_captured) set_capture(false);
        g_wantCapture = g_wantRelease = false;
        g_captureClick = 0;
        g_mouseDx = g_mouseDy = g_wheel = 0.0f;
        g_prevButtons = 0;
        return;
    }

    float aimYaw = 0.0f, aimPitch = 0.0f;
    update_gyro(dt, &aimYaw, &aimPitch);

    if (!g_set.keyboard || !g_initialized) {
        if (g_captured) set_capture(false);
        g_wantCapture = g_wantRelease = false;
        g_captureClick = 0;
        if (aimYaw != 0.0f || aimPitch != 0.0f) {
            g_aimYaw = aimYaw;
            g_aimPitch = aimPitch;
            g_aimValid = true;
        }
        g_prevButtons = pad.button;
        return;
    }

    // Controller activity (before the keyboard is merged in), for "last used".
    const bool padActive = pad.err == PAD_ERR_NONE &&
                           (pad.button != 0 || std::abs(pad.stickX) > 40 || std::abs(pad.stickY) > 40 ||
                            std::abs(pad.substickX) > 40 || std::abs(pad.substickY) > 40 ||
                            pad.triggerLeft > 80 || pad.triggerRight > 80);

    // Mouse capture.
    SDL_Window* win = focus_window();
    if (win == nullptr && g_captured) g_wantRelease = true;
    if (g_wantRelease) {
        set_capture(false);
        g_wantRelease = false;
        g_wantCapture = false;
    }
    if (g_wantCapture && win != nullptr) {
        set_capture(true);
        // The capturing click isn't a game input until released.
        for (int b = 1; b < 8; b++) {
            if (g_captureClick & SDL_BUTTON_MASK(b)) {
                g_latch[b] = LATCH_CONSUMED;
                g_prevDown[b] = true;
            }
        }
    }
    g_wantCapture = false;
    g_captureClick = 0;
    // mouse_camera off but mouse_aim on: capture only while aiming, if the keyboard/mouse is in use.
    if (!g_set.mouseCamera && g_set.mouseAim && win != nullptr) {
        if (g_aiming && !g_captured && g_keyboardLast) {
            set_capture(true);
            g_autoCaptured = true;
        } else if (!g_aiming && g_captured && g_autoCaptured) {
            set_capture(false);
        }
    }
    if (g_captured && !g_set.mouseCamera && !g_autoCaptured) set_capture(false);

    float mdx = g_mouseDx, mdy = g_mouseDy, wheel = g_wheel;
    g_mouseDx = g_mouseDy = g_wheel = 0.0f;
    bool captured = g_captured;
    if (g_testActive) {
        for (const TestEntry& e : g_test) {
            if (e.code == kNone && g_frame >= e.start && g_frame < e.start + e.hold) {
                mdx += e.dx;
                mdy += e.dy;
                captured = true;
            }
        }
    }

    int numKeys = 0;
    const bool* keys = SDL_GetKeyboardState(&numKeys);
    if (win == nullptr && !g_testActive) numKeys = 0;  // unfocused: no keyboard
    float mx = 0.0f, my = 0.0f;
    const SDL_MouseButtonFlags mouse = SDL_GetMouseState(&mx, &my);
    // Mouse buttons are game inputs while captured, or (mouse camera off) over the focused window.
    const bool mouseOk = captured || (!g_set.mouseCamera && win != nullptr && SDL_GetMouseFocus() == win);

    // Latch what each mouse button means for as long as it is held.
    for (int b = 1; b < 8; b++) {
        const bool down = (mouseOk && (mouse & SDL_BUTTON_MASK(b))) || (g_testActive && test_pressed(-b - 1));
        if (down && !g_prevDown[b]) {
            g_latch[b] = (b == SDL_BUTTON_LEFT && g_aiming && g_set.clickFires) ? LATCH_FIRE : LATCH_NORMAL;
        } else if (!down) {
            g_latch[b] = LATCH_NORMAL;
        }
        g_prevDown[b] = down;
    }

    const bool alt = numKeys > SDL_SCANCODE_RALT && (keys[SDL_SCANCODE_LALT] || keys[SDL_SCANCODE_RALT]);
    bool on[ACT_COUNT] = {};
    bool fire = false;
    for (int i = 0; i < ACT_COUNT; i++) {
        for (s32 code : g_bind[i]) {
            if (code == SDL_SCANCODE_RETURN && alt) continue;  // Alt+Enter = fullscreen
            if (pressed_code(code, keys, numKeys, mouse, mouseOk, &fire)) on[i] = true;
        }
    }

    u16 buttons = 0;
    for (int i = 0; i < ACT_COUNT; i++) {
        if (on[i]) buttons |= kActions[i].padButton;
    }
    if (fire) buttons |= g_lastItemButton;

    // Main stick.
    const float kx = (on[ACT_STICK_RIGHT] ? 1.0f : 0.0f) - (on[ACT_STICK_LEFT] ? 1.0f : 0.0f);
    const float ky = (on[ACT_STICK_UP] ? 1.0f : 0.0f) - (on[ACT_STICK_DOWN] ? 1.0f : 0.0f);
    const float tilt = on[ACT_WALK] ? 0.45f : 1.0f;
    s8 sx = stick_raw(kx * tilt), sy = stick_raw(ky * tilt);

    // C-stick: keys, the mouse (camera), and the wheel while aiming (telescope / picto box zoom).
    float cx = (on[ACT_CSTICK_RIGHT] ? 1.0f : 0.0f) - (on[ACT_CSTICK_LEFT] ? 1.0f : 0.0f);
    float cy = (on[ACT_CSTICK_UP] ? 1.0f : 0.0f) - (on[ACT_CSTICK_DOWN] ? 1.0f : 0.0f);
    const float invY = g_set.invertMouseY ? -1.0f : 1.0f;
    if (captured && g_set.mouseCamera && !g_aiming && !g_menuOpen) {
        // Mouse speed (pixels per second) to tilt: ~900 px/s turns as fast as the full C-stick.
        float vx = mdx / dt, vy = -mdy / dt * invY;
        const float avx = 0.5f * (vx + g_prevCamX), avy = 0.5f * (vy + g_prevCamY);
        g_prevCamX = vx;
        g_prevCamY = vy;
        float nx = std::clamp(avx * g_set.mouseSensitivity / 900.0f, -1.0f, 1.0f);
        float ny = std::clamp(avy * g_set.mouseSensitivity / 900.0f, -1.0f, 1.0f);
        if (std::fabs(nx) < 0.02f) nx = 0.0f;
        if (std::fabs(ny) < 0.02f) ny = 0.0f;
        // C-stick up past 0.95 switches to first person (dCamera_c, mCstick.m04): keep the mouse
        // below it; first person is on its own key (key_cstick_up).
        ny = std::min(ny, 0.85f);
        if (std::fabs(nx) > std::fabs(cx)) cx = nx;
        if (cy == 0.0f) cy = ny;
    } else {
        g_prevCamX = g_prevCamY = 0.0f;
    }
    if (g_aiming && wheel != 0.0f) {
        g_wheelDir = wheel > 0.0f ? 1.0f : -1.0f;
        g_wheelFrames = 4;
    }
    if (g_wheelFrames > 0) {
        g_wheelFrames--;
        if (g_aiming && cy == 0.0f) cy = 0.6f * g_wheelDir;  // (C-stick down past 0.74 leaves first person)
    }
    s8 csx = stick_raw(cx), csy = stick_raw(cy);

    // Mouse aiming: the aim angles move with the mouse (0.143 degrees per pixel at sensitivity 1).
    if (captured && g_set.mouseAim && g_aiming) {
        constexpr float kDegPerPixel = 0.1432f;
        aimYaw += -mdx * kDegPerPixel * g_set.mouseAimSensitivity;
        aimPitch += mdy * kDegPerPixel * g_set.mouseAimSensitivity * invY;
    }
    if (aimYaw != 0.0f || aimPitch != 0.0f) {
        g_aimYaw = aimYaw;
        g_aimPitch = aimPitch;
        g_aimValid = true;
    }

    const bool kbActive = buttons != 0 || sx != 0 || sy != 0 || csx != 0 || csy != 0 ||
                          (captured && (mdx != 0.0f || mdy != 0.0f));
    if (kbActive && !g_keyboardLast) {
        g_keyboardLast = true;
        if (g_log) std::fprintf(stderr, "[pc] input: keyboard/mouse in use\n");
    } else if (padActive && !kbActive && g_keyboardLast) {
        g_keyboardLast = false;
        if (g_log) std::fprintf(stderr, "[pc] input: controller in use\n");
    }

    // Merge into port 1.
    if (pad.err == PAD_ERR_NO_CONTROLLER) {
        std::memset(&pad, 0, sizeof(pad));
        pad.err = PAD_ERR_NONE;
    }
    if (pad.err != PAD_ERR_NONE && pad.err != g_lastPadErr && kbActive) {
        std::fprintf(stderr, "[pc] input: keyboard ignored, controller port 1 reports error %d\n", pad.err);
    }
    g_lastPadErr = pad.err;
    if (pad.err == PAD_ERR_NONE) {
        pad.button |= buttons;
        if (buttons & PAD_TRIGGER_L) pad.triggerLeft = 255;
        if (buttons & PAD_TRIGGER_R) pad.triggerRight = 255;
        if (sx * sx + sy * sy > pad.stickX * pad.stickX + pad.stickY * pad.stickY) {
            pad.stickX = sx;
            pad.stickY = sy;
        }
        if (csx * csx + csy * csy > pad.substickX * pad.substickX + pad.substickY * pad.substickY) {
            pad.substickX = csx;
            pad.substickY = csy;
        }
    }

    // The item button the player aims with: the last of X/Y/Z pressed before aiming.
    const u16 pressedNow = pad.button & ~g_prevButtons;
    if (!g_aiming) {
        if (pressedNow & PAD_BUTTON_X) g_lastItemButton = PAD_BUTTON_X;
        else if (pressedNow & PAD_BUTTON_Y) g_lastItemButton = PAD_BUTTON_Y;
        else if (pressedNow & PAD_TRIGGER_Z) g_lastItemButton = PAD_TRIGGER_Z;
    }
    g_prevButtons = pad.button;

    if (g_log && (buttons != 0 || sx != 0 || sy != 0 || csx != 0 || csy != 0 || g_aimValid)) {
        std::fprintf(stderr,
                     "[pc] input f%u: buttons %04x stick %d,%d cstick %d,%d aim %.2f,%.2f%s%s captured %d\n",
                     g_frame, buttons, sx, sy, csx, csy, g_aimYaw * g_aimValid, g_aimPitch * g_aimValid,
                     g_aiming ? " AIMING" : "", fire ? " FIRE" : "", captured ? 1 : 0);
    }
}
