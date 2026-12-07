// Dynamic point lights, indirect light and water reflections (see pc/include/pc/hd_effects.h).
//
// After the opaque lists (and after the dynamic shadows and the ambient occlusion), the EFB color
// and depth are resolved and a fullscreen pass unprojects every pixel and rebuilds its face
// normal from the depth:
//
// - Point lights: the lights actors register with dKy_plight_set (torches, braziers, lamps, fires,
//   bomb flashes...) light the surfaces around them per pixel, with a smooth falloff, and a
//   screen-space shadow ray toward the nearest ones (a pillar between a torch and a wall keeps the
//   wall dark). The game lights each model with one color for its whole surface; this adds the
//   pool of light around the flame.
// - Indirect light: a short screen-space gather of the colors around each pixel, weighted by how
//   much they face it (a red carpet tints the bottom of the walls). It is soft, so a compute pass
//   gathers it at half resolution (a quarter of the pixels) before the fullscreen pass.
// - Water reflections: the sea (drawn before the terrain, with depth) and the water of dungeons
//   and interiors reflect the sky, the islands, the ships and the scenery, with a Fresnel weight
//   (only at grazing angles). The water is the surface at the water level: the sea level on stages
//   with the sea, else the game's water collision under the player (the one Link swims in).
//   Floors of stone, wood or sand never reflect.
#include "pc/hd_effects.h"

#include "d/d_bg_s_func.h"
#include "d/d_com_inf_game.h"
#include "d/d_kankyo.h"
#include "d/d_stage.h"
#include "f_op/f_op_view.h"

#include <aurora/gfx.hpp>
#include <dolphin/gx/GXAurora.h>
#include <webgpu/webgpu.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace gfx = aurora::gfx;

namespace {

constexpr int kMaxLights = 8;
constexpr int kShadowedLights = 2;  // the nearest ones get a shadow ray

enum : uint32_t {
    kFlagLights = 1u,
    kFlagIndirect = 2u,
    kFlagWater = 8u,
    kFlagGroundDetail = 16u,
    kFlagShoreFoam = 32u,
    kFlagRockDetail = 64u,
};

const char* const kCommon = R"(
struct Light {
    pos: vec4f,    // xyz: view space, w: radius
    color: vec4f,  // rgb: linear color * intensity, w: 1 = shadow ray
}

struct Uniforms {
    world_from_view: mat4x4f,
    view_from_proj: mat4x4f,
    proj_from_view: mat4x4f,
    lights: array<Light, 8>,
    light_count: u32,
    flags: u32,        // 1: point lights, 2: indirect light, 8: water reflections, 16: sand detail,
                       // 32: shore foam, 64: rock detail
    debug_mode: u32,   // 1: point lights alone, 2: indirect alone, 3: reflections alone, 4: water mask,
                       // 5: shore distance
    time: f32,         // seconds (the foam's motion)
    gi_intensity: f32,
    gi_radius: f32,    // world units
    detail_strength: f32,
    water_strength: f32,
    water: vec4f,      // x: 1 when there is water around, y: its level (world)
}

@group(0) @binding(0) var scene_color: texture_2d<f32>;
@group(0) @binding(1) var color_sampler: sampler;
@group(0) @binding(2) var scene_depth: texture_2d<f32>;
@group(0) @binding(4) var<uniform> uniforms: Uniforms;

fn to_linear(c: vec3f) -> vec3f {
    return pow(max(c, vec3f(0.0)), vec3f(2.2));
}

fn to_gamma(c: vec3f) -> vec3f {
    return pow(max(c, vec3f(0.0)), vec3f(1.0 / 2.2));
}

fn depth_at(uv: vec2f) -> f32 {
    let size = vec2<i32>(textureDimensions(scene_depth));
    let texel = clamp(vec2<i32>(uv * vec2f(size)), vec2<i32>(0i), size - 1i);
    return textureLoad(scene_depth, texel, 0i).r;
}

fn color_at(uv: vec2f) -> vec3f {
    return textureSampleLevel(scene_color, color_sampler, uv, 0.0).rgb;
}

fn view_position(uv: vec2f, depth: f32) -> vec3f {
    let ndc = vec4f(uv.x * 2.0 - 1.0, 1.0 - 2.0 * uv.y, depth, 1.0);
    let position = uniforms.view_from_proj * ndc;
    return position.xyz / position.w;
}

fn view_position_at(pixel: vec2f) -> vec3f {
    let size = vec2f(textureDimensions(scene_depth));
    let uv = pixel / size;
    return view_position(uv, depth_at(uv));
}

// Face normal (view space) from the neighbor on each axis closest in depth (clean silhouettes).
fn reconstruct_normal(pixel: vec2f, center: vec3f) -> vec3f {
    let l = view_position_at(pixel + vec2f(-1.0, 0.0));
    let r = view_position_at(pixel + vec2f(1.0, 0.0));
    let t = view_position_at(pixel + vec2f(0.0, -1.0));
    let b = view_position_at(pixel + vec2f(0.0, 1.0));
    let dx = select(r - center, center - l, abs(l.z - center.z) < abs(r.z - center.z));
    let dy = select(b - center, center - t, abs(t.z - center.z) < abs(b.z - center.z));
    let n = cross(dy, dx);
    let len = length(n);
    if !(len > 1e-20) {
        return normalize(-center);
    }
    let unit = n / len;
    return select(-unit, unit, dot(unit, -center) >= 0.0);
}

// Interleaved gradient noise (Jimenez); fixed per-pixel dither.
fn ign(pixel: vec2f) -> f32 {
    return fract(52.9829189 * fract(dot(pixel, vec2f(0.06711056, 0.00583715))));
}

// Colors gathered around the pixel, weighted by how much they face it.
fn indirect_light(uv: vec2f, p: vec3f, n: vec3f, pixel: vec2f) -> vec3f {
    let size = vec2f(textureDimensions(scene_depth));
    let radius = uniforms.gi_radius;
    // The world radius on screen (uv of the height).
    let radius_uv = radius * uniforms.proj_from_view[1][1] * 0.5 / max(-p.z, 1.0);
    if radius_uv < 3.0 / size.y {
        return vec3f(0.0);
    }
    let aspect = size.y / size.x;
    let rotation = ign(pixel) * 6.2831853;
    var sum = vec3f(0.0);
    let count = 10;
    for (var i = 0; i < count; i += 1) {
        let t = (f32(i) + 0.5) / f32(count);
        let angle = rotation + f32(i) * 2.3999632;
        let offset = vec2f(cos(angle), sin(angle)) * sqrt(t) * min(radius_uv, 0.25);
        let s_uv = uv + offset * vec2f(aspect, 1.0);
        if any(s_uv < vec2f(0.0)) || any(s_uv > vec2f(1.0)) {
            continue;
        }
        let d = depth_at(s_uv);
        if d <= 0.0 {
            continue;  // the sky lights nothing here (the game's ambient already does)
        }
        let s = view_position(s_uv, d);
        let delta = s - p;
        let distance = length(delta);
        if distance < 4.0 || distance > radius * 1.5 {
            continue;
        }
        let facing = saturate(dot(n, delta / distance) - 0.1);
        let falloff = 1.0 - distance / (radius * 1.5);
        sum += to_linear(color_at(s_uv)) * facing * falloff;
    }
    return sum * (2.0 / f32(count));
}
)";

