// Smoke test for the PC port: Aurora window + disc access + JSystem archive loading.
// Usage: wwpc_smoke [path/to/GZLP01.iso]
#include <aurora/aurora.h>
#include <aurora/dvd.h>
#include <aurora/event.h>
#include <aurora/main.h>
#include <dolphin/dvd.h>
#include <dolphin/gx.h>
#include <dolphin/os.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "helpers/endian.h"
#include "pc/crash_handler.h"
#include "JSystem/JKernel/JKRArchive.h"
#include "JSystem/JKernel/JKRExpHeap.h"
#include "JSystem/JUtility/JUTTexture.h"

static void log_callback(AuroraLogLevel level, const char* module, const char* message,
                         unsigned int len) {
    static const char* names[] = {"DEBUG", "INFO", "WARNING", "ERROR", "FATAL"};
    FILE* out = level >= LOG_ERROR ? stderr : stdout;
    std::fprintf(out, "[%s: %s] %.*s\n", names[level], module, (int)len, message);
    if (level == LOG_FATAL) {
        std::fflush(out);
        std::abort();
    }
}

// Reads the RARC header of an archive straight through the DVD API.
static bool check_archive(const char* path) {
    DVDFileInfo info;
    if (!DVDOpen(path, &info)) {
        std::printf("DVDOpen(%s) failed\n", path);
        return false;
    }
    alignas(32) static u8 header[0x40];
    s32 read = DVDReadPrio(&info, header, sizeof(header), 0, 2);
    DVDClose(&info);
    if (read != (s32)sizeof(header)) {
        std::printf("DVDRead(%s) returned %d\n", path, read);
        return false;
    }
    u32 magic = be32(*(u32*)header);
    u32 size = be32(*(u32*)(header + 4));
    std::printf("%s: magic=%.4s size=%u bytes, disc length=%u\n", path, (char*)header, size,
                info.length);
    return magic == 'RARC';
}

// Draws a texture as a screen-space quad in a 640x480 GameCube-style ortho view.
static void draw_texture(JUTTexture& tex, f32 x, f32 y, f32 w, f32 h) {
    Mtx44 proj;
    C_MTXOrtho(proj, 0.0f, 480.0f, 0.0f, 640.0f, 0.0f, 1.0f);
    GXSetProjection(proj, GX_ORTHOGRAPHIC);
    Mtx ident;
    C_MTXIdentity(ident);
    GXLoadPosMtxImm(ident, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXSetViewport(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    GXSetScissor(0, 0, 640, 480);

    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);

    GXSetNumChans(0);
    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    GXSetTevOp(GX_TEVSTAGE0, GX_REPLACE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetCullMode(GX_CULL_NONE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);

    tex.load(GX_TEXMAP0);

    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32(x, y, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(x + w, y, 0.0f);
    GXTexCoord2f32(1.0f, 0.0f);
    GXPosition3f32(x + w, y + h, 0.0f);
    GXTexCoord2f32(1.0f, 1.0f);
    GXPosition3f32(x, y + h, 0.0f);
    GXTexCoord2f32(0.0f, 1.0f);
    GXEnd();
}

int main(int argc, char* argv[]) {
    pc_install_crash_handler();
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const char* iso = argc > 1 ? argv[1] : "orig/GZLP01/GZLP01.iso";

    AuroraConfig config{};
    config.appName = "Wind Waker PC (smoke test)";
    config.logCallback = &log_callback;
    config.mem1Size = 64 * 1024 * 1024;  // Emulated MEM1 (the arena JKRHeap lives in).
    config.mem2Size = 16 * 1024 * 1024;  // Emulated ARAM.
    AuroraInfo info = aurora_initialize(argc, argv, &config);
    OSInit();  // Sets up the arena (Aurora's emulated MEM1) that JKRHeap::initArena carves up.

    // The game calls GXInit through JFWSystem/JUTVideo; it sets up the default GX state.
    alignas(32) static u8 fifo[0x10000];
    GXInit(fifo, sizeof(fifo));

    if (!aurora_dvd_open(iso)) {
        std::printf("Could not open disc image %s\n", iso);
        aurora_shutdown();
        return 1;
    }
    DVDInit();

    bool ok = check_archive("/res/Object/System.arc") && check_archive("/res/Object/Logo.arc");
    std::printf("Disc check: %s\n", ok ? "OK" : "FAILED");

    // JSystem side: root heap, then the real JKRArchive loader on Logo.arc.
    JKRExpHeap* root = JKRExpHeap::createRoot(1, false);
    JKRHeap* heap = JKRExpHeap::create(16 * 1024 * 1024, root, false);
    heap->becomeCurrentHeap();
    std::printf("JKR root heap %p, game heap %p, free %u\n", (void*)root, (void*)heap,
                (u32)heap->getFreeSize());

    JKRArchive* arc = JKRArchive::mount("/res/Object/Logo.arc", JKRArchive::MOUNT_MEM, heap,
                                        JKRArchive::MOUNT_DIRECTION_HEAD);
    JUTTexture* logo = nullptr;
    if (arc == nullptr) {
        std::printf("JKRArchive::mount failed\n");
        ok = false;
    } else {
        std::printf("Logo.arc mounted: %u files\n", arc->countFile());
        // dRes_INDEX_LOGO_BTI_NINTENDO_376X104_e
        // (getIdxResource isn't decompiled yet; read the file by index into our own buffer.)
        static u8* buf = (u8*)JKRAllocFromHeap(heap, 0x40000, 32);
        ResTIMG* timg = arc->readIdxResource(buf, 0x40000, 3) ? (ResTIMG*)buf : nullptr;
        if (timg != nullptr) {
            std::printf("nintendo logo: %ux%u format %u\n", (u32)timg->width, (u32)timg->height,
                        timg->format);
            logo = new JUTTexture(timg, 0);
        } else {
            std::printf("readIdxResource(3) failed\n");
            ok = false;
        }
    }

    bool exiting = false;
    int frames = 0;
    while (!exiting) {
        const AuroraEvent* event = aurora_update();
        while (event != nullptr && event->type != AURORA_NONE) {
            if (event->type == AURORA_EXIT) {
                exiting = true;
            }
            ++event;
        }
        if (!aurora_begin_frame()) {
            continue;
        }
        // Sea blue, so it's obvious the GX path works.
        GXSetCopyClear(GXColor{0x10, 0x50, 0x90, 0xFF}, GX_MAX_Z24);
        if (logo != nullptr) {
            // Same spot as d_s_logo.cpp: dDlst_2D_c(timg, 133, 170, 0).
            draw_texture(*logo, 133.0f, 170.0f, 376.0f, 104.0f);
        }
        aurora_end_frame();
        if (getenv("WWPC_SMOKE_FRAMES") && ++frames >= atoi(getenv("WWPC_SMOKE_FRAMES"))) {
            exiting = true;
        }
    }

    aurora_shutdown();
    return ok ? 0 : 1;
}
