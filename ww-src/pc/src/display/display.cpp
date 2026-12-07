// PC display settings: display.ini and the fullscreen keys (see pc/include/pc/display.h).
#include "pc/display.h"
#include "pc/hd_effects.h"
#include "pc/widescreen.h"
#include "m_Do/m_Do_machine.h"

#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_stdinc.h>
#include <dolphin/gx/GXAurora.h>
#include <dolphin/vi.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace {

struct Settings {
    bool fullscreen = false;
    int windowWidth = 1280;
    int windowHeight = 960;
    int msaa = 4;
    int anisotropy = 16;
    bool alphaToCoverage = true;
    bool textureMipmaps = true;
    bool vsync = true;
    bool widescreen = true;
    bool skipLogos = true;
    bool ambientOcclusion = true;
    float aoIntensity = 0.6f;
    float aoRadius = 100.0f;
    int aoQuality = 2;
    bool bloom = true;
    float bloomIntensity = 0.25f;
    float bloomThreshold = 0.8f;
    bool colorGrading = true;
    float vibrance = 0.15f;
    float contrast = 0.1f;
    bool dynamicShadows = true;
    int shadowQuality = 2;
    float shadowStrength = 0.4f;
    bool contactShadows = false;
    bool shadowsIndoors = false;
    bool gameShadows = false;
    bool sunRays = true;
    float sunRaysIntensity = 1.0f;
    bool lightHalos = true;
    float lightHalosIntensity = 1.0f;
    bool fxaa = true;
    bool sharpen = true;
    float sharpness = 0.35f;
    bool depthOfField = true;
    float dofStrength = 1.0f;
    bool distanceHaze = true;
    float hazeStrength = 1.0f;
    bool seaGlint = true;
    bool dynamicLights = true;
    float dynamicLightsIntensity = 1.0f;
    bool indirectLight = true;
    float indirectLightIntensity = 0.6f;
    bool waterReflections = true;
    float waterReflectionsStrength = 0.4f;
    bool sandDetail = true;
    float sandDetailStrength = 1.0f;
    bool shoreFoam = true;
    bool rockDetail = true;
    float particleDensity = 2.0f;
    float effectsDensity = 2.0f;
    bool arrowEffects = true;
    bool spinEffects = true;
    float renderScale = 1.0f;
};

Settings g_settings;
std::string g_path;
AuroraWindowSize g_lastSize{};  // the last size given to pc_display_set_size
float g_wideFactor = 1.0f;  // see pc/widescreen.h

std::string trim(const std::string& s) {
    size_t b = s.find_first_not_of(" \t\r\n");
    size_t e = s.find_last_not_of(" \t\r\n");
    return b == std::string::npos ? std::string() : s.substr(b, e - b + 1);
}

std::string lower(std::string s) {
    for (char& c : s) {
        c = (char)std::tolower((unsigned char)c);
    }
    return s;
}

