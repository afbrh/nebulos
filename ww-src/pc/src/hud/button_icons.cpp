// Xbox-style button icons for the HUD (see pc/include/pc/button_icons.h).
//
// The HUD (main_parts1.blo in menures.arc) builds each button from a base texture and a letter:
// ba_base_04 + ba_a (A, green), ba_base_02 + ba_b (B, red), ba_base_01 + ba_x / ba_y (the X and Y
// "beans" on a round background), ba_base_05 + ba_r (R) and ba_base_z (Z, letter included).
//
// A and B already match the Xbox colors and stay as they are. The other icons are made from the
// game's own textures, so they keep its hand-painted grain, rims and italic letters:
//  - X and Y: the A disc recolored blue / yellow (applied to their round background panes by
//    d_meter; the beans are hidden),
//  - Z = RB: the Z pill recolored dark grey, its Z replaced by the game's R and B letters,
//  - R = RT: the game's R letter followed by a T in the same style.
//
// The button glyphs of the message text (font_00.. in the message archives: white circles and
// boxes with black letters, 24x24) get the same treatment: X and Y in circles instead of beans,
// L = LT, R = RT, Z = RB in boxes, Start = the Menu button (three bars), made from the game's own
// circles, boxes and letters.
//
// Keyboard and mouse prompts: while the keyboard/mouse was used more recently than a controller,
// the HUD buttons show the key bound to them (controls.ini key_*: "Esp", "1", a mouse with its
// button lit...) in place of their letter, and the message glyphs become keycaps with the key in
// them. d_meter swaps its panes' textures when that changes; the message glyphs are looked up
// each time a message draws them, so they follow by themselves. The labels are drawn with the
// Segoe UI Bold font of Windows (stb_truetype); without it the controller icons stay.
#include "pc/button_icons.h"
#include "pc/controls.h"

#include "JSystem/JKernel/JKRArchive.h"

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include <imstb_truetype.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace {

struct RGBA {
    float r, g, b, a;  // straight alpha, 0-1
};

struct Image {
    int w = 0, h = 0;
    std::vector<RGBA> px;
    Image() = default;
    Image(int w_, int h_) : w(w_), h(h_), px((size_t)w_ * h_, RGBA{0, 0, 0, 0}) {}
    RGBA& at(int x, int y) { return px[(size_t)y * w + x]; }
    const RGBA& at(int x, int y) const { return px[(size_t)y * w + x]; }
    // Bilinear sample in texel coordinates (clamped).
    RGBA sample(float x, float y) const {
        x = std::clamp(x - 0.5f, 0.0f, (float)w - 1);
        y = std::clamp(y - 0.5f, 0.0f, (float)h - 1);
        const int x0 = (int)x, y0 = (int)y, x1 = std::min(x0 + 1, w - 1), y1 = std::min(y0 + 1, h - 1);
        const float fx = x - x0, fy = y - y0;
        auto mix = [](const RGBA& a, const RGBA& b, float t) {
            // premultiplied interpolation, so transparent texels don't darken edges
            const float pa = a.a * (1 - t), pb = b.a * t, al = pa + pb;
            if (al <= 0) return RGBA{0, 0, 0, 0};
            return RGBA{(a.r * pa + b.r * pb) / al, (a.g * pa + b.g * pb) / al, (a.b * pa + b.b * pb) / al, al};
        };
        return mix(mix(at(x0, y0), at(x1, y0), fx), mix(at(x0, y1), at(x1, y1), fx), fy);
    }
};

RGBA over(const RGBA& dst, const RGBA& src) {
    const float a = src.a + dst.a * (1.0f - src.a);
    if (a <= 0.0f) {
        return {0, 0, 0, 0};
    }
    const float k = dst.a * (1.0f - src.a);
    return {(src.r * src.a + dst.r * k) / a, (src.g * src.a + dst.g * k) / a, (src.b * src.a + dst.b * k) / a, a};
}

float luma(const RGBA& c) {
    return 0.299f * c.r + 0.587f * c.g + 0.114f * c.b;
}

float saturation(const RGBA& c) {
    const float mx = std::max({c.r, c.g, c.b}), mn = std::min({c.r, c.g, c.b});
    return mx <= 0 ? 0 : (mx - mn) / mx;
}

// --- GameCube texture decoding (ResTIMG, big-endian) ---

uint16_t be16(const uint8_t* p) {
    return (uint16_t)(p[0] << 8 | p[1]);
}
uint32_t be32(const uint8_t* p) {
    return (uint32_t)(p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]);
}

RGBA color16(uint16_t v, int fmt) {
    switch (fmt) {
    case 0:  // IA8
        return {(v & 0xFF) / 255.0f, (v & 0xFF) / 255.0f, (v & 0xFF) / 255.0f, (v >> 8) / 255.0f};
    case 1:  // RGB565
        return {(v >> 11) / 31.0f, ((v >> 5) & 63) / 63.0f, (v & 31) / 31.0f, 1.0f};
    default:  // RGB5A3
        if (v & 0x8000) {
            return {((v >> 10) & 31) / 31.0f, ((v >> 5) & 31) / 31.0f, (v & 31) / 31.0f, 1.0f};
        }
        return {((v >> 8) & 15) / 15.0f, ((v >> 4) & 15) / 15.0f, (v & 15) / 15.0f, ((v >> 12) & 7) / 7.0f};
    }
}