// Half-resolution indirect light.
const char* const kGatherShader = R"(
@group(0) @binding(7) var gi_out: texture_storage_2d<rgba16float, write>;

@compute @workgroup_size(8, 8, 1)
fn main(@builtin(global_invocation_id) id: vec3<u32>) {
    let size = textureDimensions(gi_out);
    if id.x >= size.x || id.y >= size.y {
        return;
    }
    let uv = (vec2f(id.xy) + 0.5) / vec2f(size);
    let depth = depth_at(uv);
    var gi = vec3f(0.0);
    if depth > 0.0 {
        let p = view_position(uv, depth);
        let full = uv * vec2f(textureDimensions(scene_depth));
        let n = reconstruct_normal(floor(full) + 0.5, p);
        gi = indirect_light(uv, p, n, vec2f(id.xy));
    }
    textureStore(gi_out, vec2<i32>(id.xy), vec4f(gi, 1.0));
}
)";

const char* const kFragmentShader = R"(
@group(0) @binding(3) var bg_depth: texture_2d<f32>;
@group(0) @binding(5) var gi_tex: texture_2d<f32>;

struct VertexOutput {
    @builtin(position) position: vec4f,
    @location(0) uv: vec2f,
}

@vertex
fn vs_main(@builtin(vertex_index) index: u32) -> VertexOutput {
    var out: VertexOutput;
    let uv = vec2f(f32((index << 1u) & 2u), f32(index & 2u));
    out.position = vec4f(uv * vec2f(2.0, -2.0) + vec2f(-1.0, 1.0), 0.0, 1.0);
    out.uv = uv;
    return out;
}

// 1 on actors (characters, objects): drawn in front of the terrain-only depth.
fn actor_weight(pixel: vec2f, depth: f32, z: f32) -> f32 {
    let size = vec2<i32>(textureDimensions(bg_depth));
    let b = textureLoad(bg_depth, clamp(vec2<i32>(pixel), vec2<i32>(0i), size - 1i), 0i).r;
    if depth <= b {
        return 0.0;
    }
    if b <= 0.0 {
        return 1.0;
    }
    return smoothstep(4.0, 16.0, z - view_position(vec2f(0.5), b).z);
}

fn to_uv(p: vec3f, ok: ptr<function, bool>) -> vec2f {
    let clip = uniforms.proj_from_view * vec4f(p, 1.0);
    if clip.w <= 1e-4 {
        *ok = false;
        return vec2f(0.0);
    }
    let ndc = clip.xy / clip.w;
    let uv = vec2f(0.5 + 0.5 * ndc.x, 0.5 - 0.5 * ndc.y);
    *ok = all(uv >= vec2f(0.0)) && all(uv <= vec2f(1.0));
    return uv;
}

// Screen-space shadow ray from the surface toward a light: 1 = lit, 0 = something in between.
fn light_visibility(origin: vec3f, light: vec3f, pixel: vec2f) -> f32 {
    let to_light = light - origin;
    let distance = length(to_light);
    // Stop short of the flame: the torch's own bowl and the lamp's glass never shadow it.
    let length_marched = distance - min(60.0, distance * 0.5);
    if length_marched <= 8.0 {
        return 1.0;
    }
    let steps = 8;
    let step_vec = to_light / distance * (length_marched / f32(steps));
    var ray = origin + step_vec * ign(pixel);
    for (var i = 0; i < steps; i += 1) {
        ray += step_vec;
        var ok = true;
        let uv = to_uv(ray, &ok);
        if !ok {
            break;
        }
        let d = depth_at(uv);
        if d <= 0.0 {
            continue;
        }
        let delta = view_position(uv, d).z - ray.z;  // > 0: the ray is behind the surface
        if delta > 2.0 && delta < 80.0 {
            return 0.0;
        }
    }
    return 1.0;
}

fn point_lights(p: vec3f, n: vec3f, pixel: vec2f, actor: f32) -> vec3f {
    var sum = vec3f(0.0);
    for (var i = 0u; i < uniforms.light_count; i += 1u) {
        let light = uniforms.lights[i];
        let to_light = light.pos.xyz - p;
        let distance = length(to_light);
        let radius = light.pos.w;
        if distance >= radius {
            continue;
        }
        let l = to_light / max(distance, 1e-3);
        // Wrapped diffuse: soft on the toon-shaded models, no hard terminator on the walls.
        // Characters and objects: no facing term. Their normals are rebuilt from the depth, one
        // per polygon, which showed every facet of Link's face; the game's toon lighting shades
        // them, the light only warms them with the distance.
        let n_dot_l = mix(saturate((dot(n, l) + 0.25) / 1.25), 0.6, actor);
        let x = distance / radius;
        let falloff = (1.0 - x * x) * (1.0 - x * x) / (1.0 + 4.0 * x * x);
        var amount = n_dot_l * falloff;
        if amount < 0.002 {
            continue;
        }
        // (Characters: no shadow ray, their depth-rebuilt normals and thin parts self-shadow badly.)
        if light.color.w > 0.0 && actor < 0.5 {
            amount *= light_visibility(p + n * 3.0, light.pos.xyz, pixel);
        }
        sum += light.color.rgb * amount;
    }
    return sum;
}