bool parse_bool(const std::string& v) {
    return v == "1" || v == "on" || v == "yes" || v == "true";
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
            std::fprintf(stderr, "[pc] display.ini:%d: expected 'key = value'\n", lineNo);
            continue;
        }
        std::string key = lower(trim(s.substr(0, eq)));
        std::string value = lower(trim(s.substr(eq + 1)));
        int n = std::atoi(value.c_str());
        float x = (float)std::atof(value.c_str());
        if (key == "fullscreen") {
            g_settings.fullscreen = parse_bool(value);
        } else if (key == "window_width" && n >= 320) {
            g_settings.windowWidth = n;
        } else if (key == "window_height" && n >= 240) {
            g_settings.windowHeight = n;
        } else if (key == "msaa" && (n == 1 || n == 2 || n == 4 || n == 8)) {
            g_settings.msaa = n;
        } else if (key == "alpha_to_coverage") {
            g_settings.alphaToCoverage = parse_bool(value);
        } else if (key == "texture_mipmaps") {
            g_settings.textureMipmaps = parse_bool(value);
        } else if (key == "anisotropy" && n >= 1 && n <= 16) {
            g_settings.anisotropy = n;
        } else if (key == "vsync") {
            g_settings.vsync = parse_bool(value);
        } else if (key == "widescreen") {
            g_settings.widescreen = parse_bool(value);
        } else if (key == "skip_logos") {
            g_settings.skipLogos = parse_bool(value);
        } else if (key == "ambient_occlusion") {
            g_settings.ambientOcclusion = parse_bool(value);
        } else if (key == "ao_intensity" && x >= 0.0f && x <= 1.0f) {
            g_settings.aoIntensity = x;
        } else if (key == "ao_radius" && x >= 10.0f && x <= 1000.0f) {
            g_settings.aoRadius = x;
        } else if (key == "ao_quality" && value.size() == 1 && value[0] >= '0' && value[0] <= '3') {
            g_settings.aoQuality = n;
        } else if (key == "bloom") {
            g_settings.bloom = parse_bool(value);
        } else if (key == "bloom_intensity" && x >= 0.0f && x <= 2.0f) {
            g_settings.bloomIntensity = x;
        } else if (key == "bloom_threshold" && x >= 0.0f && x <= 0.95f) {
            g_settings.bloomThreshold = x;
        } else if (key == "color_grading") {
            g_settings.colorGrading = parse_bool(value);
        } else if (key == "vibrance" && x >= -1.0f && x <= 1.0f) {
            g_settings.vibrance = x;
        } else if (key == "contrast" && x >= -1.0f && x <= 1.0f) {
            g_settings.contrast = x;
        } else if (key == "dynamic_shadows") {
            g_settings.dynamicShadows = parse_bool(value);
        } else if (key == "shadow_quality" && value.size() == 1 && value[0] >= '0' && value[0] <= '3') {
            g_settings.shadowQuality = n;
        } else if (key == "shadow_strength" && x >= 0.0f && x <= 1.0f) {
            g_settings.shadowStrength = x;
        } else if (key == "contact_shadows") {
            g_settings.contactShadows = parse_bool(value);
        } else if (key == "shadows_indoors") {
            g_settings.shadowsIndoors = parse_bool(value);
        } else if (key == "game_shadows") {
            g_settings.gameShadows = parse_bool(value);
        } else if (key == "sun_rays") {
            g_settings.sunRays = parse_bool(value);
        } else if (key == "sun_rays_intensity" && x >= 0.0f && x <= 2.0f) {
            g_settings.sunRaysIntensity = x;
        } else if (key == "light_halos") {
            g_settings.lightHalos = parse_bool(value);
        } else if (key == "light_halos_intensity" && x >= 0.0f && x <= 2.0f) {
            g_settings.lightHalosIntensity = x;
        } else if (key == "fxaa") {
            g_settings.fxaa = parse_bool(value);
        } else if (key == "sharpen") {
            g_settings.sharpen = parse_bool(value);
        } else if (key == "sharpness" && x >= 0.0f && x <= 1.0f) {
            g_settings.sharpness = x;
        } else if (key == "depth_of_field") {
            g_settings.depthOfField = parse_bool(value);
        } else if (key == "dof_strength" && x >= 0.0f && x <= 2.0f) {
            g_settings.dofStrength = x;
        } else if (key == "distance_haze") {
            g_settings.distanceHaze = parse_bool(value);
        } else if (key == "haze_strength" && x >= 0.0f && x <= 2.0f) {
            g_settings.hazeStrength = x;
        } else if (key == "sea_glint") {
            g_settings.seaGlint = parse_bool(value);
        } else if (key == "dynamic_lights") {
            g_settings.dynamicLights = parse_bool(value);
        } else if (key == "dynamic_lights_intensity" && x >= 0.0f && x <= 2.0f) {
            g_settings.dynamicLightsIntensity = x;
        } else if (key == "indirect_light") {
            g_settings.indirectLight = parse_bool(value);
        } else if (key == "indirect_light_intensity" && x >= 0.0f && x <= 2.0f) {
            g_settings.indirectLightIntensity = x;
        } else if (key == "reflections" || key == "reflections_strength") {
            // (Floor reflections, removed: hard floors are matte.)
        } else if (key == "water_reflections") {
            g_settings.waterReflections = parse_bool(value);
        } else if (key == "water_reflections_strength" && x >= 0.0f && x <= 1.0f) {
            g_settings.waterReflectionsStrength = x;
        } else if (key == "sand_detail") {
            g_settings.sandDetail = parse_bool(value);
        } else if (key == "sand_detail_strength" && x >= 0.0f && x <= 2.0f) {
            g_settings.sandDetailStrength = x;
        } else if (key == "shore_foam") {
            g_settings.shoreFoam = parse_bool(value);
        } else if (key == "rock_detail") {
            g_settings.rockDetail = parse_bool(value);
        } else if (key == "particle_density" && x >= 1.0f && x <= 3.0f) {
            g_settings.particleDensity = x;
        } else if (key == "effects_density" && x >= 1.0f && x <= 3.0f) {
            g_settings.effectsDensity = x;
        } else if (key == "arrow_effects") {
            g_settings.arrowEffects = parse_bool(value);
        } else if (key == "spin_effects") {
            g_settings.spinEffects = parse_bool(value);
        } else if (key == "render_scale" && x >= 1.0f && x <= 2.0f) {
            g_settings.renderScale = x;
        } else {
            std::fprintf(stderr, "[pc] display.ini:%d: unknown or invalid setting '%s'\n", lineNo, s.c_str());
        }
    }
}