Image decode(const void* res) {
    const uint8_t* t = (const uint8_t*)res;
    const int fmt = t[0], w = be16(t + 2), h = be16(t + 4), palFmt = t[9], palCount = be16(t + 10);
    const uint8_t* pal = t + be32(t + 12);
    const uint8_t* d = t + be32(t + 0x1C);
    Image img(w, h);
    std::vector<RGBA> palette;
    if (fmt == 8 || fmt == 9) {
        for (int i = 0; i < palCount; i++) {
            palette.push_back(color16(be16(pal + i * 2), palFmt));
        }
    }
    // Block sizes: I4/C4 8x8, I8/IA4/C8 8x4, the 16-bit formats and RGBA8 4x4.
    const int bw = (fmt == 0 || fmt == 1 || fmt == 2 || fmt == 8 || fmt == 9) ? 8 : 4;
    const int bh = (fmt == 0 || fmt == 8) ? 8 : 4;
    auto put = [&](int x, int y, RGBA c) {
        if (x < w && y < h) img.at(x, y) = c;
    };
    for (int by = 0; by < h; by += bh) {
        for (int bx = 0; bx < w; bx += bw) {
            if (fmt == 6) {  // RGBA8: AR plane then GB plane
                for (int i = 0; i < 16; i++) {
                    put(bx + i % 4, by + i / 4,
                        {d[i * 2 + 1] / 255.0f, d[32 + i * 2] / 255.0f, d[32 + i * 2 + 1] / 255.0f, d[i * 2] / 255.0f});
                }
                d += 64;
                continue;
            }
            for (int y = 0; y < bh; y++) {
                for (int x = 0; x < bw; x++) {
                    const int i = y * bw + x;
                    RGBA c{0, 0, 0, 0};
                    switch (fmt) {
                    case 0: {  // I4
                        const int v = (i % 2 == 0 ? d[i / 2] >> 4 : d[i / 2] & 15);
                        c = {v / 15.0f, v / 15.0f, v / 15.0f, v / 15.0f};
                        break;
                    }
                    case 1:  // I8
                        c = {d[i] / 255.0f, d[i] / 255.0f, d[i] / 255.0f, d[i] / 255.0f};
                        break;
                    case 2:  // IA4
                        c = {(d[i] & 15) / 15.0f, (d[i] & 15) / 15.0f, (d[i] & 15) / 15.0f, (d[i] >> 4) / 15.0f};
                        break;
                    case 3:  // IA8
                        c = color16(be16(d + i * 2), 0);
                        break;
                    case 4:  // RGB565
                        c = color16(be16(d + i * 2), 1);
                        break;
                    case 5:  // RGB5A3
                        c = color16(be16(d + i * 2), 2);
                        break;
                    case 8: {  // C4
                        const int v = (i % 2 == 0 ? d[i / 2] >> 4 : d[i / 2] & 15);
                        c = v < (int)palette.size() ? palette[v] : RGBA{0, 0, 0, 0};
                        break;
                    }
                    case 9:  // C8
                        c = d[i] < palette.size() ? palette[d[i]] : RGBA{0, 0, 0, 0};
                        break;
                    }
                    put(bx + x, by + y, c);
                }
            }
            d += 32;
        }
    }
    return img;
}

// Packs an image as a ResTIMG (big-endian header) in GX_TF_RGBA8. Sizes must be multiples of 4.
std::vector<uint8_t> to_timg(const Image& img) {
    std::vector<uint8_t> out(0x20 + (size_t)img.w * img.h * 4, 0);
    out[0x00] = 6;  // GX_TF_RGBA8
    out[0x01] = 1;  // alpha
    out[0x02] = (uint8_t)(img.w >> 8);
    out[0x03] = (uint8_t)img.w;
    out[0x04] = (uint8_t)(img.h >> 8);
    out[0x05] = (uint8_t)img.h;
    out[0x14] = 1;  // min filter: linear
    out[0x15] = 1;  // mag filter: linear
    out[0x18] = 1;  // one image
    out[0x1F] = 0x20;
    uint8_t* p = out.data() + 0x20;
    auto byte = [](float v) { return (uint8_t)std::lround(std::clamp(v, 0.0f, 1.0f) * 255.0f); };
    for (int ty = 0; ty < img.h; ty += 4) {
        for (int tx = 0; tx < img.w; tx += 4) {
            for (int i = 0; i < 16; i++) {
                const RGBA& c = img.at(tx + i % 4, ty + i / 4);
                p[i * 2] = byte(c.a);
                p[i * 2 + 1] = byte(c.r);
                p[32 + i * 2] = byte(c.g);
                p[32 + i * 2 + 1] = byte(c.b);
            }
            p += 64;
        }
    }
    return out;
}

// --- Transformations of the game's textures ---

// Recolors the colored body of a disc / pill (saturated pixels) to `target`, keeping the texture's
// grain (each texel's brightness relative to the body's mean) and its pale rim.
Image recolor(const Image& src, RGBA target) {
    double sum = 0;
    int n = 0;
    for (const RGBA& c : src.px) {
        if (c.a > 0.9f && saturation(c) > 0.3f) {
            sum += luma(c);
            n++;
        }
    }
    const float mean = n > 0 ? (float)(sum / n) : 0.5f;
    Image out = src;
    // The pale rim takes a light tint of the new color (instead of keeping the old one's).
    const RGBA rimTint{0.85f + 0.15f * target.r, 0.85f + 0.15f * target.g, 0.85f + 0.15f * target.b, 1};
    for (RGBA& c : out.px) {
        const float s = saturation(c);
        if (c.a > 0 && luma(c) > 0.55f && s < 0.45f) {
            const float l = luma(c);
            c = {rimTint.r * l, rimTint.g * l, rimTint.b * l, c.a};
            continue;
        }
        if (c.a <= 0 || s < 0.12f) {
            continue;  // letters / transparent
        }
        const float k = std::clamp(luma(c) / mean, 0.4f, 1.8f);
        const float w = std::clamp((s - 0.12f) / 0.18f, 0.0f, 1.0f);  // soft edge into the rim
        RGBA body{std::min(target.r * k, 1.0f), std::min(target.g * k, 1.0f), std::min(target.b * k, 1.0f), c.a};
        c = {c.r + (body.r - c.r) * w, c.g + (body.g - c.g) * w, c.b + (body.b - c.b) * w, c.a};
    }
    return out;
}

