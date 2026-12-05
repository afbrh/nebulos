
## Shadow light-matrix read-back (2026-11-23, commit c0e8301 in smorecomp-src)
LARECOMP_SVP_READBACK=<n> copies the 0x470-byte shadow cb4 each n-th present and logs rows 0-3,9-11,40-43,62-63.
Findings: scale ~0.060-0.062/world unit (texel ~0.032 units, ortho ~+-16.7), stable at idle; translation (rows 0/1 elem 3) drifts
sub-texel (~1.5 texels) frame to frame even with static view and is NOT texel-quantised. The 1x1x1 computes (cs_3a4701000/05000/09000/0d000)
are camera projection builders (tan/cos/sin, near/far); no floor/round/snap, no fp16 on the matrix path. Cause of shimmer NOT confirmed;
unsnapped shadow frustum is the leading, unproven suspect (game does it itself, or the fit input drifts). Shipped state stays shared-v5.

## Shadow texel snap test (2026-11-24, smorecomp-src 77209c5 + follow-up)
The shadow cb4 (0x470 B at g_svp_addr) is GPU-written: the CPU sees identity at bind time. Shadow VS reads rows 0/1 col 3 as translation (clip, 2/1024 per texel); receivers (FS) use a different cb4 copy, rows 42/43 col 3 (uv, 1/1024).
LARECOMP_EOW_SHADOW_SNAP=1 (default OFF) rounds both in the translated shaders (VS only when cb4[3]==(0,0,0,1)). Same spot A/B (snoffb1.png vs snon1.png, crops crop-*.png): the light-green 2-4 px blocks INSIDE shadowed grass (tree/house shadows) and on bushes are unchanged. Drift is NOT the cause. Next suspect: shadow-map holes/caster side (tree canopy alpha casters, indirect draws) or receiver depth ref (cb4[58], r39); try a shadow-map dump at the bad spot.

## ROOT CAUSE of the sparkle / green blocks FOUND + FIXED (2026-11-24, shared-v6)
- Shadow map at the bad spot is clean (pass_017/018 of passes_sm; Laplacian: only edges). Snap of the light translation: no effect. LARECOMP_EOW_SHADOW_FORCE (0 = all shadowed, 1 = all lit): FORCE=0 makes bright dots on EVERY lit surface, FORCE=1 hides them: the dots are not the shadow compare.
- LARECOMP_SHADER_SUBST on ccc072fb (stone/roof/wall shader; grass/bushes use others): magenta probe showed which pixels; skipping the LIGHT LOOP removed the dots (fb.png); safe divisions and LOD 0 did not (fc, fd); tinting the loop's light types (fe.png) showed type-1 lights hitting sparse pixels; replacing the warp's light-mask union with the lane's own mask removed them (ff.png).
- Cause: the lit shaders OR-reduce a light bitmask over the warp (SHFL.BFLY, full-warp path) and in the partial-warp path chain it with SHFL.IDX using lane numbers 0..31. The Adreno subgroup is 64/128 lanes wide: subgroupShuffle(x, i) takes the subgroup's lane, so lanes >= 32 read the FIRST 32 lanes' masks = random lights per pixel. Fix: shfl_idx = subgroupShuffle(x, (id & ~31) | (i & 31)); up/down clamped to the 32-lane slice (translate.c, game 106 only). Bad spot after the fix: fix5.png (clean) vs snoffb1.png (before).
- Not touched: other games (their SHFL users may have the same issue on 64/128-lane subgroups; EoW-gated on purpose).

## The purple rift effect (2026-11-24, shared-v7)
- What it is: Castle Town's rift ("other dimension") spreading over a house: a dark purple void with a glowing outline. Shown before as a pixelated purple dotted outline + horizontal black stripes on the house front and the ground (user-shimmer-bad-purplezoom.png, pq2.png, start0.png). After: stencil1.png.
- Cause: the effect is a screen-space decal (fs 44b584f0d922d49d, code 3a46f5000, box mesh, reads the scene depth through t0/t2 and the STENCIL plane through t1 = the same D24S8 texture with depth/stencil mode STENCIL). The shader takes t[0] as the raw stencil byte and tests bits 5 and 6 (R2P mask 0x60) = "rift-marked object". Our sampled views always used the depth aspect (ds_mode was stored but never used), so those bits were the low mantissa bits of the depth float: row-to-row noise = stripes + a broken outline, and the G-buffer decal mask stayed striped (pass_025 of passes_pk).
- Fix: exec.c stencil mirror (R8_UINT image, vkCmdCopyImageToBuffer of the stencil aspect + BufferToImage, bound in place of the depth view; the shader keeps its float sampler, a UINT texel arrives as raw bits). EoW only.
- Ruled out on the way: EQUAL-depth tolerance (LARECOMP_VK_EQUAL_TOL), in-place depth reads (LARECOMP_FEEDBACK_ALWAYS), texel-exact depth fetch (subst-d1), warp ops (VOTE/ballot/lane-id are already per 32-lane slice; subgroupAll/Any are not used by any EoW shader dumped).
- Note: the autosave slot the harness loads moved to the rift house during these runs (the game autosaves); eow-research/ab.sh loads it and shoots after 40 s.

## Start screen crop (2026-11-24, shared-v8)
- The "Press Any Button" screen is the only screen whose scene passes are exactly 1920x1080 (title passes 002-004/008-009 in passes_title; file select 1600x276, save list 1900x968, world 1408x792). It is drawn as a 16:9 band (rows 0.125..0.875) inside the 1920x1440 4:3 frame. Before: tl-a0.png; after: tc-title1.png / v8-title.png.
- exec.c begin_pass marks a frame with a 1920x1080 pass; vk_eow_title_screen() is true while they keep coming and latches off for good (title over / world scene). widescreen_present_crop sets crop uv (0.125, 0.125, 0.75, 0.75). Scripts: tl.sh (cold start + shots), tldump.sh (debug frame at the start screen).
- Not tested: new-game opening cutscene, returning to the title from the game menu (it would stay 16:9 after the latch), loading screens between areas (the latch is off by then), other languages / other 16:9-target screens before the title.