// Screen-space reflection along r from p: rgb = reflected color, a = confidence. A ray that leaves
// the scenery through the sky (no depth) returns the sky's color there.
fn trace_reflection(p: vec3f, r: vec3f, pixel: vec2f) -> vec4f {
    // Longer steps from far away (the sea reflecting a distant island).
    var step_length = max(10.0, length(p) * 0.015) * (1.0 + 0.6 * ign(pixel));
    var previous = p;
    var ray = p;
    var sky_uv = vec2f(-1.0);
    var hidden_uv = vec2f(-1.0);  // where the ray last passed behind something much closer
    let steps = 32;
    for (var i = 0; i < steps; i += 1) {
        previous = ray;
        ray += r * step_length;
        step_length *= 1.12;
        var ok = true;
        let uv = to_uv(ray, &ok);
        if !ok {
            break;
        }
        let d = depth_at(uv);
        if d <= 0.0 {
            sky_uv = uv;
            continue;
        }
        let scene_z = view_position(uv, d).z;
        let delta = scene_z - ray.z;
        var thickness = max(step_length * 2.0, 30.0);
        // Actors are thin: a ray passing well behind one (behind Link's head, the sea reflecting
        // the sky) goes on instead of picking up its colors in streaks. (Ships far away keep a
        // depth in proportion.)
        let bg_size = vec2<i32>(textureDimensions(bg_depth));
        let b = textureLoad(bg_depth, clamp(vec2<i32>(uv * vec2f(bg_size)), vec2<i32>(0i), bg_size - 1i), 0i).r;
        if d > b {
            thickness = min(thickness, max(40.0, -scene_z * 0.1));
        }
        if delta >= thickness {
            hidden_uv = uv;
        }
        if delta > 0.0 && delta < thickness {
            // Binary refinement between the last point in front and the first behind.
            var a = previous;
            var b = ray;
            for (var j = 0; j < 4; j += 1) {
                let m = (a + b) * 0.5;
                var ok_m = true;
                let uv_m = to_uv(m, &ok_m);
                let dm = depth_at(uv_m);
                if dm > 0.0 && view_position(uv_m, dm).z - m.z > 0.0 {
                    b = m;
                } else {
                    a = m;
                }
            }
            var ok_hit = true;
            let hit = to_uv(b, &ok_hit);
            // Fade near the screen edges and toward the end of the march.
            let edge = min(min(hit.x, 1.0 - hit.x), min(hit.y, 1.0 - hit.y));
            let confidence = smoothstep(0.0, 0.08, edge) * (1.0 - f32(i) / f32(steps));
            return vec4f(color_at(hit), confidence);
        }
    }
    // Nothing hit: the sky in the reflected direction itself, where it is on screen (the same for
    // neighboring rays whatever they passed behind on the way: no streaks under Link's head).
    var ok_far = true;
    let far_uv = to_uv(p + r * 1.0e5, &ok_far);
    if ok_far && (sky_uv.x >= 0.0 || hidden_uv.x >= 0.0) {
        if depth_at(far_uv) <= 0.0 {
            sky_uv = far_uv;
        } else {
            sky_uv = vec2f(-1.0);
            hidden_uv = far_uv;
        }
    }
    if sky_uv.x >= 0.0 {
        let edge = min(min(sky_uv.x, 1.0 - sky_uv.x), min(sky_uv.y, 1.0 - sky_uv.y));
        return vec4f(color_at(sky_uv), 0.8 * smoothstep(0.0, 0.08, edge));
    }
    // The ray stayed behind a foreground object (Link's head in front of the horizon: the sky the
    // sea reflects there is hidden on screen). The sky changes mostly with the height: take it from
    // the same row, beside the object.
    if hidden_uv.x >= 0.0 {
        let px = 1.0 / f32(textureDimensions(scene_depth).x);
        for (var k = 1; k <= 40; k += 1) {
            for (var side = -1.0; side <= 1.0; side += 2.0) {
                // A few pixels at a time close by (no seam), wider further out.
                let uv = vec2f(hidden_uv.x + side * f32(k) * (2.0 + f32(k) * 0.25) * px, hidden_uv.y);
                if uv.x < 0.0 || uv.x > 1.0 {
                    continue;
                }
                if depth_at(uv) <= 0.0 {
                    let edge = min(uv.y, 1.0 - uv.y);
                    return vec4f(color_at(uv), 0.8 * smoothstep(0.0, 0.08, edge));
                }
            }
        }
    }
    return vec4f(0.0);
}

// The reflection on a water surface at p (view space): rgb = reflected color, a = blend weight.
fn water_reflection(p: vec3f, pixel: vec2f) -> vec4f {
    // A flat surface facing up (the sea's waves and the game's water textures stay as they are).
    let n = normalize(vec3f(uniforms.world_from_view[0].y, uniforms.world_from_view[1].y, uniforms.world_from_view[2].y));
    let v = normalize(p);
    let r = reflect(v, n);
    let cos_theta = saturate(dot(-v, n));
    let f0 = 0.02;
    let fresnel = f0 + (1.0 - f0) * pow(1.0 - cos_theta, 5.0);
    let hit = trace_reflection(p + n * 2.0, r, pixel);
    return vec4f(to_linear(hit.rgb), saturate(hit.a * fresnel * uniforms.water_strength * 2.0));
}

// --- Sand detail ---
// The game's sand is a small soft texture stretched over the beach: up close it turns to a blur.
// Wind ripples and a fine grain, fixed in the world (they don't swim with the camera), on the
// pale beige ground only, fading out with the distance where the texture is sharp enough.

fn hash2(p: vec2f) -> f32 {
    return fract(sin(dot(p, vec2f(127.1, 311.7))) * 43758.5453);
}

fn value_noise(p_in: vec2f) -> f32 {
    let p = p_in - floor(p_in / 512.0) * 512.0;  // small arguments for the sine hash
    let i = floor(p);
    let f = fract(p);
    let u = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash2(i), hash2(i + vec2f(1.0, 0.0)), u.x),
               mix(hash2(i + vec2f(0.0, 1.0)), hash2(i + vec2f(1.0, 1.0)), u.x), u.y);
}

// How much the color (gamma) looks like the game's sand: pale beige to yellow.
fn sand_weight(c: vec3f) -> f32 {
    let hi = max(c.r, max(c.g, c.b));
    let lo = min(c.r, min(c.g, c.b));
    let sat = (hi - lo) / max(hi, 1e-3);
    // (Grass: green well above red. Dirt paths: orange, green well below red.)
    let beige = step(c.b, c.g) * step(c.g, c.r + 0.06) * smoothstep(0.84, 0.90, c.g / max(c.r, 1e-3));
    return beige * smoothstep(0.52, 0.64, hi) * smoothstep(0.05, 0.12, sat) * (1.0 - smoothstep(0.58, 0.70, sat));
}

// A brightness multiplier for the ground at world position w, seen from `dist`.
fn sand_detail(w: vec3f, dist: f32) -> f32 {
    let xz = w.xz;
    // Ripples ~24 units apart, bent by a slow noise so they don't look ruled.
    let bend = value_noise(xz / 140.0) * 9.0 + value_noise(xz / 47.0) * 2.0;
    let ripple = sin(dot(xz, vec2f(0.8, 0.6)) * (6.2832 / 24.0) + bend);
    // Asymmetric: a lit crest, a darker trough.
    let ripple_shade = select(ripple * 0.6, ripple, ripple > 0.0);
    // (The camera follows Link from ~300-500 units: a grain of ~2 units stays above a pixel.)
    let grain = value_noise(xz / 2.0) * 0.6 + value_noise(xz / 6.0) * 0.4 - 0.5;
    let ripple_fade = 1.0 - smoothstep(700.0, 2000.0, dist);
    let grain_fade = 1.0 - smoothstep(450.0, 1100.0, dist);
    return 1.0 + uniforms.detail_strength * (0.06 * ripple_shade * ripple_fade + 0.16 * grain * grain_fade);
}

// --- Rock detail ---
// Cliffs and rocks: flat grey slabs up close. A mineral grain, wide stains and faint strata,
// projected on the vertical plane the surface faces (no stretching), fading with the distance.
// (The game paints its own cracks.)

// How much the color (gamma) looks like rock: grey, greyish brown or cool blue-grey, not white.
fn rock_weight(c: vec3f) -> f32 {
    let hi = max(c.r, max(c.g, c.b));
    let lo = min(c.r, min(c.g, c.b));
    let sat = (hi - lo) / max(hi, 1e-3);
    let limit = select(0.24, 0.34, c.b >= c.r);  // the blue-grey cliffs are a little more saturated
    return smoothstep(0.12, 0.2, hi) * (1.0 - smoothstep(0.80, 0.90, hi)) * (1.0 - smoothstep(limit, limit + 0.1, sat));
}

