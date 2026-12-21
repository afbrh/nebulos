#!/bin/bash
# Builds libnescore.a (NESRecomp's cycle-accurate machine on its interpreter + nb_nes.c) for the iOS simulator and the iPhone.
# Needs ../smb1-src/nesrecomp (the engine; any of the NES port checkouts has it). Output: nescore/build/<sim|device>/libnescore.a
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"; R="$HERE/../../smb1-src/nesrecomp"; C="$R/runner/cyc"; P="$R/external/shared-cores/recomp-persistence-core"
SRCS="$C/cpu6502.c $C/cpu6502_interp.c $C/hw_machine.c $C/hw_mapper.c $C/hw_fds.c $C/hw_fds_audio.c $C/hw_fds_hle.c $C/vendor/emu2413/emu2413.c $C/hw_ppu.c $C/hw_apu.c $C/hw_palette.c
 $C/cyc_trace.c $C/cyc_ring.c $C/cyc_run.c $C/cyc_ramview.c $C/cyc_hooks.c $C/cyc_mod.c $C/cyc_state.c $C/cyc_native_none.c $R/runner/src/mod_function_hooks.c $R/runner/src/mod_savestate.c
 $R/runner/src/rollback/nes_session_config.c $P/src/atomic_file.c $HERE/nb_nes.c"
for T in sim device; do
  SDK=iphonesimulator; [ $T = device ] && SDK=iphoneos
  MIN=-mios-version-min=17.0; [ $T = sim ] && MIN=-mios-simulator-version-min=17.0
  B="$HERE/build/$T"; rm -rf "$B"; mkdir -p "$B/o"
  for f in $SRCS; do
    xcrun --sdk $SDK clang -arch arm64 $MIN -O2 -w -I"$C" -I"$C/../include" -I"$R/common" -I"$R" -I"$P/include" -I"$P/src" -c "$f" -o "$B/o/$(basename $f .c).o"
  done
  printf '_nbn_open\n_nbn_close\n_nbn_error\n_nbn_width\n_nbn_height\n_nbn_fps\n_nbn_run_frame\n_nbn_audio\n_nbn_save_state\n_nbn_load_state\n_nbn_flush_save\n' > "$B/exports.txt"
  xcrun --sdk $SDK ld -r -arch arm64 -exported_symbols_list "$B/exports.txt" -o "$B/nescore.o" "$B"/o/*.o
  libtool -static -o "$B/libnescore.a" "$B/nescore.o" 2>/dev/null
  echo "built $B/libnescore.a"
done