void save() {
    if (g_path.empty()) {
        return;
    }
    FILE* f = std::fopen(g_path.c_str(), "w");
    if (f == nullptr) {
        return;
    }
    std::fprintf(f,
                 "; The Wind Waker (PC) display settings.\n"
                 "; In game: F11 or Alt+Enter toggles fullscreen, Escape leaves it.\n"
                 "\n"
                 "; 1 = start in fullscreen (borderless, at the desktop resolution).\n"
                 "fullscreen = %d\n"
                 "\n"
                 "; Window size when not fullscreen. The game renders at the window's resolution.\n"
                 "window_width = %d\n"
                 "window_height = %d\n"
                 "\n"
                 "; Anti-aliasing samples: 1 (off), 2, 4 or 8.\n"
                 "msaa = %d\n"
                 "; 1 = also smooth the edges of cut-out textures (foliage, sea foam, fences) with MSAA.\n"
                 "alpha_to_coverage = %d\n"
                 "\n"
                 "; Anisotropic texture filtering: 1 (off) to 16.\n"
                 "anisotropy = %d\n"
                 "; 1 = smooth distant textures the game has no mipmaps for (sea foam, ground: no shimmering).\n"
                 "texture_mipmaps = %d\n"
                 "\n"
                 "; 1 = synchronize with the display's refresh (no tearing).\n"
                 "vsync = %d\n"
                 "\n"
                 "; 1 = use the whole width of wide screens (16:9...), 0 = original 4:3 picture.\n"
                 "widescreen = %d\n"
                 "\n"
                 "; 1 = start on the title screen directly (no Nintendo / Dolby logos, 60 Hz chosen).\n"
                 "skip_logos = %d\n"
                 "\n"
                 "; Real-time shadows from the sun and the moon, on top of the game's own shadows.\n"
                 "dynamic_shadows = %d\n"
                 "; Shadow sharpness: 0 (low) to 3 (ultra).\n"
                 "shadow_quality = %d\n"
                 "; How dark the shadows are: 0 to 1.\n"
                 "shadow_strength = %.2f\n"
                 "; 1 = also small contact shadows where objects touch the ground.\n"
                 "contact_shadows = %d\n"
                 "; 1 = also shadows inside houses and dungeons (from the room's light).\n"
                 "shadows_indoors = %d\n"
                 "; 1 = keep the game's own character shadows under the dynamic ones.\n"
                 "game_shadows = %d\n",
                 g_settings.fullscreen ? 1 : 0, g_settings.windowWidth, g_settings.windowHeight, g_settings.msaa,
                 g_settings.alphaToCoverage ? 1 : 0, g_settings.anisotropy,
                 g_settings.textureMipmaps ? 1 : 0, g_settings.vsync ? 1 : 0, g_settings.widescreen ? 1 : 0,
                 g_settings.skipLogos ? 1 : 0, g_settings.dynamicShadows ? 1 : 0, g_settings.shadowQuality,
                 g_settings.shadowStrength, g_settings.contactShadows ? 1 : 0, g_settings.shadowsIndoors ? 1 : 0,
                 g_settings.gameShadows ? 1 : 0);
    // The other "HD look" effects (every key parse_ini knows is written, so that saving, e.g. from
    // the F11 key or the settings menu, keeps the player's values).
    std::fprintf(f,
                 "\n"
                 "; Ambient occlusion: soft darkening in corners and where objects meet.\n"
                 "ambient_occlusion = %d\n"
                 "; Strength: 0 to 1.\n"
                 "ao_intensity = %.2f\n"
                 "; Radius in world units (10 to 1000).\n"
                 "ao_radius = %.0f\n"
                 "; Quality: 0 (low, half resolution) to 3 (ultra).\n"
                 "ao_quality = %d\n"
                 "\n"
                 "; Bloom: soft glow around bright areas.\n"
                 "bloom = %d\n"
                 "; Strength: 0 to 2.\n"
                 "bloom_intensity = %.2f\n"
                 "; Brightness where the glow starts: 0 to 0.95.\n"
                 "bloom_threshold = %.2f\n"
                 "\n"
                 "; Color grading: livelier colors and a light contrast curve.\n"
                 "color_grading = %d\n"
                 "; Vibrance (saturation of the duller colors): -1 to 1.\n"
                 "vibrance = %.2f\n"
                 "; Contrast: -1 to 1.\n"
                 "contrast = %.2f\n"
                 "\n"
                 "; Sun rays: light shafts from the sun through clouds, trees and buildings.\n"
                 "sun_rays = %d\n"
                 "; Strength: 0 to 2.\n"
                 "sun_rays_intensity = %.2f\n"
                 "; Light halos around torches, lamps and fires.\n"
                 "light_halos = %d\n"
                 "; Strength: 0 to 2.\n"
                 "light_halos_intensity = %.2f\n"
                 "\n"
                 "; FXAA: extra edge smoothing on top of MSAA (foliage, hair...).\n"
                 "fxaa = %d\n"
                 "; Sharpening (contrast adaptive).\n"
                 "sharpen = %d\n"
                 "; Sharpness: 0 to 1.\n"
                 "sharpness = %.2f\n",
                 g_settings.ambientOcclusion ? 1 : 0, g_settings.aoIntensity, g_settings.aoRadius, g_settings.aoQuality,
                 g_settings.bloom ? 1 : 0, g_settings.bloomIntensity, g_settings.bloomThreshold,
                 g_settings.colorGrading ? 1 : 0, g_settings.vibrance, g_settings.contrast, g_settings.sunRays ? 1 : 0,
                 g_settings.sunRaysIntensity, g_settings.lightHalos ? 1 : 0, g_settings.lightHalosIntensity,
                 g_settings.fxaa ? 1 : 0, g_settings.sharpen ? 1 : 0, g_settings.sharpness);
    std::fprintf(f,
                 "\n"
                 "; Depth of field (Wind Waker HD style): the distant scenery goes soft, the near scene stays sharp.\n"
                 "depth_of_field = %d\n"
                 "; Strength: 0 to 2.\n"
                 "dof_strength = %.2f\n"
                 "; Distance haze: faraway islands fade into the horizon's color.\n"
                 "distance_haze = %d\n"
                 "; Strength: 0 to 2.\n"
                 "haze_strength = %.2f\n"
                 "; Sun glint on the sea: sparkles and a glare path toward the sun.\n"
                 "sea_glint = %d\n"
                 "\n"
                 "; Render scale (supersampling): 1.0 = the window's resolution, up to 2.0 (crisper, much heavier).\n"
                 "render_scale = %.2f\n",
                 g_settings.depthOfField ? 1 : 0, g_settings.dofStrength, g_settings.distanceHaze ? 1 : 0,
                 g_settings.hazeStrength, g_settings.seaGlint ? 1 : 0, g_settings.renderScale);
    std::fprintf(f,
                 "\n"
                 "; Torches, lamps and fires light the walls and floors around them (with shadows).\n"
                 "dynamic_lights = %d\n"
                 "; Strength: 0 to 2.\n"
                 "dynamic_lights_intensity = %.2f\n"
                 "; Indirect light: surfaces tint and light up their surroundings (a red carpet on the walls).\n"
                 "indirect_light = %d\n"
                 "; Strength: 0 to 2.\n"
                 "indirect_light_intensity = %.2f\n"
                 "; Reflections on water: the sea, pools and puddles (sky, islands, ships, scenery).\n"
                 "water_reflections = %d\n"
                 "; Strength: 0 to 1.\n"
                 "water_reflections_strength = %.2f\n"
                 "; Sand up close: wind ripples and a fine grain instead of the blurry stretched texture.\n"
                 "sand_detail = %d\n"
                 "; Strength: 0 to 2.\n"
                 "sand_detail_strength = %.2f\n"
                 "; Foam where the sea meets the beaches and the rocks.\n"
                 "shore_foam = %d\n"
                 "; Cliffs and rocks up close: a mineral grain and thin cracks.\n"
                 "rock_detail = %d\n"
                 "; Ambient particles around the camera (fireflies, snow, rain, mist): 1 (original) to 3.\n"
                 "particle_density = %.2f\n"
                 "; Particles of the other effects (fire, smoke, splashes, dust, sparks): 1 (original) to 3.\n"
                 "effects_density = %.2f\n"
                 "; Fire and ice arrows: a small sharp flame when aiming, a denser trail, a flash of light and\n"
                 "; embers or frost lingering at the impact.\n"
                 "arrow_effects = %d\n"
                 "; Spin attacks: the sword glows while charging, a flash of light, sparks and a wider trail.\n"
                 "spin_effects = %d\n",
                 g_settings.dynamicLights ? 1 : 0, g_settings.dynamicLightsIntensity, g_settings.indirectLight ? 1 : 0,
                 g_settings.indirectLightIntensity,
                 g_settings.waterReflections ? 1 : 0, g_settings.waterReflectionsStrength,
                 g_settings.sandDetail ? 1 : 0, g_settings.sandDetailStrength, g_settings.shoreFoam ? 1 : 0,
                 g_settings.rockDetail ? 1 : 0, g_settings.particleDensity,
                 g_settings.effectsDensity, g_settings.arrowEffects ? 1 : 0,
                 g_settings.spinEffects ? 1 : 0);
    std::fclose(f);
}