Image scale(const Image& src, int factor) {
    Image out(src.w * factor, src.h * factor);
    for (int y = 0; y < out.h; y++) {
        for (int x = 0; x < out.w; x++) {
            out.at(x, y) = src.sample((x + 0.5f) / factor, (y + 0.5f) / factor);
        }
    }
    return out;
}

// Draws `glyph` (a letter texture, used as a mask) in white into `dst`, scaled into the box.
void blit_glyph(Image& dst, const Image& glyph, float x0, float y0, float w, float h) {
    for (int y = std::max(0, (int)y0); y < std::min(dst.h, (int)std::ceil(y0 + h)); y++) {
        for (int x = std::max(0, (int)x0); x < std::min(dst.w, (int)std::ceil(x0 + w)); x++) {
            const float u = (x + 0.5f - x0) / w * glyph.w, v = (y + 0.5f - y0) / h * glyph.h;
            if (u < 0 || v < 0 || u > glyph.w || v > glyph.h) {
                continue;
            }
            RGBA g = glyph.sample(u, v);
            g = {1, 1, 1, std::min(1.0f, g.a * 1.3f)};
            dst.at(x, y) = over(dst.at(x, y), g);
        }
    }
}

// The game's letters are white, italic, with soft grey edges; it has no T: one in the same style
// (a top bar and a slanted stem, the stroke width of its R) drawn as a distance field.
Image make_t(int size, float stroke) {
    Image img(size, size);
    auto seg = [](float px, float py, float x0, float y0, float x1, float y1) {
        const float dx = x1 - x0, dy = y1 - y0;
        const float t = std::clamp(((px - x0) * dx + (py - y0) * dy) / (dx * dx + dy * dy), 0.0f, 1.0f);
        return std::hypot(px - x0 - t * dx, py - y0 - t * dy);
    };
    const float s = (float)size;
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            const float px = x + 0.5f, py = y + 0.5f;
            float d = std::min(seg(px, py, 0.22f * s, 0.16f * s, 0.92f * s, 0.16f * s),  // bar
                               seg(px, py, 0.6f * s, 0.16f * s, 0.44f * s, 0.86f * s));  // slanted stem
            d -= stroke / 2;
            const float a = std::clamp(0.5f - d / 1.2f, 0.0f, 1.0f);
            const float edge = std::clamp(0.5f - (d + stroke * 0.3f) / 1.2f, 0.0f, 1.0f);
            const float v = 0.7f + 0.3f * edge;  // grey edges, white core
            img.at(x, y) = {v, v, v, a};
        }
    }
    return img;
}

// --- Message text glyphs (24x24, worked on at 4x) ---

constexpr int kGlyphScale = 4;

template <typename F>
void erase_interior(Image& img, F inside) {  // dark texels inside -> white (letter removed)
    for (int y = 0; y < img.h; y++) {
        for (int x = 0; x < img.w; x++) {
            RGBA& c = img.at(x, y);
            if (c.a > 0 && inside((float)x / kGlyphScale, (float)y / kGlyphScale)) {
                c = {1, 1, 1, c.a};
            }
        }
    }
}

template <typename F>
Image letter_mask(const Image& img, F inside) {  // the dark letter inside, as an alpha mask
    Image m(img.w, img.h);
    for (int y = 0; y < img.h; y++) {
        for (int x = 0; x < img.w; x++) {
            const RGBA& c = img.at(x, y);
            if (c.a > 0 && inside((float)x / kGlyphScale, (float)y / kGlyphScale)) {
                const float a = std::clamp((0.75f - luma(c)) / 0.6f, 0.0f, 1.0f) * c.a;
                m.at(x, y) = {0, 0, 0, a};
            }
        }
    }
    return m;
}

// Paints the mask's content (cropped to its bounds) in black into the box (in 24-px units).
void paste_mask(Image& dst, const Image& mask, float bx0, float by0, float bx1, float by1) {
    int mx0 = mask.w, my0 = mask.h, mx1 = 0, my1 = 0;
    for (int y = 0; y < mask.h; y++) {
        for (int x = 0; x < mask.w; x++) {
            if (mask.at(x, y).a > 0.02f) {
                mx0 = std::min(mx0, x), my0 = std::min(my0, y), mx1 = std::max(mx1, x + 1), my1 = std::max(my1, y + 1);
            }
        }
    }
    if (mx1 <= mx0) {
        return;
    }
    const float x0 = bx0 * kGlyphScale, y0 = by0 * kGlyphScale, x1 = bx1 * kGlyphScale, y1 = by1 * kGlyphScale;
    for (int y = (int)y0; y < (int)y1 && y < dst.h; y++) {
        for (int x = (int)x0; x < (int)x1 && x < dst.w; x++) {
            const float u = mx0 + (x + 0.5f - x0) / (x1 - x0) * (mx1 - mx0);
            const float v = my0 + (y + 0.5f - y0) / (y1 - y0) * (my1 - my0);
            const RGBA m = mask.sample(u, v);
            dst.at(x, y) = over(dst.at(x, y), RGBA{0, 0, 0, m.a});
        }
    }
}