fn rock_detail(w: vec3f, wn: vec3f, dist: f32) -> f32 {
    let uv = select(vec2f(w.x, w.y), vec2f(w.z, w.y), abs(wn.x) > abs(wn.z));
    let grain = value_noise(uv / 2.5) * 0.45 + value_noise(uv / 9.0) * 0.55 - 0.5;
    let stains = value_noise(uv / 30.0) * 0.6 + value_noise(uv / 95.0) * 0.4 - 0.5;
    let strata = sin(w.y / 11.0 + value_noise(uv / 80.0) * 6.0) * 0.5;
    let near = 1.0 - smoothstep(450.0, 1400.0, dist);
    let far = 1.0 - smoothstep(1800.0, 4500.0, dist);
    return 1.0 + 0.14 * grain * near + (0.16 * stains + 0.04 * strata) * far;
}

// --- Shore foam ---
// White foam where the sea meets the land: a band along the shore and broken lines rolling in.
// From the point where the view ray crosses the water surface (the shallows show the sand below
// it), the shore is the nearest point of that plane covered by scenery standing above the water
// (background depth: Link and the actors don't count).

fn bg_view_position(uv: vec2f) -> vec4f {
    let size = vec2<i32>(textureDimensions(bg_depth));
    let d = textureLoad(bg_depth, clamp(vec2<i32>(uv * vec2f(size)), vec2<i32>(0i), size - 1i), 0i).r;
    if d <= 0.0 {
        return vec4f(0.0);
    }
    return vec4f(view_position(uv, d), 1.0);
}

// s: a point of the water plane (view space), r: its distance from the water point.
fn is_land(s: vec3f, r: f32) -> bool {
    var ok = true;
    let uv = to_uv(s, &ok);
    if !ok {
        return false;
    }
    let q = bg_view_position(uv);
    if q.w == 0.0 {
        return false;
    }
    let height = (uniforms.world_from_view * vec4f(q.xyz, 1.0)).y - uniforms.water.y;
    // Land at s hides the water plane there: in front of s, above the water, not far from it (a
    // cliff in the foreground hides it too, from much further).
    return height > 1.5 && height < 300.0 && q.z > s.z - 5.0 && length(q.xyz - s) < r * 3.0 + 60.0;
}

// Distance (world units) from the water point p to the nearest land on the water plane, 1e4 if
// none within 240.
fn shore_distance(p: vec3f, up: vec3f) -> f32 {
    let e1 = normalize(cross(up, select(vec3f(0.0, 0.0, 1.0), vec3f(1.0, 0.0, 0.0), abs(up.z) > 0.9)));
    let e2 = cross(up, e1);
    let radii = array<f32, 5>(10.0, 28.0, 64.0, 130.0, 240.0);
    var inner = 0.0;
    for (var ri = 0; ri < 5; ri += 1) {
        let r = radii[ri];
        var best = 1e4;
        for (var k = 0; k < 8; k += 1) {
            let a = f32(k) * 0.7854 + f32(ri) * 0.39;
            let dir = e1 * cos(a) + e2 * sin(a);
            if is_land(p + dir * r, r) {
                // Refine along this direction between the last ring without land and this one;
                // the nearest of the directions that reach land (a smooth distance).
                var lo = inner;
                var hi = r;
                for (var j = 0; j < 5; j += 1) {
                    let m = (lo + hi) * 0.5;
                    if is_land(p + dir * m, m) {
                        hi = m;
                    } else {
                        lo = m;
                    }
                }
                best = min(best, (lo + hi) * 0.5);
            }
        }
        if best < 1e4 {
            return best;
        }
        inner = r;
    }
    return 1e4;
}

// Foam cover (0-1) at world position w, d units from the shore.
fn shore_foam(w: vec3f, d: f32, dist: f32) -> f32 {
    if d > 250.0 {
        return 0.0;
    }
    let t = uniforms.time;
    let n1 = value_noise(w.xz / 16.0 + vec2f(t * 0.07, t * 0.05));
    let n2 = value_noise(w.xz / 33.0 - vec2f(t * 0.04, t * 0.06));
    // The band hugging the shore, its edge wavering.
    let edge_width = 7.0 + 9.0 * n1;
    let edge = 1.0 - smoothstep(edge_width - 1.0, edge_width + 1.0, d);
    // Lines rolling in toward the shore, broken into pieces, thinning out further away.
    // Thick crisp strokes in long pieces, like the game's own foam.
    let phase = fract(d / 36.0 + t * 0.3 + n2 * 0.6);
    let line = smoothstep(0.74, 0.77, phase) * (1.0 - smoothstep(0.91, 0.94, phase));
    let pieces = smoothstep(0.50, 0.54, value_noise(w.xz / 60.0 + vec2f(t * 0.03, 0.0)));
    // (Along the beaches the game's own shallows and foam cover the first ~100 units.)
    let lines = line * pieces * (1.0 - smoothstep(90.0, 200.0, d));
    // (Thin far away: the strokes fade before they shimmer.)
    return max(edge, lines * (1.0 - smoothstep(1200.0, 2600.0, dist))) * (1.0 - smoothstep(2500.0, 5000.0, dist));
}

fn world_up(n: vec3f) -> f32 {
    return (uniforms.world_from_view * vec4f(n, 0.0)).y;
}