void set_fullscreen(bool fullscreen) {
    VISetWindowFullscreen(fullscreen);
    g_settings.fullscreen = fullscreen;
    save();
}

}  // namespace

void pc_display_configure(AuroraConfig* config) {
    // The directory Aurora uses as its user path (it derives it from the app name the same way).
    if (char* dir = SDL_GetPrefPath(nullptr, config->appName)) {
        g_path = std::string(dir) + "display.ini";
        SDL_free(dir);
        // WWPC_DISPLAY_INI=path: another display.ini (tests; the player's own file stays untouched).
        if (const char* overridePath = std::getenv("WWPC_DISPLAY_INI")) {
            g_path = overridePath;
        }
        if (FILE* f = std::fopen(g_path.c_str(), "r")) {
            parse_ini(f);
            std::fclose(f);
        } else {
            save();
        }
    }
    // WWPC_WINDOWED=1 (test runs): windowed whatever display.ini says.
    config->startFullscreen = g_settings.fullscreen && std::getenv("WWPC_WINDOWED") == nullptr;
    config->windowWidth = (uint32_t)g_settings.windowWidth;
    config->windowHeight = (uint32_t)g_settings.windowHeight;
    config->msaa = (uint32_t)g_settings.msaa;
    config->maxTextureAnisotropy = (uint16_t)g_settings.anisotropy;
    // Alpha to coverage (only with msaa > 1). WWPC_ALPHA_TO_COVERAGE=0/1, or 2 to tint alpha-tested
    // pixels magenta (test runs), overrides display.ini.
    int alphaToCoverage = g_settings.alphaToCoverage ? 1 : 0;
    if (const char* v = std::getenv("WWPC_ALPHA_TO_COVERAGE")) {
        alphaToCoverage = std::clamp(std::atoi(v), 0, 2);
    }
    AuroraSetAlphaToCoverage(alphaToCoverage);
    // WWPC_TEXTURE_MIPMAPS=0/1 (test runs) overrides display.ini.
    bool textureMipmaps = g_settings.textureMipmaps;
    if (const char* v = std::getenv("WWPC_TEXTURE_MIPMAPS")) {
        textureMipmaps = v[0] != '0';
    }
    AuroraSetAutoMipmaps(textureMipmaps ? 1 : 0);
    config->vsync = g_settings.vsync;
    // WWPC_VSYNC=0/1 (test runs, e.g. uncapped frame rate benchmarks) overrides display.ini.
    if (const char* v = std::getenv("WWPC_VSYNC")) {
        config->vsync = v[0] != '0';
    }

    // Window/taskbar icon: wwpc_icon.rgba next to the executable (64x64 RGBA, made from the save
    // icon by pc/tools/make_icon.py at install time).
    static std::vector<unsigned char> s_icon;
    if (const char* base = SDL_GetBasePath()) {
        if (FILE* f = std::fopen((std::string(base) + "wwpc_icon.rgba").c_str(), "rb")) {
            s_icon.resize(64 * 64 * 4);
            if (std::fread(s_icon.data(), 1, s_icon.size(), f) == s_icon.size()) {
                config->iconRGBA8 = s_icon.data();
                config->iconWidth = 64;
                config->iconHeight = 64;
            }
            std::fclose(f);
        }
    }
}