Image t_mask() {
    Image m(64, 64);
    for (int y = 0; y < 64; y++) {
        for (int x = 0; x < 64; x++) {
            const float u = (x + 0.5f) / 64, v = (y + 0.5f) / 64;
            if ((u > 0.08f && u < 0.92f && v > 0.05f && v < 0.27f) || (u > 0.36f && u < 0.64f && v > 0.05f && v < 0.95f)) {
                m.at(x, y) = {0, 0, 0, 1};
            }
        }
    }
    return m;
}

bool circle_in(float x, float y) {
    return std::hypot(x - 12, y - 12) < 8.2f;
}
bool box_in(float x, float y) {
    return x > 3.8f && x < 20.2f && y > 3.5f && y < 20.2f;
}
bool letter_box_in(float x, float y) {
    return x > 6.2f && x < 17.8f && y > 5.8f && y < 18.2f;
}
bool bean_in(float x, float y) {
    return x > 7.5f && x < 16.5f && y > 6.5f && y < 17.5f && (x - 12) + (y - 12) < 6.5f;
}

const void* original(JKRArchive* arc, const char* name);

// One of the message glyphs, or false if a source glyph is missing.
bool build_glyph(JKRArchive* arc, const std::string& name, Image& out) {
    auto get = [&](const char* n, Image& img) {
        const void* res = original(arc, n);
        if (res == nullptr) {
            return false;
        }
        img = scale(decode(res), kGlyphScale);
        return true;
    };
    Image circle, box, src, src2;
    if (name == "font_02.bti" || name == "font_03.bti") {  // X / Y: the letter of the bean in a circle
        if (!get("font_00.bti", circle) || !get(name.c_str(), src)) {
            return false;
        }
        erase_interior(circle, circle_in);
        paste_mask(circle, letter_mask(src, bean_in), 7.5f, 6.5f, 16.5f, 17.5f);
        out = circle;
        return true;
    }
    if (name == "font_04.bti" || name == "font_05.bti" || name == "font_06.bti") {  // LT / RT / RB
        if (!get("font_06.bti", box)) {
            return false;
        }
        erase_interior(box, box_in);
        Image first, second;
        if (name == "font_06.bti") {
            if (!get("font_05.bti", src) || !get("font_01.bti", src2)) {
                return false;
            }
            first = letter_mask(src, letter_box_in);  // R
            second = letter_mask(src2, circle_in);    // B
        } else {
            if (!get(name.c_str(), src)) {
                return false;
            }
            first = letter_mask(src, letter_box_in);  // L or R
            second = t_mask();
        }
        paste_mask(box, first, 5.6f, 7, 11.8f, 17);
        paste_mask(box, second, 12.2f, 7, 18.4f, 17);
        out = box;
        return true;
    }
    if (name == "font_11.bti") {  // Start = Menu: three bars in the circle
        if (!get(name.c_str(), circle)) {
            return false;
        }
        erase_interior(circle, circle_in);
        for (int y = 0; y < circle.h; y++) {
            for (int x = 0; x < circle.w; x++) {
                const float u = (float)x / kGlyphScale, v = (float)y / kGlyphScale;
                if (u > 7.5f && u < 16.5f && (std::fabs(v - 8.7f) < 1 || std::fabs(v - 12) < 1 || std::fabs(v - 15.3f) < 1)) {
                    circle.at(x, y) = {0, 0, 0, 1};
                }
            }
        }
        out = circle;
        return true;
    }
    return false;
}

bool is_glyph_name(const char* name) {
    static const char* const kNames[] = {"font_02.bti", "font_03.bti", "font_04.bti",
                                         "font_05.bti", "font_06.bti", "font_11.bti"};
    for (const char* n : kNames) {
        if (std::strcmp(name, n) == 0) {
            return true;
        }
    }
    return false;
}

const RGBA kBlue = {0.12f, 0.45f, 0.86f, 1};
const RGBA kYellow = {1.0f, 0.78f, 0.0f, 1};
const RGBA kDark = {0.27f, 0.28f, 0.31f, 1};

struct Entry {
    std::string name;
    std::vector<uint8_t> timg;
};

std::vector<Entry>& cache() {
    static std::vector<Entry> s_cache;
    return s_cache;
}

thread_local bool tBypass = false;  // set while fetching the game's own textures

const void* original(JKRArchive* arc, const char* name) {
    if (arc == nullptr) {
        return nullptr;
    }
    tBypass = true;
    const void* res = arc->getResource('TIMG', name);  // by type, as the game looks them up
    tBypass = false;
    return res;
}

// Erases the Z baked into the Z pill: inside the pill, pale texels take the color of the body
// texel 12 texels to their left (keeps the grain).
void erase_pill_letter(Image& base) {
    for (int y = 4; y < base.h - 4; y++) {
        for (int x = 14; x < base.w - 14; x++) {
            RGBA& c = base.at(x, y);
            if (c.a > 0.5f && luma(c) > 0.42f) {
                c = base.at(x - 12, y);
            }
        }
    }
}

