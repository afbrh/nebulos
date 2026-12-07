// Scripted controller input for testing the PC port without a person at the controller.
//
// WWPC_INPUT is a comma-separated list of BUTTON@FRAME[+HOLD] entries for controller port 1, e.g.
//   WWPC_INPUT=A@300,START@600+10,SDOWN@900+30
// Buttons: A B X Y Z L R START UP DOWN LEFT RIGHT (d-pad), SUP SDOWN SLEFT SRIGHT (main stick) and
// CUP CDOWN CLEFT CRIGHT (C-stick).
// HOLD defaults to 6 frames. Frames count JUTGamePad::read() calls (one per game frame).
// WWPC_EXIT_FRAME=N exits the process cleanly at frame N.
// WWPC_LOG_FRAMES=N prints the frame number every N frames (to line up screenshots).
// WWPC_SLOWMO=FRAME:MS slows the game down from frame FRAME on, MS more milliseconds per frame (to
// screenshot a short effect frame by frame).
#include "pc/input_script.h"
#include "pc/crash_handler.h"
#include "pc/controls.h"
#include "pc/settings_menu.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
#include <string>
#include <thread>
#include <vector>

namespace {
struct ScriptEntry {
    u16 buttons;
    s8 stickX;
    s8 stickY;
    s8 cstickX = 0;
    s8 cstickY = 0;
    u32 start;
    u32 hold;
};

std::vector<ScriptEntry> s_script;
bool s_parsed = false;
u32 s_frame = 0;
u32 s_exitFrame = 0;
u32 s_logEvery = 0;
u32 s_slowFrom = 0;
u32 s_slowMs = 0;

bool parse_button(const std::string& name, ScriptEntry& e) {
    static const struct {
        const char* name;
        u16 buttons;
        s8 x, y;
        s8 cx, cy;  // C-stick
    } kNames[] = {
        {"A", PAD_BUTTON_A, 0, 0},         {"B", PAD_BUTTON_B, 0, 0},
        {"X", PAD_BUTTON_X, 0, 0},         {"Y", PAD_BUTTON_Y, 0, 0},
        {"Z", PAD_TRIGGER_Z, 0, 0},        {"L", PAD_TRIGGER_L, 0, 0},
        {"R", PAD_TRIGGER_R, 0, 0},        {"START", PAD_BUTTON_START, 0, 0},
        {"UP", PAD_BUTTON_UP, 0, 0},       {"DOWN", PAD_BUTTON_DOWN, 0, 0},
        {"LEFT", PAD_BUTTON_LEFT, 0, 0},   {"RIGHT", PAD_BUTTON_RIGHT, 0, 0},
        {"SUP", 0, 0, 100},                {"SDOWN", 0, 0, -100},
        {"SLEFT", 0, -100, 0},             {"SRIGHT", 0, 100, 0},
        {"CUP", 0, 0, 0, 0, 100},          {"CDOWN", 0, 0, 0, 0, -100},
        {"CLEFT", 0, 0, 0, -100, 0},       {"CRIGHT", 0, 0, 0, 100, 0},
    };
    for (const auto& n : kNames) {
        if (name == n.name) {
            e.buttons = n.buttons;
            e.stickX = n.x;
            e.stickY = n.y;
            e.cstickX = n.cx;
            e.cstickY = n.cy;
            return true;
        }
    }
    return false;
}

void parse() {
    s_parsed = true;
    if (const char* exitFrame = std::getenv("WWPC_EXIT_FRAME")) {
        s_exitFrame = (u32)std::strtoul(exitFrame, nullptr, 10);
    }
    if (const char* logEvery = std::getenv("WWPC_LOG_FRAMES")) {
        s_logEvery = (u32)std::strtoul(logEvery, nullptr, 10);
    }
    if (const char* slow = std::getenv("WWPC_SLOWMO")) {
        char* end = nullptr;
        s_slowFrom = (u32)std::strtoul(slow, &end, 10);
        s_slowMs = end != nullptr && *end == ':' ? (u32)std::strtoul(end + 1, nullptr, 10) : 0;
    }
    const char* env = std::getenv("WWPC_INPUT");
    if (env == nullptr) {
        return;
    }
    std::string spec(env);
    size_t pos = 0;
    while (pos <= spec.size()) {
        size_t comma = spec.find(',', pos);
        std::string item = spec.substr(pos, comma == std::string::npos ? std::string::npos : comma - pos);
        pos = comma == std::string::npos ? spec.size() + 1 : comma + 1;
        size_t at = item.find('@');
        if (at == std::string::npos) {
            continue;
        }
        ScriptEntry e{};
        if (!parse_button(item.substr(0, at), e)) {
            std::fprintf(stderr, "[pc] WWPC_INPUT: unknown button '%s'\n", item.substr(0, at).c_str());
            continue;
        }
        std::string when = item.substr(at + 1);
        size_t plus = when.find('+');
        e.start = (u32)std::strtoul(when.c_str(), nullptr, 10);
        e.hold = plus == std::string::npos ? 6 : (u32)std::strtoul(when.c_str() + plus + 1, nullptr, 10);
        s_script.push_back(e);
    }
}
}  // namespace

void pc_apply_input_script(PADStatus* pads) {
    pc_kbm_apply(pads);  // keyboard and mouse (pc/src/input/keyboard_mouse.cpp)
    pc_settings_menu_filter_pads(pads);  // settings menu open: neutral pads
    if (!s_parsed) {
        parse();
    }
    s_frame++;
    pc_watchdog_tick();
    if (s_frame == 120 && std::getenv("WWPC_LOG_CONTROLS") != nullptr) {
        pc_controls_log();
    }
    if (s_logEvery != 0 && s_frame % s_logEvery == 0) {
        std::fprintf(stderr, "[pc] frame %u\n", s_frame);
    }
    if (s_slowMs != 0 && s_frame >= s_slowFrom) {
        std::this_thread::sleep_for(std::chrono::milliseconds(s_slowMs));
    }
    if (s_exitFrame != 0 && s_frame >= s_exitFrame) {
        std::fprintf(stderr, "[pc] WWPC_EXIT_FRAME reached (%u)\n", s_frame);
        std::fflush(stderr);
        std::_Exit(0);
    }
    if (s_script.empty()) {
        return;
    }
    PADStatus& pad = pads[0];
    bool any = false;
    for (const ScriptEntry& e : s_script) {
        if (s_frame >= e.start && s_frame < e.start + e.hold) {
            pad.button |= e.buttons;
            // L/R: the game reads the analog triggers too (R "lock", menu page switch).
            if (e.buttons & PAD_TRIGGER_L) pad.triggerLeft = 255;
            if (e.buttons & PAD_TRIGGER_R) pad.triggerRight = 255;
            if (e.stickX != 0) pad.stickX = e.stickX;
            if (e.cstickX != 0) pad.substickX = e.cstickX;
            if (e.cstickY != 0) pad.substickY = e.cstickY;
            if (e.stickY != 0) pad.stickY = e.stickY;
            any = true;
        }
    }
    if (any) {
        pad.err = PAD_ERR_NONE;
        pc_input_controller_used();  // (scripted input stands for a controller: button prompts)
    }
}