// Render scale (supersampling): Aurora renders the frame buffer at base size * scale (the base being
// the game's render mode, e.g. 640x480, widened to the window's proportions) and the present pass
// downsamples it to the window with an area filter. The scale is chosen so the frame buffer is
// render_scale times the window's pixel height. 1.0 = Aurora's default (the window's own size).
static float g_renderScale = 1.0f;  // the scale in effect (pc_display_render_scale)

static void apply_render_scale(const AuroraWindowSize* size) {
    float scale = g_settings.renderScale;
    if (const char* v = std::getenv("WWPC_RENDER_SCALE")) {  // test runs
        scale = (float)std::atof(v);
    }
    scale = std::isfinite(scale) ? std::clamp(scale, 1.0f, 2.0f) : 1.0f;
    const GXRenderModeObj* mode = mDoMch_render_c::getRenderModeObj();
    const float baseHeight = mode != nullptr && mode->efbHeight > 0 ? (float)mode->efbHeight : 480.0f;
    if (scale <= 1.01f || size->native_fb_height == 0) {
        g_renderScale = 1.0f;
        VISetFrameBufferScale(0.0f);
        aurora_set_resampler(SAMPLER_BILINEAR);
        return;
    }
    g_renderScale = scale;
    VISetFrameBufferScale((float)size->native_fb_height * scale / baseHeight);
    aurora_set_resampler(SAMPLER_AREA);
}

void pc_display_set_size(const AuroraWindowSize* size) {
    g_lastSize = *size;  // (for pc_display_reload)
    apply_render_scale(size);
    // WWPC_WIDESCREEN=0/1 (test runs) overrides display.ini (not saved to it).
    bool widescreen = g_settings.widescreen;
    if (const char* w = std::getenv("WWPC_WIDESCREEN")) {
        widescreen = w[0] != '0';
    }
    if (!widescreen) {
        AuroraSetViewportPolicy(AURORA_VIEWPORT_FIT);  // 4:3 with black bars on wide windows
        g_wideFactor = 1.0f;
        return;
    }
    AuroraSetViewportPolicy(AURORA_VIEWPORT_STRETCH);  // the picture fills the window
    // (STRETCH: the picture takes the window's proportions, whatever fb_width was computed with.)
    if (size->native_fb_width == 0 || size->native_fb_height == 0) {
        return;
    }
    const float aspect = (float)size->native_fb_width / (float)size->native_fb_height;
    // Narrower than 4:3: keep the original field of view (the picture is then squeezed).
    g_wideFactor = std::max(1.0f, aspect / (4.0f / 3.0f));
}

extern "C" float pc_display_wide_factor(void) {
    return g_wideFactor;
}