@fragment
fn fs_main(in: VertexOutput) -> @location(0) vec4f {
    let base = color_at(in.uv);
    let depth = depth_at(in.uv);
    if depth <= 0.0 {
        return select(vec4f(base, 1.0), vec4f(0.0, 0.0, 0.0, 1.0), uniforms.debug_mode != 0u);
    }
    let p = view_position(in.uv, depth);
    let linear = to_linear(base);

    let n = reconstruct_normal(in.position.xy, p);
    let actor = actor_weight(in.position.xy, depth, p.z);
    // The surface's hue at a fixed brightness: what it gives back of a colored light.
    let albedo = saturate(linear / max(max(linear.r, max(linear.g, linear.b)), 0.04)) * 0.6;

    var lights = vec3f(0.0);
    if (uniforms.flags & 1u) != 0u {
        lights = point_lights(p, n, in.position.xy, actor);
    }
    var indirect = vec3f(0.0);
    if (uniforms.flags & 2u) != 0u {
        indirect = textureSampleLevel(gi_tex, color_sampler, in.uv, 0.0).rgb * uniforms.gi_intensity *
                   (1.0 - actor);  // (none on characters: the same facets)
    }
    // The light pool: the surface brightens in the light's color (lit color * (1 + light), and its
    // own hue for the dark surfaces the multiply alone would leave black).
    var lit = linear * (1.0 + lights) + albedo * lights * 0.3 + albedo * indirect;
    if (uniforms.flags & 16u) != 0u && actor < 0.5 && world_up(n) > 0.6 {
        let sand = sand_weight(base);
        if sand > 0.0 {
            let w = (uniforms.world_from_view * vec4f(p, 1.0)).xyz;
            lit *= mix(1.0, sand_detail(w, length(p)), sand);
        }
    }

    if (uniforms.flags & 64u) != 0u && actor < 0.5 && abs(world_up(n)) < 0.6 {
        let rock = rock_weight(base);
        if rock > 0.0 {
            let w = (uniforms.world_from_view * vec4f(p, 1.0)).xyz;
            let wn = (uniforms.world_from_view * vec4f(n, 0.0)).xyz;
            lit *= mix(1.0, rock_detail(w, wn, length(p)), rock);
        }
    }

    // The water: the surfaces at the water level, facing up.
    var reflection = vec4f(0.0);
    var at_sea = false;
    var foam = 0.0;
    // (The translucent shallows along the beaches are drawn after the scenery, like the actors:
    // the foam takes them too, when blue and flat at the water level.)
    let blue_water = base.b > base.r + 0.05 && world_up(n) > 0.5;
    if (uniforms.flags & 40u) != 0u && uniforms.water.x != 0.0 && (actor < 0.5 || blue_water) {
        let world_y = (uniforms.world_from_view * vec4f(p, 1.0)).y;
        at_sea = abs(world_y - uniforms.water.y) < 15.0 && world_up(n) > 0.5 && actor < 0.5;
        if at_sea && (uniforms.flags & 8u) != 0u {
            reflection = water_reflection(p, in.position.xy);
        }
        // The sea and its shallows (blue; not the wet sand at the water level), up to the camera's
        // foam distance.
        let shallows = world_y < uniforms.water.y + 15.0 && world_y > uniforms.water.y - 120.0 &&
                       world_up(n) > 0.5;
        if shallows && (uniforms.flags & 32u) != 0u && base.b > base.r && length(p) < 5000.0 {
            let up = normalize(vec3f(uniforms.world_from_view[0].y, uniforms.world_from_view[1].y,
                                     uniforms.world_from_view[2].y));
            // Where the view ray crosses the water surface (the camera is the view origin).
            let eye_y = uniforms.world_from_view[3].y;
            let surface = p * saturate((uniforms.water.y - eye_y) / min(world_y - eye_y, -1e-3));
            let d = shore_distance(surface, up);
            if uniforms.debug_mode == 5u {
                return vec4f(select(0.0, 1.0 - d / 250.0, d < 250.0), 0.0, 0.3, 1.0);
            }
            if d < 250.0 {
                foam = shore_foam((uniforms.world_from_view * vec4f(surface, 1.0)).xyz, d, length(surface));
            }
        } else if uniforms.debug_mode == 5u {
            // Not a foam candidate: green = at the water level, blue = shallows.
            return vec4f(0.0, select(0.0, 0.5, at_sea), select(0.0, 0.5, shallows), 1.0);
        }
    }

    if uniforms.debug_mode == 1u {
        return vec4f(to_gamma(lights * 0.5), 1.0);
    }
    if uniforms.debug_mode == 2u {
        return vec4f(to_gamma(albedo * indirect * 4.0), 1.0);
    }
    if uniforms.debug_mode == 3u {
        return vec4f(to_gamma(reflection.rgb * reflection.a * 3.0), 1.0);
    }
    if uniforms.debug_mode == 4u {
        return vec4f(select(0.0, 1.0, at_sea), 0.0, 0.0, 1.0);
    }
    // A glossy coat over the water: the reflection adds its light, the water's own color dims a
    // little under it.
    lit = lit * (1.0 - 0.35 * reflection.a) + reflection.rgb * reflection.a;
    // The foam: white, lit like the scene around (grey at night).
    if foam > 0.0 {
        let light = saturate(max(linear.r, max(linear.g, linear.b)) * 1.8 + 0.15);
        lit = mix(lit, vec3f(0.92, 0.96, 1.0) * light, foam * 0.65);
    }
    return vec4f(saturate(to_gamma(lit)), 1.0);
}
)";

// Mirror of the WGSL structs.
struct LightUniform {
    float pos[4];
    float color[4];
};

struct LightingUniforms {
    float world_from_view[16];
    float view_from_proj[16];
    float proj_from_view[16];
    LightUniform lights[kMaxLights];
    uint32_t light_count;
    uint32_t flags;
    uint32_t debug_mode;
    float time;
    float gi_intensity;
    float gi_radius;
    float detail_strength;
    float water_strength;
    float water[4];
};
static_assert(sizeof(LightingUniforms) == 496);

struct DrawPayload {
    WGPUTextureView color;   // frame-pooled
    WGPUTextureView depth;   // frame-pooled
    WGPUTextureView bgDepth;
    WGPUTextureView gi;
    uint32_t uniformOffset;
    uint32_t uniformSize;
};
static_assert(sizeof(DrawPayload) <= gfx::InlineDrawPayloadSize);
static_assert(std::is_trivially_copyable_v<DrawPayload>);

struct GatherPayload {
    WGPUTextureView color;
    WGPUTextureView depth;
    WGPUTextureView out;
    uint32_t uniformOffset;
    uint32_t uniformSize;
    uint32_t width;
    uint32_t height;
};
static_assert(sizeof(GatherPayload) <= gfx::InlineDrawPayloadSize);
static_assert(std::is_trivially_copyable_v<GatherPayload>);

using Mat4 = float[4][4];

struct Target {
    uint32_t width = 0;
    uint32_t height = 0;
    wgpu::Texture texture;
    wgpu::TextureView view;
};

struct Retired {
    Target target;
    int framesLeft = 0;
};

struct State {
    bool initialized = false;
    bool failed = false;
    wgpu::Device device;
    wgpu::Sampler sampler;
    gfx::DrawTypeId drawType = gfx::InvalidDrawType;
    gfx::EncoderTaskId gatherTask = gfx::InvalidEncoderTask;
    wgpu::ComputePipeline gather;
    WGPUBindGroupLayout gatherLayout = nullptr;
    Target gi;     // half-resolution indirect light
    Target blank;  // 1x1, bound when there is no indirect light
    std::vector<Retired> retired;
    // Render worker only.
    uint64_t pipelineKey = 0;
    wgpu::RenderPipeline pipeline;
    WGPUBindGroupLayout layout = nullptr;
};

// Never destroyed: the wgpu objects must not be released after Aurora shuts the device down.
State& g = *new State;

void draw(const gfx::DrawContext& ctx, const wgpu::RenderPassEncoder& pass, const void* payload, size_t payloadSize,
          void*);
void gather_task(const gfx::EncoderTaskContext& ctx, const wgpu::CommandEncoder& cmd, const void* payload,
                 size_t payloadSize, void*);

wgpu::ShaderModule make_module(const char* label, const char* body) {
    const std::string source = std::string(kCommon) + body;
    wgpu::ShaderSourceWGSL wgsl;
    wgsl.code = source.c_str();
    wgpu::ShaderModuleDescriptor desc;
    desc.nextInChain = &wgsl;
    desc.label = label;
    return g.device.CreateShaderModule(&desc);
}

