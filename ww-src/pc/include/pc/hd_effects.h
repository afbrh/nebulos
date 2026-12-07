#pragma once
// PC "HD look" effects drawn into the 3D scene (see pc/src/gfx/hd_ao.cpp).

struct view_class;

struct PcAoOptions {
    bool enabled;
    float intensity;  // 0 (none) to 1 (full GTAO visibility)
    float radius;     // world units
    int quality;      // 0 (low, half resolution) to 3 (ultra)
    int debug;        // 1 = show the AO term alone
};

// display.ini: ambient_occlusion, ao_intensity, ao_radius, ao_quality (see pc/src/display/display.cpp).
PcAoOptions pc_display_ao_options();

// Call after the opaque 3D lists and before the translucent ones, with the camera the scene was
// drawn with: screen-space ambient occlusion (GTAO) multiplied over what is in the EFB.
void pc_hd_ao_apply(const view_class* view);

struct PcBloomOptions {
    bool bloom;
    float intensity;  // 0 (none) to ~1
    float threshold;  // 0..0.95, brightness (0..1 EFB value) where the glow starts
    bool grading;
    float vibrance;   // saturation boost of the less saturated colors (0 = none)
    float contrast;   // S curve amount (0 = none)
    int debug;        // 1 = show the bloom term alone
};

// display.ini: bloom, bloom_intensity, bloom_threshold, color_grading, vibrance, contrast.
PcBloomOptions pc_display_bloom_options();

// Call at the end of the 3D scene (after the depth of field, before the fade and the 2D): bloom
// added to and color grading applied over the EFB color.
void pc_hd_bloom_apply();

struct PcShadowOptions {
    bool enabled;
    int quality;      // 0 (1024 map, 3x3 PCF) to 3 (4096 map, 5x5 PCF)
    float strength;   // 0 (none) to 1 (black)
    bool contact;     // screen-space contact shadows on top of the map
    bool indoors;     // interiors and dungeons: shadows from the room's base light
    bool gameShadows; // keep the game's projected character shadows under the dynamic ones
    int debug;        // 1 = shadow map, 2 = shadow factor, 3 = occlusion
};

// display.ini: dynamic_shadows, shadow_quality, shadow_strength, contact_shadows, shadows_indoors, game_shadows.
PcShadowOptions pc_display_shadow_options();

// Call at the start of the 3D scene, once the opaque lists are filled and before anything is drawn
// with the camera: renders the shadow map (replays the opaque lists from the sun/moon).
void pc_hd_shadows_render_map(const view_class* view);

// Call after the opaque 3D lists (before the ambient occlusion): the shadows multiplied over the EFB.
void pc_hd_shadows_apply(const view_class* view);

// True while pc_hd_shadows_render_map replays the opaque lists into the shadow map. The packets are
// then drawn twice in the frame: draw code that advances per-draw state (double-buffered vertex
// arrays flipped at the end of draw(), animation counters) must skip that during the replay, or the
// main pass draws the stale/unwritten buffer.
bool pc_hd_shadows_replaying();

// True when this frame's shadow map is rendered and replaces the game's projected (real) shadows.
bool pc_hd_shadows_replace_game_shadows();

// Call right after the terrain (BG) opaque list: snapshots the depth of the terrain alone, which the
// shadows and the ambient occlusion compare with to tell characters/objects apart (lighter on them).
void pc_hd_capture_bg_depth();

// This frame's terrain-only depth snapshot (a WGPUTextureView), or null.
void* pc_hd_bg_depth_view();

// True on stages with the sea around the camera or the player, with the sea level: the water
// surface receives no shadow nor ambient occlusion.
bool pc_hd_water_level(const view_class* view, float* level);

struct PcGodRaysOptions {
    bool enabled;
    float intensity;  // 0 (none) to ~2
    bool halos;            // light halos around torches, lamps, fires
    float halosIntensity;  // 0 (none) to ~2
    int debug;        // 1 = show the rays and halos alone
};

// display.ini: sun_rays, sun_rays_intensity (see pc/src/gfx/hd_godrays.cpp).
PcGodRaysOptions pc_display_godrays_options();