void pc_display_handle_event(const AuroraEvent* event) {
    if (event->type == AURORA_WINDOW_RESIZED) {
        pc_display_set_size(&event->windowSize);
        return;
    }
    if (event->type != AURORA_SDL_EVENT || event->sdl.type != SDL_EVENT_KEY_DOWN || event->sdl.key.repeat) {
        return;
    }
    SDL_Keycode key = event->sdl.key.key;
    if (key == SDLK_F11 || (key == SDLK_RETURN && (event->sdl.key.mod & SDL_KMOD_ALT) != 0)) {
        set_fullscreen(!VIGetWindowFullscreen());
    } else if (key == SDLK_ESCAPE && VIGetWindowFullscreen()) {
        set_fullscreen(false);
    }
}

extern "C" int pc_display_skip_logos(void) {
    if (const char* v = std::getenv("WWPC_SKIP_LOGOS")) {  // test runs
        return v[0] != '0';
    }
    return g_settings.skipLogos;
}

PcAoOptions pc_display_ao_options() {
    // WWPC_AO=0/1, WWPC_AO_INTENSITY, WWPC_AO_RADIUS, WWPC_AO_QUALITY and WWPC_AO_DEBUG=1 (test runs)
    // override display.ini.
    static const char* s_env = std::getenv("WWPC_AO");
    static const char* s_intensity = std::getenv("WWPC_AO_INTENSITY");
    static const char* s_radius = std::getenv("WWPC_AO_RADIUS");
    static const char* s_quality = std::getenv("WWPC_AO_QUALITY");
    static const char* s_debug = std::getenv("WWPC_AO_DEBUG");
    PcAoOptions o;
    o.enabled = s_env != nullptr ? s_env[0] != '0' : g_settings.ambientOcclusion;
    o.intensity = s_intensity != nullptr ? (float)std::atof(s_intensity) : g_settings.aoIntensity;
    o.radius = s_radius != nullptr ? std::max(10.0f, (float)std::atof(s_radius)) : g_settings.aoRadius;
    o.quality = s_quality != nullptr ? std::clamp(std::atoi(s_quality), 0, 3) : g_settings.aoQuality;
    o.debug = s_debug != nullptr && s_debug[0] != '0';
    return o;
}

PcBloomOptions pc_display_bloom_options() {
    // WWPC_BLOOM=0/1, WWPC_BLOOM_INTENSITY, WWPC_BLOOM_THRESHOLD, WWPC_BLOOM_DEBUG=1, WWPC_GRADING=0/1,
    // WWPC_VIBRANCE and WWPC_CONTRAST (test runs) override display.ini.
    static const char* s_bloom = std::getenv("WWPC_BLOOM");
    static const char* s_intensity = std::getenv("WWPC_BLOOM_INTENSITY");
    static const char* s_threshold = std::getenv("WWPC_BLOOM_THRESHOLD");
    static const char* s_debug = std::getenv("WWPC_BLOOM_DEBUG");
    static const char* s_grading = std::getenv("WWPC_GRADING");
    static const char* s_vibrance = std::getenv("WWPC_VIBRANCE");
    static const char* s_contrast = std::getenv("WWPC_CONTRAST");
    PcBloomOptions o;
    o.bloom = s_bloom != nullptr ? s_bloom[0] != '0' : g_settings.bloom;
    o.intensity = s_intensity != nullptr ? (float)std::atof(s_intensity) : g_settings.bloomIntensity;
    o.threshold = s_threshold != nullptr ? (float)std::atof(s_threshold) : g_settings.bloomThreshold;
    o.debug = s_debug != nullptr && s_debug[0] != '0';
    o.grading = s_grading != nullptr ? s_grading[0] != '0' : g_settings.colorGrading;
    o.vibrance = s_vibrance != nullptr ? (float)std::atof(s_vibrance) : g_settings.vibrance;
    o.contrast = s_contrast != nullptr ? (float)std::atof(s_contrast) : g_settings.contrast;
    return o;
}

PcShadowOptions pc_display_shadow_options() {
    // WWPC_SHADOWS=0/1, WWPC_SHADOW_QUALITY, WWPC_SHADOW_STRENGTH, WWPC_CONTACT_SHADOWS=0/1,
    // WWPC_SHADOWS_INDOORS=0/1, WWPC_GAME_SHADOWS=0/1 and WWPC_SHADOWS_DEBUG=1..3 (test runs) override display.ini.
    static const char* s_env = std::getenv("WWPC_SHADOWS");
    static const char* s_quality = std::getenv("WWPC_SHADOW_QUALITY");
    static const char* s_strength = std::getenv("WWPC_SHADOW_STRENGTH");
    static const char* s_contact = std::getenv("WWPC_CONTACT_SHADOWS");
    static const char* s_indoors = std::getenv("WWPC_SHADOWS_INDOORS");
    static const char* s_debug = std::getenv("WWPC_SHADOWS_DEBUG");
    static const char* s_game = std::getenv("WWPC_GAME_SHADOWS");
    PcShadowOptions o;
    o.enabled = s_env != nullptr ? s_env[0] != '0' : g_settings.dynamicShadows;
    o.quality = s_quality != nullptr ? std::clamp(std::atoi(s_quality), 0, 3) : g_settings.shadowQuality;
    o.strength = s_strength != nullptr ? std::clamp((float)std::atof(s_strength), 0.0f, 1.0f) : g_settings.shadowStrength;
    o.contact = s_contact != nullptr ? s_contact[0] != '0' : g_settings.contactShadows;
    o.indoors = s_indoors != nullptr ? s_indoors[0] != '0' : g_settings.shadowsIndoors;
    o.gameShadows = s_game != nullptr ? s_game[0] != '0' : g_settings.gameShadows;
    o.debug = s_debug != nullptr ? std::atoi(s_debug) : 0;
    return o;
}