const void* build(JKRArchive* arc, const std::string& name) {
    Image img;
    if (name == "ba_base_01.bti") {
        img = Image(4, 4);  // the X/Y bean: hidden, the round background pane is the button
    } else if (name == "xbox_disc_x" || name == "xbox_disc_y") {
        const void* disc = original(arc, "ba_base_04.bti");  // A's disc
        if (disc == nullptr) {
            return nullptr;
        }
        img = scale(recolor(decode(disc), name == "xbox_disc_x" ? kBlue : kYellow), 2);
    } else if (name == "ba_base_z.bti") {
        const void* pill = original(arc, "ba_base_z.bti");
        const void* r = original(arc, "ba_r.bti");
        const void* b = original(arc, "ba_b.bti");
        if (pill == nullptr || r == nullptr || b == nullptr) {
            return nullptr;
        }
        Image base = recolor(decode(pill), kDark);
        erase_pill_letter(base);
        img = scale(base, 4);
        const Image gr = decode(r), gb = decode(b);
        const float h = img.h * 0.62f, w = h * 0.95f, y0 = (img.h - h) / 2;
        blit_glyph(img, gr, img.w / 2.0f - w * 0.98f, y0, w, h);
        blit_glyph(img, gb, img.w / 2.0f - w * 0.06f, y0, w, h);
    } else if (name == "ba_r.bti") {
        const void* r = original(arc, "ba_r.bti");
        if (r == nullptr) {
            return nullptr;
        }
        const Image gr = decode(r);
        // The action text ("Ramper") is drawn over the lower half of the R pill, as in the
        // original: keep the two letters smaller, in the upper right where they stay visible.
        img = Image(64, 64);
        blit_glyph(img, gr, 10, 0, 32, 44);
        blit_glyph(img, make_t(64, 10.0f), 29, -2, 36, 48);
    } else if (!build_glyph(arc, name, img)) {
        return nullptr;
    }
    cache().push_back({name, to_timg(img)});
    return cache().back().timg.data();
}

const void* lookup(JKRArchive* arc, const char* name) {
    for (Entry& e : cache()) {
        if (e.name == name) {
            return e.timg.data();
        }
    }
    return build(arc, name);
}

// --- Keyboard and mouse prompts ---

struct Font {
    std::vector<unsigned char> data;
    stbtt_fontinfo info{};
    bool ok = false;
};

const Font& label_font() {
    static Font f;
    static bool tried = false;
    if (tried) return f;
    tried = true;
    const char* windir = std::getenv("WINDIR");
    if (windir == nullptr) return f;
    for (const char* file : {"segoeuib.ttf", "arialbd.ttf"}) {
        const std::string path = std::string(windir) + "\\Fonts\\" + file;
        FILE* fp = std::fopen(path.c_str(), "rb");
        if (fp == nullptr) continue;
        std::fseek(fp, 0, SEEK_END);
        const long n = std::ftell(fp);
        std::fseek(fp, 0, SEEK_SET);
        f.data.assign(n > 0 ? (size_t)n : 0, 0);
        const size_t got = f.data.empty() ? 0 : std::fread(f.data.data(), 1, f.data.size(), fp);
        std::fclose(fp);
        if (got > 0 && got == f.data.size() &&
            stbtt_InitFont(&f.info, f.data.data(), stbtt_GetFontOffsetForIndex(f.data.data(), 0))) {
            f.ok = true;
            break;
        }
    }
    return f;
}

std::u32string utf8_decode(const std::string& s) {
    std::u32string out;
    for (size_t i = 0; i < s.size();) {
        const unsigned char c = (unsigned char)s[i];
        char32_t cp = c;
        int n = 1;
        if ((c >> 5) == 6) {
            cp = c & 0x1F, n = 2;
        } else if ((c >> 4) == 14) {
            cp = c & 0x0F, n = 3;
        } else if ((c >> 3) == 30) {
            cp = c & 0x07, n = 4;
        }
        for (int k = 1; k < n && i + k < s.size(); k++) {
            cp = (cp << 6) | ((unsigned char)s[i + k] & 0x3F);
        }
        out.push_back(cp);
        i += n;
    }
    return out;
}

// The mask's ink (alpha > 0.02) with one clear texel around; empty if there is none.
Image crop(const Image& m) {
    int x0 = m.w, y0 = m.h, x1 = 0, y1 = 0;
    for (int y = 0; y < m.h; y++) {
        for (int x = 0; x < m.w; x++) {
            if (m.at(x, y).a > 0.02f) {
                x0 = std::min(x0, x), y0 = std::min(y0, y), x1 = std::max(x1, x + 1), y1 = std::max(y1, y + 1);
            }
        }
    }
    if (x1 <= x0) return {};
    Image out(x1 - x0 + 2, y1 - y0 + 2);
    for (int y = y0; y < y1; y++) {
        for (int x = x0; x < x1; x++) {
            out.at(x - x0 + 1, y - y0 + 1) = m.at(x, y);
        }
    }
    return out;
}

bool font_has(const std::u32string& text) {
    const Font& f = label_font();
    for (char32_t c : text) {
        if (!f.ok || stbtt_FindGlyphIndex(&f.info, (int)c) == 0) return false;
    }
    return f.ok;
}

// The text as a white mask, cropped to its ink (empty without the font).
Image text_mask(const std::u32string& text, float px) {
    const Font& f = label_font();
    if (!f.ok || text.empty()) return {};
    const float sc = stbtt_ScaleForPixelHeight(&f.info, px);
    int asc, desc, gap;
    stbtt_GetFontVMetrics(&f.info, &asc, &desc, &gap);
    auto advance = [&](size_t i) {
        int adv, lsb;
        stbtt_GetCodepointHMetrics(&f.info, (int)text[i], &adv, &lsb);
        float a = adv * sc;
        if (i + 1 < text.size()) a += stbtt_GetCodepointKernAdvance(&f.info, (int)text[i], (int)text[i + 1]) * sc;
        return a;
    };
    float width = 0;
    for (size_t i = 0; i < text.size(); i++) width += advance(i);
    const int pad = 4;
    Image m((int)std::ceil(width) + 2 * pad, (int)std::ceil((asc - desc) * sc) + 2 * pad);
    const int baseline = pad + (int)std::lround(asc * sc);
    float pen = (float)pad;
    for (size_t i = 0; i < text.size(); i++) {
        int x0, y0, x1, y1;
        stbtt_GetCodepointBitmapBox(&f.info, (int)text[i], sc, sc, &x0, &y0, &x1, &y1);
        const int gw = x1 - x0, gh = y1 - y0;
        if (gw > 0 && gh > 0) {
            std::vector<unsigned char> buf((size_t)gw * gh);
            stbtt_MakeCodepointBitmap(&f.info, buf.data(), gw, gh, gw, sc, sc, (int)text[i]);
            const int ox = (int)std::lround(pen) + x0, oy = baseline + y0;
            for (int y = 0; y < gh; y++) {
                for (int x = 0; x < gw; x++) {
                    const int dx = ox + x, dy = oy + y;
                    if (dx < 0 || dy < 0 || dx >= m.w || dy >= m.h) continue;
                    RGBA& c = m.at(dx, dy);
                    c = {1, 1, 1, std::max(c.a, buf[(size_t)y * gw + x] / 255.0f)};
                }
            }
        }
        pen += advance(i);
    }
    return crop(m);
}