// Call at the end of the 3D scene (before the bloom), with the camera the scene was drawn with:
// screen-space sun shafts from the sky around the sun, added over the EFB color.
void pc_hd_godrays_apply(const view_class* view);

struct PcPostOptions {
    bool fxaa;        // edge antialiasing on top of MSAA (alpha-tested foliage, hair...)
    bool sharpen;     // contrast-adaptive sharpening
    float sharpness;  // 0..1
    int debug;        // 1 = FXAA edges in red
};

// display.ini: fxaa, sharpen, sharpness (see pc/src/gfx/hd_post.cpp).
PcPostOptions pc_display_post_options();

// Call at the end of the 3D scene, before the sun rays and the bloom: FXAA then sharpening over the
// EFB color.
void pc_hd_post_apply();

struct PcLightingOptions {
    bool lights;               // torches, lamps and fires light the surfaces around them
    float lightsIntensity;     // 0 (none) to 2
    bool indirect;             // light bounced from the surfaces around (color bleeding)
    float indirectIntensity;   // 0 (none) to 2
    bool waterReflections;     // reflections on the sea and the water of dungeons
    float waterStrength;       // 0 (none) to 1
    bool groundDetail;         // ripples and grain on the sand up close
    float groundDetailStrength;  // 0 (none) to 2
    bool shoreFoam;            // foam where the sea meets the land
    bool rockDetail;           // grain and cracks on cliffs and rocks up close
    int debug;                 // 1 = point lights alone, 2 = indirect alone, 3 = reflections alone, 4 = water mask
};

// display.ini: dynamic_lights, dynamic_lights_intensity, indirect_light, indirect_light_intensity,
// water_reflections, water_reflections_strength, sand_detail, sand_detail_strength, shore_foam,
// rock_detail (see pc/src/gfx/hd_lighting.cpp).
PcLightingOptions pc_display_lighting_options();

// display.ini "particle_density": multiplier (1 = original, up to 3) of the ambient particles
// around the camera: glowing spores (fireflies), snow, rain and mist puffs (see d_kankyo_rain.cpp).
float pc_display_particle_density();

// display.ini "effects_density": multiplier (1 = original, up to 3) of the particles every other
// JParticle effect emits (fire, smoke, splashes, dust, sparks; see JPABaseEmitter::create).
float pc_display_effects_density();

// display.ini "arrow_effects": fire, ice and light arrows with a compact flame while aiming, a denser
// trail, a flash of light and lingering embers / frost at the impact (see d_a_arrow_lighteff.cpp).
bool pc_display_arrow_effects();

// display.ini "spin_effects": the spin attacks with a glowing charge, a flash of light, sparks and a
// wider trail (see d_a_player_spin_pc.inc).
bool pc_display_spin_effects();

// The render scale in effect (1 to 2: the frame buffer's height over the window's). The soft
// effects (ambient occlusion, indirect light, sun rays, bloom) size their buffers on the window
// rather than on the frame buffer: supersampling sharpens the edges, not a blur.
float pc_display_render_scale();

// Call after the opaque 3D lists, the dynamic shadows and the ambient occlusion, before the
// translucent lists, with the camera the scene was drawn with.
void pc_hd_lighting_apply(const view_class* view);

struct PcDofOptions {
    bool dof;            // Wind Waker HD-style soft blur of the distant scenery
    float strength;      // 0 (none) to 2
    bool haze;           // distance haze (aerial perspective) toward the horizon color
    float hazeStrength;  // 0 (none) to 2
    bool seaGlint;       // sun glint on the sea (toon sparkles + glare path)
    int debug;           // 1 = blur amount in red, haze in blue
};

// display.ini: depth_of_field, dof_strength, distance_haze, haze_strength, sea_glint (see pc/src/gfx/hd_dof.cpp).
PcDofOptions pc_display_dof_options();

// Call after the translucent 3D lists and before the particles, with the camera the scene was drawn
// with: depth of field and distance haze over the EFB color.
void pc_hd_dof_apply(const view_class* view);

// True when pc_hd_dof_apply blurred the distance this frame: the game's own distance blur
// (drawDepth) is then skipped so the two never add up.
bool pc_hd_dof_replaces_game_blur();