PcGodRaysOptions pc_display_godrays_options() {
    // WWPC_SUN_RAYS=0/1, WWPC_SUN_RAYS_INTENSITY and WWPC_SUN_RAYS_DEBUG=1 (test runs) override display.ini.
    static const char* s_env = std::getenv("WWPC_SUN_RAYS");
    static const char* s_intensity = std::getenv("WWPC_SUN_RAYS_INTENSITY");
    static const char* s_debug = std::getenv("WWPC_SUN_RAYS_DEBUG");
    PcGodRaysOptions o;
    o.enabled = s_env != nullptr ? s_env[0] != '0' : g_settings.sunRays;
    o.intensity = s_intensity != nullptr ? std::clamp((float)std::atof(s_intensity), 0.0f, 4.0f) : g_settings.sunRaysIntensity;
    // WWPC_LIGHT_HALOS=0/1 and WWPC_LIGHT_HALOS_INTENSITY (test runs) override display.ini.
    static const char* s_halos = std::getenv("WWPC_LIGHT_HALOS");
    static const char* s_halosIntensity = std::getenv("WWPC_LIGHT_HALOS_INTENSITY");
    o.halos = s_halos != nullptr ? s_halos[0] != '0' : g_settings.lightHalos;
    o.halosIntensity = s_halosIntensity != nullptr ? std::clamp((float)std::atof(s_halosIntensity), 0.0f, 4.0f)
                                                   : g_settings.lightHalosIntensity;
    o.debug = s_debug != nullptr ? std::atoi(s_debug) : 0;
    return o;
}

PcPostOptions pc_display_post_options() {
    // WWPC_FXAA=0/1, WWPC_SHARPEN=0/1, WWPC_SHARPNESS and WWPC_FXAA_DEBUG=1 (test runs) override display.ini.
    static const char* s_fxaa = std::getenv("WWPC_FXAA");
    static const char* s_sharpen = std::getenv("WWPC_SHARPEN");
    static const char* s_sharpness = std::getenv("WWPC_SHARPNESS");
    static const char* s_debug = std::getenv("WWPC_FXAA_DEBUG");
    PcPostOptions o;
    o.fxaa = s_fxaa != nullptr ? s_fxaa[0] != '0' : g_settings.fxaa;
    o.sharpen = s_sharpen != nullptr ? s_sharpen[0] != '0' : g_settings.sharpen;
    o.sharpness = s_sharpness != nullptr ? std::clamp((float)std::atof(s_sharpness), 0.0f, 1.0f) : g_settings.sharpness;
    o.debug = s_debug != nullptr ? std::atoi(s_debug) : 0;
    return o;
}

PcDofOptions pc_display_dof_options() {
    // WWPC_DOF=0/1, WWPC_DOF_STRENGTH, WWPC_HAZE=0/1, WWPC_HAZE_STRENGTH and WWPC_DOF_DEBUG=1 (test
    // runs) override display.ini.
    static const char* s_dof = std::getenv("WWPC_DOF");
    static const char* s_strength = std::getenv("WWPC_DOF_STRENGTH");
    static const char* s_haze = std::getenv("WWPC_HAZE");
    static const char* s_hazeStrength = std::getenv("WWPC_HAZE_STRENGTH");
    static const char* s_debug = std::getenv("WWPC_DOF_DEBUG");
    static const char* s_glint = std::getenv("WWPC_SEA_GLINT");
    PcDofOptions o;
    o.dof = s_dof != nullptr ? s_dof[0] != '0' : g_settings.depthOfField;
    o.strength = s_strength != nullptr ? std::clamp((float)std::atof(s_strength), 0.0f, 2.0f) : g_settings.dofStrength;
    o.haze = s_haze != nullptr ? s_haze[0] != '0' : g_settings.distanceHaze;
    o.hazeStrength = s_hazeStrength != nullptr ? std::clamp((float)std::atof(s_hazeStrength), 0.0f, 2.0f)
                                               : g_settings.hazeStrength;
    o.seaGlint = s_glint != nullptr ? s_glint[0] != '0' : g_settings.seaGlint;
    o.debug = s_debug != nullptr ? std::atoi(s_debug) : 0;
    return o;
}