// A mouse seen from above (white mask): its outline, the line between the buttons and the wheel;
// `lit` (1 left, 2 middle, 3 right) is filled.
Image mouse_mask(int lit) {
    const int W = 64, H = 96;
    Image m(W, H);
    const float cx = W / 2.0f, cy = H / 2.0f, hw = W / 2.0f - 3, hh = H / 2.0f - 3, r = hw * 0.95f;
    const float split = H * 0.42f, stroke = 6.0f;
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            const float px = x + 0.5f, py = y + 0.5f;
            const float qx = std::fabs(px - cx) - (hw - r), qy = std::fabs(py - cy) - (hh - r);
            const float d = std::hypot(std::max(qx, 0.0f), std::max(qy, 0.0f)) + std::min(std::max(qx, qy), 0.0f) - r;
            float a = std::clamp(0.5f - (std::fabs(d + stroke / 2) - stroke / 2), 0.0f, 1.0f);  // outline
            const bool inside = d < -stroke / 2;
            if (inside) {
                const bool top = py < split;
                if (top && std::fabs(px - cx) < stroke * 0.45f) a = 1;      // between the buttons
                if (std::fabs(py - split) < stroke * 0.45f) a = 1;         // under them
                if (top && ((lit == 1 && px < cx) || (lit == 3 && px > cx))) a = 1;
                const float wheelW = lit == 2 ? 9.0f : 4.5f;
                if (std::fabs(px - cx) < wheelW && py > split * 0.22f && py < split * 0.78f) a = 1;
            }
            m.at(x, y) = {1, 1, 1, a};
        }
    }
    return m;
}

// Four arrows in a cross (the arrow keys / D-pad).
Image arrows_mask() {
    const int S = 80;
    Image m(S, S);
    auto tri = [](float px, float py, float ax, float ay, float bx, float by, float cx, float cy) {
        const float d1 = (px - bx) * (ay - by) - (ax - bx) * (py - by);
        const float d2 = (px - cx) * (by - cy) - (bx - cx) * (py - cy);
        const float d3 = (px - ax) * (cy - ay) - (cx - ax) * (py - ay);
        return !((d1 < 0 || d2 < 0 || d3 < 0) && (d1 > 0 || d2 > 0 || d3 > 0));
    };
    for (int y = 0; y < S; y++) {
        for (int x = 0; x < S; x++) {
            const float px = x + 0.5f, py = y + 0.5f;
            const bool in = tri(px, py, 40, 2, 27, 26, 53, 26) || tri(px, py, 40, 78, 27, 54, 53, 54) ||
                            tri(px, py, 2, 40, 26, 27, 26, 53) || tri(px, py, 78, 40, 54, 27, 54, 53);
            m.at(x, y) = {1, 1, 1, in ? 1.0f : 0.0f};
        }
    }
    return m;
}

struct KeyLabel {
    int mouse = 0;         // 1 left, 2 middle, 3 right: a mouse
    std::u32string text;   // else this text
    bool valid() const { return mouse != 0 || !text.empty(); }
};

// How a key (controls.ini name) is shown on a button: short French names for the long ones.
KeyLabel key_label(const std::string& name) {
    KeyLabel l;
    std::string up = name;
    for (char& c : up) c = (char)std::toupper((unsigned char)c);
    static const struct {
        const char* name;
        const char* text;
    } kShort[] = {
        {"SPACE", "Esp"},     {"LEFT SHIFT", "Maj"},    {"RIGHT SHIFT", "Maj"},  {"LEFT CTRL", "Ctrl"},
        {"RIGHT CTRL", "Ctrl"}, {"LEFT ALT", "Alt"},    {"RIGHT ALT", "AltGr"},  {"RETURN", "Entr"},
        {"KEYPAD ENTER", "Entr"}, {"TAB", "Tab"},       {"BACKSPACE", "Ret"},    {"CAPSLOCK", "Verr"},
        {"ESCAPE", "\xC3\x89" "chap"}, {"DELETE", "Suppr"}, {"INSERT", "Inser"},  {"HOME", "D\xC3\xA9" "b"},
        {"END", "Fin"},       {"PAGEUP", "PgPr"},       {"PAGEDOWN", "PgSv"},    {"MOUSE_X1", "M4"},
        {"MOUSE_X2", "M5"},   {"UP", "\xE2\x86\x91"},   {"DOWN", "\xE2\x86\x93"}, {"LEFT", "\xE2\x86\x90"},
        {"RIGHT", "\xE2\x86\x92"},
    };
    if (up == "MOUSE_LEFT") {
        l.mouse = 1;
    } else if (up == "MOUSE_MIDDLE") {
        l.mouse = 2;
    } else if (up == "MOUSE_RIGHT") {
        l.mouse = 3;
    } else if (!name.empty()) {
        std::string text = up.rfind("KEYPAD ", 0) == 0 ? name.substr(7) : name;
        for (const auto& s : kShort) {
            if (up == s.name) text = s.text;
        }
        l.text = utf8_decode(text);
        if (l.text.size() > 5) l.text.resize(4);
    }
    return l;
}