bool make_target(Target& t, uint32_t width, uint32_t height, const char* label) {
    wgpu::TextureDescriptor desc;
    desc.label = label;
    desc.usage = wgpu::TextureUsage::StorageBinding | wgpu::TextureUsage::TextureBinding;
    desc.size = {width, height, 1};
    desc.format = wgpu::TextureFormat::RGBA16Float;
    t.texture = g.device.CreateTexture(&desc);
    if (!t.texture) {
        return false;
    }
    t.view = t.texture.CreateView();
    t.width = width;
    t.height = height;
    return true;
}

bool init() {
    g.initialized = true;
    if (!gfx::uses_reversed_z()) {
        return false;
    }
    g.device = gfx::device();
    if (!g.device) {
        return false;
    }
    wgpu::SamplerDescriptor samplerDesc;
    samplerDesc.label = "Lighting sampler";
    samplerDesc.magFilter = wgpu::FilterMode::Linear;
    samplerDesc.minFilter = wgpu::FilterMode::Linear;
    samplerDesc.addressModeU = wgpu::AddressMode::ClampToEdge;
    samplerDesc.addressModeV = wgpu::AddressMode::ClampToEdge;
    g.sampler = g.device.CreateSampler(&samplerDesc);
    if (!g.sampler || !make_target(g.blank, 1, 1, "Indirect light (none)")) {
        return false;
    }
    wgpu::ComputePipelineDescriptor computeDesc;
    computeDesc.label = "Indirect light gather";
    computeDesc.compute.module = make_module("Indirect light gather", kGatherShader);
    computeDesc.compute.entryPoint = "main";
    g.gather = g.device.CreateComputePipeline(&computeDesc);
    if (!g.gather) {
        return false;
    }
    g.gatherLayout = wgpuComputePipelineGetBindGroupLayout(g.gather.Get(), 0);
    if (g.gatherLayout == nullptr) {
        return false;
    }
    gfx::EncoderTaskDescriptor taskDesc;
    taskDesc.label = "Indirect light gather";
    taskDesc.callback = gather_task;
    g.gatherTask = gfx::register_encoder_task_type(taskDesc);
    gfx::DrawTypeDescriptor drawDesc;
    drawDesc.label = "Dynamic lighting";
    drawDesc.draw = draw;
    g.drawType = gfx::register_draw_type(drawDesc);
    return g.drawType != gfx::InvalidDrawType && g.gatherTask != gfx::InvalidEncoderTask;
}

bool ensure_gi(uint32_t width, uint32_t height) {
    if (g.gi.width == width && g.gi.height == height) {
        return true;
    }
    // Payloads of the frames in flight may still reference the old one.
    if (g.gi.width != 0) {
        g.retired.push_back({std::exchange(g.gi, Target{}), 4});
    }
    return make_target(g.gi, width, height, "Indirect light");
}

bool make_pipeline(const gfx::RenderTargetLayout& layout) {
    const auto module = make_module("Dynamic lighting", kFragmentShader);
    // Replaces the scene color; the EFB alpha is left alone.
    wgpu::ColorTargetState targets[gfx::MaxColorAttachments];
    for (uint32_t i = 0; i < layout.colorAttachmentCount; ++i) {
        targets[i].format = layout.colorAttachments[i].format;
        targets[i].writeMask = wgpu::ColorWriteMask::None;
    }
    targets[gfx::SceneColorAttachmentIndex].writeMask =
        wgpu::ColorWriteMask::Red | wgpu::ColorWriteMask::Green | wgpu::ColorWriteMask::Blue;
    wgpu::FragmentState fragment;
    fragment.module = module;
    fragment.entryPoint = "fs_main";
    fragment.targetCount = layout.colorAttachmentCount;
    fragment.targets = targets;
    // The depth state must match the EFB pass even though depth is never touched.
    wgpu::DepthStencilState depthStencil;
    depthStencil.format = layout.depthStencilFormat;
    depthStencil.depthWriteEnabled = wgpu::OptionalBool::False;
    depthStencil.depthCompare = wgpu::CompareFunction::Always;

    wgpu::RenderPipelineDescriptor desc;
    desc.label = "Dynamic lighting";
    desc.vertex.module = module;
    desc.vertex.entryPoint = "vs_main";
    desc.primitive.topology = wgpu::PrimitiveTopology::TriangleList;
    if (layout.depthStencilFormat != wgpu::TextureFormat::Undefined) {
        desc.depthStencil = &depthStencil;
    }
    desc.multisample.count = layout.sampleCount;
    desc.fragment = &fragment;
    g.pipeline = g.device.CreateRenderPipeline(&desc);
    if (!g.pipeline) {
        return false;
    }
    g.layout = wgpuRenderPipelineGetBindGroupLayout(g.pipeline.Get(), 0);
    return g.layout != nullptr;
}

WGPUBindGroupEntry texture_entry(uint32_t binding, WGPUTextureView view) {
    WGPUBindGroupEntry e = WGPU_BIND_GROUP_ENTRY_INIT;
    e.binding = binding;
    e.textureView = view;
    return e;
}

WGPUBindGroupEntry sampler_entry(uint32_t binding) {
    WGPUBindGroupEntry e = WGPU_BIND_GROUP_ENTRY_INIT;
    e.binding = binding;
    e.sampler = g.sampler.Get();
    return e;
}

WGPUBindGroupEntry uniform_entry(uint32_t binding, const wgpu::Buffer& buffer, uint32_t offset, uint32_t size) {
    WGPUBindGroupEntry e = WGPU_BIND_GROUP_ENTRY_INIT;
    e.binding = binding;
    e.buffer = buffer.Get();
    e.offset = offset;
    e.size = size;
    return e;
}

WGPUBindGroup make_bind_group(const wgpu::Device& device, WGPUBindGroupLayout layout,
                              std::initializer_list<WGPUBindGroupEntry> entries) {
    WGPUBindGroupDescriptor desc = WGPU_BIND_GROUP_DESCRIPTOR_INIT;
    desc.layout = layout;
    desc.entryCount = entries.size();
    desc.entries = entries.begin();
    return wgpuDeviceCreateBindGroup(device.Get(), &desc);
}

uint32_t div_ceil(uint32_t n, uint32_t d) {
    return (n + d - 1) / d;
}

// Render worker: the indirect light gather, between two EFB passes.
void gather_task(const gfx::EncoderTaskContext& ctx, const wgpu::CommandEncoder& cmd, const void* payload,
                 size_t payloadSize, void*) {
    if (payloadSize != sizeof(GatherPayload)) {
        return;
    }
    GatherPayload d;
    std::memcpy(&d, payload, sizeof(d));
    WGPUBindGroup group = make_bind_group(ctx.device, g.gatherLayout,
                                          {texture_entry(0, d.color), sampler_entry(1), texture_entry(2, d.depth),
                                           uniform_entry(4, ctx.uniformBuffer, d.uniformOffset, d.uniformSize),
                                           texture_entry(7, d.out)});
    if (group == nullptr) {
        return;
    }
    wgpu::ComputePassDescriptor passDesc;
    passDesc.label = "Indirect light gather";
    wgpu::ComputePassEncoder pass = cmd.BeginComputePass(&passDesc);
    pass.SetPipeline(g.gather);
    wgpuComputePassEncoderSetBindGroup(pass.Get(), 0, group, 0, nullptr);
    pass.DispatchWorkgroups(div_ceil(d.width, 8), div_ceil(d.height, 8), 1);
    pass.End();
    wgpuBindGroupRelease(group);
}