PcLightingOptions pc_display_lighting_options() {
    // WWPC_LIGHTS=0/1, WWPC_LIGHTS_INTENSITY, WWPC_INDIRECT=0/1, WWPC_INDIRECT_INTENSITY,
    // WWPC_WATER_REFLECTIONS=0/1 and
    // WWPC_LIGHTING_DEBUG=1..3 (test runs) override display.ini.
    static const char* s_lights = std::getenv("WWPC_LIGHTS");
    static const char* s_lightsIntensity = std::getenv("WWPC_LIGHTS_INTENSITY");
    static const char* s_indirect = std::getenv("WWPC_INDIRECT");
    static const char* s_indirectIntensity = std::getenv("WWPC_INDIRECT_INTENSITY");
    static const char* s_water = std::getenv("WWPC_WATER_REFLECTIONS");
    static const char* s_debug = std::getenv("WWPC_LIGHTING_DEBUG");
    PcLightingOptions o;
    o.lights = s_lights != nullptr ? s_lights[0] != '0' : g_settings.dynamicLights;
    o.lightsIntensity = s_lightsIntensity != nullptr ? std::clamp((float)std::atof(s_lightsIntensity), 0.0f, 4.0f)
                                                     : g_settings.dynamicLightsIntensity;
    o.indirect = s_indirect != nullptr ? s_indirect[0] != '0' : g_settings.indirectLight;
    o.indirectIntensity = s_indirectIntensity != nullptr ? std::clamp((float)std::atof(s_indirectIntensity), 0.0f, 4.0f)
                                                         : g_settings.indirectLightIntensity;
    o.waterReflections = s_water != nullptr ? s_water[0] != '0' : g_settings.waterReflections;
    o.waterStrength = g_settings.waterReflectionsStrength;
    static const char* s_sand = std::getenv("WWPC_SAND_DETAIL");
    o.groundDetail = s_sand != nullptr ? s_sand[0] != '0' : g_settings.sandDetail;
    o.groundDetailStrength = s_sand != nullptr ? std::clamp((float)std::atof(s_sand), 0.0f, 2.0f)
                                               : g_settings.sandDetailStrength;
    static const char* s_foam = std::getenv("WWPC_SHORE_FOAM");
    o.shoreFoam = s_foam != nullptr ? s_foam[0] != '0' : g_settings.shoreFoam;
    static const char* s_rock = std::getenv("WWPC_ROCK_DETAIL");
    o.rockDetail = s_rock != nullptr ? s_rock[0] != '0' : g_settings.rockDetail;
    o.debug = s_debug != nullptr ? std::atoi(s_debug) : 0;
    return o;
}

float pc_display_particle_density() {
    static const char* s_density = std::getenv("WWPC_PARTICLE_DENSITY");
    if (s_density != nullptr) {
        return std::clamp((float)std::atof(s_density), 1.0f, 3.0f);
    }
    return g_settings.particleDensity;
}

float pc_display_render_scale() {
    return g_renderScale;
}

bool pc_display_arrow_effects() {
    static const char* s_arrows = std::getenv("WWPC_ARROW_EFFECTS");
    return s_arrows != nullptr ? s_arrows[0] != '0' : g_settings.arrowEffects;
}

bool pc_display_spin_effects() {
    static const char* s_spin = std::getenv("WWPC_SPIN_EFFECTS");
    return s_spin != nullptr ? s_spin[0] != '0' : g_settings.spinEffects;
}

float pc_display_effects_density() {
    static const char* s_density = std::getenv("WWPC_EFFECTS_DENSITY");
    if (s_density != nullptr) {
        return std::clamp((float)std::atof(s_density), 1.0f, 3.0f);
    }
    return g_settings.effectsDensity;
}

// ---- Settings menu (pc/src/ui/settings_menu.cpp) ----
#include <aurora/gfx.h>

const std::string& pc_display_ini_path() {
    return g_path;
}

void pc_display_reload() {
    if (g_path.empty()) {
        return;
    }
    const Settings old = g_settings;
    g_settings = Settings{};
    if (FILE* f = std::fopen(g_path.c_str(), "r")) {
        parse_ini(f);
        std::fclose(f);
    }
    // What can change while the game runs (MSAA, anisotropy, alpha to coverage, texture mipmaps and
    // the window size apply at the next start). WWPC_WINDOWED (test runs) keeps the window.
    if (g_settings.fullscreen != old.fullscreen && std::getenv("WWPC_WINDOWED") == nullptr) {
        VISetWindowFullscreen(g_settings.fullscreen);
    }
    if (g_settings.vsync != old.vsync && std::getenv("WWPC_VSYNC") == nullptr) {
        aurora_enable_vsync(g_settings.vsync);
    }
    if ((g_settings.widescreen != old.widescreen || g_settings.renderScale != old.renderScale) &&
        g_lastSize.native_fb_width != 0) {
        const AuroraWindowSize size = g_lastSize;
        pc_display_set_size(&size);
    }
    save();  // every key, with its comment
}