Image label_mask(const KeyLabel& l) {
    return l.mouse != 0 ? mouse_mask(l.mouse) : text_mask(l.text, 96.0f);
}

// Draws the white mask into dst, fitted (aspect kept) and centered in the box, in `fill`, with an
// `edge` px wide outline in `edgeColor` (none when 0).
void draw_mask(Image& dst, const Image& mask, float bx, float by, float bw, float bh, RGBA fill, RGBA edgeColor,
               float edge) {
    if (mask.w == 0 || mask.h == 0) return;
    const float s = std::min(bw / mask.w, bh / mask.h);
    const float w = mask.w * s, h = mask.h * s, ox = bx + (bw - w) / 2, oy = by + (bh - h) / 2;
    auto alpha = [&](float x, float y) {
        const float u = (x - ox) / s, v = (y - oy) / s;
        if (u < 0 || v < 0 || u > mask.w || v > mask.h) return 0.0f;
        return mask.sample(u, v).a;
    };
    const int xa = std::max(0, (int)(ox - edge - 1)), xb = std::min(dst.w, (int)std::ceil(ox + w + edge + 1));
    const int ya = std::max(0, (int)(oy - edge - 1)), yb = std::min(dst.h, (int)std::ceil(oy + h + edge + 1));
    for (int y = ya; y < yb; y++) {
        for (int x = xa; x < xb; x++) {
            const float px = x + 0.5f, py = y + 0.5f;
            const float a = alpha(px, py);
            if (edge > 0) {
                float o = a;
                for (float rad : {edge * 0.5f, edge}) {
                    for (int k = 0; k < 16 && o < 1; k++) {
                        const float ang = k * 0.39269908f;
                        o = std::max(o, alpha(px + std::cos(ang) * rad, py + std::sin(ang) * rad));
                    }
                }
                dst.at(x, y) = over(dst.at(x, y), RGBA{edgeColor.r, edgeColor.g, edgeColor.b, o * edgeColor.a});
            }
            dst.at(x, y) = over(dst.at(x, y), RGBA{fill.r, fill.g, fill.b, a * fill.a});
        }
    }
}

const RGBA kWhite = {1, 1, 1, 1};
const RGBA kEdge = {0.07f, 0.07f, 0.09f, 0.85f};

// The controls.ini lines of the HUD buttons, in PcKeyIcon order.
const char* const kButtonKeys[] = {"key_a", "key_b", "key_x", "key_y", "key_z", "key_r"};

const void* cached(const std::string& id) {
    for (Entry& e : cache()) {
        if (e.name == id) return e.timg.data();
    }
    return nullptr;
}

const void* store(const std::string& id, const Image& img) {
    cache().push_back({id, to_timg(img)});
    return cache().back().timg.data();
}

// The message glyph `name` as a keycap with its key, or NULL (not a button glyph, unbound key, no
// font). The C-stick is the mouse, the D-pad the arrows, the stick the four move keys.
const void* keyboard_glyph(JKRArchive* arc, const char* name) {
    if (std::strncmp(name, "font_", 5) != 0) return nullptr;
    static const struct {
        const char* name;
        const char* key;
    } kGlyphs[] = {
        {"font_00.bti", "key_a"}, {"font_01.bti", "key_b"}, {"font_02.bti", "key_x"}, {"font_03.bti", "key_y"},
        {"font_04.bti", "key_l"}, {"font_05.bti", "key_r"}, {"font_06.bti", "key_z"}, {"font_11.bti", "key_start"},
        {"font_09.bti", nullptr}, {"font_08.bti", nullptr}, {"font_07_01.bti", nullptr},
    };
    const char* key = nullptr;
    bool found = false;
    for (const auto& g : kGlyphs) {
        if (std::strcmp(name, g.name) == 0) {
            key = g.key;
            found = true;
        }
    }
    if (!found || !label_font().ok) return nullptr;

    std::string id = std::string("kb:") + name + ":";
    KeyLabel label;
    bool cluster = false;
    std::u32string keys[4];  // stick: up, left, down, right
    if (key != nullptr) {
        const std::string k = pc_kbm_first_key(key);
        label = key_label(k);
        if (!label.valid()) return nullptr;
        id += k;
    } else if (std::strcmp(name, "font_07_01.bti") == 0) {
        const char* const kMove[] = {"key_stick_up", "key_stick_left", "key_stick_down", "key_stick_right"};
        cluster = true;
        for (int i = 0; i < 4; i++) {
            const std::string k = pc_kbm_first_key(kMove[i]);
            keys[i] = key_label(k).text;
            cluster = cluster && keys[i].size() == 1;
            id += k + ",";
        }
    }
    if (const void* t = cached(id)) return t;

    Image mask;
    if (key != nullptr) {
        mask = label_mask(label);
    } else if (std::strcmp(name, "font_09.bti") == 0) {
        mask = mouse_mask(0);
        label.mouse = 1;  // (drawn in a circle)
    } else if (cluster) {  // Z over Q S D, like the keys
        const Image top = text_mask(keys[0], 96.0f);
        const Image bottom = text_mask(keys[1] + U" " + keys[2] + U" " + keys[3], 96.0f);
        if (top.w == 0 || bottom.w == 0) return nullptr;
        mask = Image(std::max(top.w, bottom.w), top.h + bottom.h + 6);
        for (int y = 0; y < top.h; y++) {
            for (int x = 0; x < top.w; x++) mask.at(x + (mask.w - top.w) / 2, y) = top.at(x, y);
        }
        for (int y = 0; y < bottom.h; y++) {
            for (int x = 0; x < bottom.w; x++) mask.at(x + (mask.w - bottom.w) / 2, y + top.h + 6) = bottom.at(x, y);
        }
    } else {
        mask = arrows_mask();
    }
    if (mask.w == 0) return nullptr;

    // A mouse goes in the circle glyph, keys in the box glyph (a keycap).
    const bool round = label.mouse != 0;
    const void* res = original(arc, round ? "font_00.bti" : "font_06.bti");
    if (res == nullptr) return nullptr;
    Image img = scale(decode(res), kGlyphScale);
    if (round) {
        erase_interior(img, circle_in);
    } else {
        erase_interior(img, box_in);
    }
    const float S = (float)kGlyphScale;
    const float b0 = round ? 6.5f : 5.2f, b1 = round ? 17.5f : 18.8f;
    draw_mask(img, mask, b0 * S, b0 * S, (b1 - b0) * S, (b1 - b0) * S, RGBA{0, 0, 0, 1}, RGBA{}, 0.0f);
    return store(id, img);
}

}  // namespace