// Render worker: inside the EFB pass, after the opaque lists.
void draw(const gfx::DrawContext& ctx, const wgpu::RenderPassEncoder& pass, const void* payload, size_t payloadSize,
          void*) {
    if (payloadSize != sizeof(DrawPayload)) {
        return;
    }
    DrawPayload d;
    std::memcpy(&d, payload, sizeof(d));
    if (!g.pipeline || g.pipelineKey != ctx.layout.key) {
        if (g.layout != nullptr) {
            wgpuBindGroupLayoutRelease(g.layout);
            g.layout = nullptr;
        }
        g.pipeline = nullptr;
        if (!make_pipeline(ctx.layout)) {
            std::fprintf(stderr, "[pc] dynamic lighting: pipeline creation failed\n");
            g.pipeline = nullptr;
            return;
        }
        g.pipelineKey = ctx.layout.key;
    }
    WGPUBindGroup group = make_bind_group(
        ctx.device, g.layout,
        {texture_entry(0, d.color), sampler_entry(1), texture_entry(2, d.depth), texture_entry(3, d.bgDepth),
         uniform_entry(4, ctx.uniformBuffer, d.uniformOffset, d.uniformSize), texture_entry(5, d.gi)});
    if (group == nullptr) {
        return;
    }
    const auto& color = ctx.layout.colorAttachments[gfx::SceneColorAttachmentIndex];
    pass.SetPipeline(g.pipeline);
    wgpuRenderPassEncoderSetBindGroup(pass.Get(), 0, group, 0, nullptr);
    pass.SetViewport(0.0f, 0.0f, (float)color.width, (float)color.height, 0.0f, 1.0f);
    pass.SetScissorRect(0, 0, color.width, color.height);
    pass.Draw(3);
    wgpuBindGroupRelease(group);
}

void mat_from_affine(const Mtx m, Mat4 out) {
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 4; ++c) {
            out[r][c] = m[r][c];
        }
    }
    out[3][0] = out[3][1] = out[3][2] = 0.0f;
    out[3][3] = 1.0f;
}

void store_column_major(const Mat4 m, float out[16]) {
    for (int c = 0; c < 4; ++c) {
        for (int r = 0; r < 4; ++r) {
            out[c * 4 + r] = m[r][c];
        }
    }
}

// The camera matrices of the uniforms; false when the projection is not a perspective one.
bool fill_camera(const view_class* view, LightingUniforms& u) {
    // Built from the GXSetProjection values: GX clip z in [-w, 0] -> WebGPU [0, w], reversed.
    const auto& p = view->mProjMtx;
    if (p[3][2] != -1.0f || p[0][0] == 0.0f || p[1][1] == 0.0f || p[2][3] == 0.0f || !(view->mFar > view->mNear)) {
        return false;
    }
    const float e = -p[2][2];
    const float f = -p[2][3];
    Mat4 proj = {};
    proj[0][0] = p[0][0];
    proj[0][2] = p[0][2];
    proj[1][1] = p[1][1];
    proj[1][2] = p[1][2];
    proj[2][2] = e;
    proj[2][3] = f;
    proj[3][2] = -1.0f;
    Mat4 invProj = {};
    invProj[0][0] = 1.0f / p[0][0];
    invProj[0][3] = p[0][2] / p[0][0];
    invProj[1][1] = 1.0f / p[1][1];
    invProj[1][3] = p[1][2] / p[1][1];
    invProj[2][3] = -1.0f;
    invProj[3][2] = 1.0f / f;
    invProj[3][3] = e / f;
    Mat4 invView;
    mat_from_affine(view->mInvViewMtx, invView);
    store_column_major(invView, u.world_from_view);
    store_column_major(invProj, u.view_from_proj);
    store_column_major(proj, u.proj_from_view);
    return true;
}

bool is_indoors() {
    stage_stag_info_class* stag = dComIfGp_getStageStagInfo();
    if (stag == nullptr) {
        return false;
    }
    const u32 type = dStage_stagInfo_GetSTType(stag);
    return type != dStageType_OUTDOORS_e && type != dStageType_SEA_e;
}

// Outdoors, 0 in full daylight to 1 at night (the torches and lamps then light the streets).
float night_amount() {
    // dScnKy_env_light_c::setSunpos: the sun's height follows -cos of the time angle.
    const float time = dComIfGs_getTime();
    const float angle = (time > 15.0f ? time - 15.0f : time + 345.0f) * (3.14159265f / 180.0f);
    const float sunHeight = -std::cos(angle);
    return std::clamp((0.25f - sunHeight) / 0.35f, 0.0f, 1.0f);
}

// The actor point lights around the camera, nearest first.
int gather_lights(const view_class* view, float intensity, LightUniform* out) {
    dScnKy_env_light_c& env = dKy_getEnvlight();
    const LIGHT_INFLUENCE* stageBegin = &env.mLightInfluence[0];
    const LIGHT_INFLUENCE* stageEnd = stageBegin + 30;
    const auto& m = view->mViewMtx;
    struct Candidate {
        float distance;
        LightUniform u;
    };
    std::vector<Candidate> found;
    for (LIGHT_INFLUENCE* light : env.mpPLights) {
        // Stage lights (dKy_setLight_init) are invisible fill lights placed in the rooms.
        if (light == nullptr || (light >= stageBegin && light < stageEnd) || !(light->mPower > 40.0f) ||
            !(light->mPower < 100000.0f)) {
            continue;
        }
        if (!std::isfinite(light->mPos.x) || !std::isfinite(light->mPos.y) || !std::isfinite(light->mPos.z)) {
            continue;
        }
        // Torches and fires drive their color past 255 to light the models brightly.
        const float r = std::clamp((float)light->mColor.r, 0.0f, 600.0f) / 255.0f;
        const float gr = std::clamp((float)light->mColor.g, 0.0f, 600.0f) / 255.0f;
        const float b = std::clamp((float)light->mColor.b, 0.0f, 600.0f) / 255.0f;
        const float peak = std::max(r, std::max(gr, b));
        if (peak < 0.1f) {
            continue;  // off or fading out
        }
        // The flame sits a little above the light's position (a torch's bowl, a lamp's wick).
        const float pos[3] = {light->mPos.x, light->mPos.y + 20.0f, light->mPos.z};
        float vs[3];
        for (int i = 0; i < 3; ++i) {
            vs[i] = m[i][0] * pos[0] + m[i][1] * pos[1] + m[i][2] * pos[2] + m[i][3];
        }
        // (A torch's power is ~150: the game only lights the models next to it. The pool of light
        // reaches the walls and the floor around the stand.)
        const float radius = std::clamp(light->mPower * 4.0f, 450.0f, 3000.0f);
        const float distance = std::sqrt(vs[0] * vs[0] + vs[1] * vs[1] + vs[2] * vs[2]);
        // Behind the camera by more than its radius, or far away: lights nothing on screen.
        if (vs[2] > radius || distance > 9000.0f + radius) {
            continue;
        }
        Candidate c{};
        c.distance = distance;
        c.u.pos[0] = vs[0];
        c.u.pos[1] = vs[1];
        c.u.pos[2] = vs[2];
        c.u.pos[3] = radius;
        const float fade = 1.0f - std::clamp((distance - 6000.0f) / 3000.0f, 0.0f, 1.0f);
        // Linear hue, normalized to the brightest channel, times a capped brightness (fires go far
        // past 255 for the game's own model lighting).
        const float rgb[3] = {r, gr, b};
        const float brightness = std::min(peak, 2.0f);
        for (int i = 0; i < 3; ++i) {
            c.u.color[i] = std::pow(rgb[i] / peak, 2.2f) * brightness * intensity * fade;
        }
        found.push_back(c);
    }
    std::sort(found.begin(), found.end(), [](const Candidate& a, const Candidate& b) { return a.distance < b.distance; });
    const int count = std::min((int)found.size(), kMaxLights);
    for (int i = 0; i < count; ++i) {
        out[i] = found[i].u;
        out[i].color[3] = i < kShadowedLights ? 1.0f : 0.0f;
    }
    return count;
}