unsigned pc_button_icon_keys_state() {
    if (!pc_input_key_prompts() || !label_font().ok) return 0;
    unsigned h = 2166136261u;
    for (const char* k : kButtonKeys) {
        for (char c : pc_kbm_first_key(k)) h = (h ^ (unsigned char)c) * 16777619u;
        h = (h ^ '|') * 16777619u;
    }
    for (char c : pc_kbm_first_key("key_l")) h = (h ^ (unsigned char)c) * 16777619u;  // (the menu's L glyph)
    return h | 1;
}

void* pc_button_icon_key_glyph(JKRArchive* arc, const char* name) {
    return (void*)keyboard_glyph(arc, name);
}

void* pc_button_icon_key_badge(int button, float* aspect) {
    *aspect = 1.0f;
    if (button < 0 || button >= (int)(sizeof(kButtonKeys) / sizeof(kButtonKeys[0]))) return nullptr;
    const std::string k = pc_kbm_first_key(kButtonKeys[button]);
    const KeyLabel label = key_label(k);
    if (!label.valid()) return nullptr;
    const Image mask = label_mask(label);
    if (mask.w == 0) return nullptr;
    // A keycap 64 texels high: a dark rounded square (wider for a long name), a pale rim, the key
    // in white.
    const int H = 64, pad = 13;
    const float inner = (float)(H - 2 * pad);
    const float labelW = std::min(inner * mask.w / mask.h, inner * 3.2f);
    const int W = std::max(H, (int)std::ceil((labelW + 2 * pad) / 4.0f) * 4);
    *aspect = (float)W / H;
    const std::string id = "kbbadge:" + k;
    if (const void* t = cached(id)) return (void*)t;
    Image img(W, H);
    const float r = 15.0f, rim = 3.5f;
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            const float px = x + 0.5f, py = y + 0.5f;
            const float qx = std::fabs(px - W / 2.0f) - (W / 2.0f - 2 - r), qy = std::fabs(py - H / 2.0f) - (H / 2.0f - 2 - r);
            const float d = std::hypot(std::max(qx, 0.0f), std::max(qy, 0.0f)) + std::min(std::max(qx, qy), 0.0f) - r;
            const float a = std::clamp(0.5f - d, 0.0f, 1.0f);
            const float body = std::clamp(0.5f - (d + rim), 0.0f, 1.0f);  // inside the rim
            const float shade = 0.16f - 0.06f * py / H;                    // a little lighter at the top
            RGBA c{0.86f, 0.88f, 0.92f, a};
            c = RGBA{c.r + (shade - c.r) * body, c.g + (shade - c.g) * body, c.b + (shade + 0.03f - c.b) * body,
                     a * (0.95f - 0.07f * body)};
            img.at(x, y) = c;
        }
    }
    draw_mask(img, mask, (W - labelW) / 2.0f, (float)pad, labelW, inner, kWhite, RGBA{}, 0.0f);
    return (void*)store(id, img);
}

void* pc_button_icon_key_pill(JKRArchive* arc) {
    const bool xbox = pc_controls_xbox_icons();
    const std::string id = std::string("kbpill:") + (xbox ? "x" : "g");
    if (const void* t = cached(id)) return (void*)t;
    const void* pill = original(arc, "ba_base_z.bti");
    if (pill == nullptr) return nullptr;
    Image base = decode(pill);
    if (xbox) base = recolor(base, kDark);
    erase_pill_letter(base);
    return (void*)store(id, scale(base, 2));
}

void* pc_button_icon_blank() {
    if (const void* t = cached("kbblank")) return (void*)t;
    return (void*)store("kbblank", Image(8, 8));
}

void* pc_button_icon_override(JKRArchive* arc, const char* path) {
    if (tBypass || path == nullptr) {
        return nullptr;
    }
    const char* slash = std::strrchr(path, '/');
    const char* name = slash != nullptr ? slash + 1 : path;
    if (pc_input_key_prompts()) {
        if (const void* key = keyboard_glyph(arc, name)) {
            return (void*)key;
        }
    }
    if (!pc_controls_xbox_icons()) {
        return nullptr;
    }
    if (std::strcmp(name, "ba_base_01.bti") != 0 && std::strcmp(name, "ba_base_z.bti") != 0 &&
        std::strcmp(name, "ba_r.bti") != 0 && !is_glyph_name(name)) {
        return nullptr;
    }
    return (void*)lookup(arc, name);
}

void* pc_button_icon_texture(JKRArchive* arc, const char* name) {
    if (!pc_controls_xbox_icons()) {
        return nullptr;
    }
    return (void*)lookup(arc, name);
}