// The water level around: the sea on stages with the sea, else the game's water collision (the
// surface Link swims in) under the player, when it is not far below the camera.
bool water_level(const view_class* view, float* level) {
    if (pc_hd_water_level(view, level)) {
        return true;
    }
    fopAc_ac_c* player = dComIfGp_getPlayer(0);
    if (player == nullptr) {
        return false;
    }
    cXyz pos = player->current.pos;
    pos.y += 500.0f;
    const f32 height = dBgS_ObjGndChk_Wtr_Func(pos);
    if (!(height > -1.0e9f) || height > pos.y || view->mLookat.mEye.y - height > 5000.0f) {
        return false;
    }
    *level = height;
    return true;
}

void log_frame_time() {
    // WWPC_LOG_FPS=1 (test runs): the average frame time every 150 frames.
    static const bool s_logFps = std::getenv("WWPC_LOG_FPS") != nullptr;
    if (!s_logFps) {
        return;
    }
    static auto s_last = std::chrono::steady_clock::now();
    static int s_frames = 0;
    if (++s_frames == 150) {
        const auto now = std::chrono::steady_clock::now();
        const double ms = std::chrono::duration<double, std::milli>(now - s_last).count() / s_frames;
        std::fprintf(stderr, "[pc] frame time %.2f ms (%.1f fps)\n", ms, 1000.0 / ms);
        s_last = now;
        s_frames = 0;
    }
}

bool resolve(gfx::ResolvedTargets& resolved) {
    AuroraGXSync();
    if (gfx::is_offscreen()) {
        return false;
    }
    gfx::ResolveDesc resolveDesc;
    resolveDesc.color = true;
    resolveDesc.depth = true;
    if (!gfx::resolve_pass(resolveDesc, resolved) || !resolved.color || !resolved.depth) {
        std::fprintf(stderr, "[pc] dynamic lighting: no color/depth snapshot, disabled\n");
        g.failed = true;
        return false;
    }
    return true;
}

}  // namespace

void pc_hd_lighting_apply(const view_class* view) {
    log_frame_time();
    for (auto it = g.retired.begin(); it != g.retired.end();) {
        it = --it->framesLeft <= 0 ? g.retired.erase(it) : it + 1;
    }
    const PcLightingOptions opt = pc_display_lighting_options();
    if (g.failed || view == nullptr) {
        return;
    }
    const bool indoors = is_indoors();
    const float lightsAmount = indoors ? 1.0f : night_amount();
    LightingUniforms u{};
    if (opt.lights && opt.lightsIntensity > 0.0f && lightsAmount > 0.0f) {
        u.light_count = (uint32_t)gather_lights(view, opt.lightsIntensity * lightsAmount, u.lights);
        if (u.light_count > 0) {
            u.flags |= kFlagLights;
        }
    }
    if (opt.indirect && opt.indirectIntensity > 0.0f) {
        u.flags |= kFlagIndirect;
    }
    if (opt.groundDetail && opt.groundDetailStrength > 0.0f) {
        u.flags |= kFlagGroundDetail;
    }
    if (opt.rockDetail) {
        u.flags |= kFlagRockDetail;
    }
    float waterLevel = 0.0f;
    const bool reflections = opt.waterReflections && opt.waterStrength > 0.0f;
    const bool water = (reflections || opt.shoreFoam) && water_level(view, &waterLevel);
    if (water && reflections) {
        u.flags |= kFlagWater;
    }
    if (water && opt.shoreFoam) {
        u.flags |= kFlagShoreFoam;
    }
    if (u.flags == 0) {
        return;
    }
    if (!fill_camera(view, u)) {
        return;
    }
    if (!g.initialized && !init()) {
        g.failed = true;
        std::fprintf(stderr, "[pc] dynamic lighting: unavailable, disabled\n");
        return;
    }
    gfx::ResolvedTargets resolved;
    if (!resolve(resolved)) {
        return;
    }
    u.debug_mode = (uint32_t)std::clamp(opt.debug, 0, 5);
    u.gi_intensity = opt.indirectIntensity;
    u.gi_radius = 220.0f;
    u.water_strength = opt.waterStrength;
    u.detail_strength = opt.groundDetailStrength;
    static const auto s_start = std::chrono::steady_clock::now();
    u.time = (float)std::fmod(std::chrono::duration<double>(std::chrono::steady_clock::now() - s_start).count(), 3600.0);
    u.water[0] = water ? 1.0f : 0.0f;
    u.water[1] = waterLevel;
    const gfx::Range range = gfx::push_uniform(reinterpret_cast<const uint8_t*>(&u), sizeof(u));
    if (range.size == 0) {
        return;
    }
    WGPUTextureView giView = g.blank.view.Get();
    if ((u.flags & kFlagIndirect) != 0) {
        // Half of the window's resolution, whatever the render scale.
        const float divisor = 2.0f * pc_display_render_scale();
        const uint32_t width = std::max((uint32_t)((float)resolved.width / divisor), 1u);
        const uint32_t height = std::max((uint32_t)((float)resolved.height / divisor), 1u);
        if (ensure_gi(width, height)) {
            const GatherPayload gp{resolved.color.Get(), resolved.depth.Get(), g.gi.view.Get(), range.offset,
                                   range.size, width, height};
            if (gfx::push_encoder_task(g.gatherTask, &gp, sizeof(gp))) {
                giView = g.gi.view.Get();
            }
        }
    }
    WGPUTextureView bgDepth = static_cast<WGPUTextureView>(pc_hd_bg_depth_view());
    const DrawPayload dp{resolved.color.Get(),
                         resolved.depth.Get(),
                         bgDepth != nullptr ? bgDepth : resolved.depth.Get(),
                         giView,
                         range.offset,
                         range.size};
    gfx::push_custom_draw(g.drawType, &dp, sizeof(dp));
}

