# Nebulos on Linux: scope (2026-12-07)

Question: could Nebulos stop being an Android app and become a Linux OS that runs directly on the Retroid Pocket Nova?

## What is known about the Nova

Read from the device: Retroid Pocket Nova, QCS8550 (Snapdragon 8 Gen 2 family, platform `kalama`, SM8550), Android 13, kernel 5.15,
bootloader already unlocked (`ro.boot.flash.locked=0`, verified boot state orange, `vbmeta.device_state=unlocked`, `ro.oem_unlock_supported=1`).

Second-hand, from articles and wiki pages (not checked on the device):
- ROCKNIX (a Linux handheld distribution) lists SM8550 devices (AYN Odin 2 family, Thor, Retroid Pocket 6) and has a wiki page for the **Retroid Pocket Nova**. The page looks templated from the Pocket 6 / Odin 2 pages, so its feature table is not a Nova-specific test.
- ROCKNIX install on SM8550: write the image to a microSD, boot Android, copy the bootloader folder (OpenABL) to internal storage, run `backup_abl.sh` then `flash_abl.sh` as root, then pick Linux in the bootloader menu (hold Volume Down at power-on). Going back: set boot mode to Android, or `restore_backup.sh`. It is described as early / experimental; two bricks (Pocket EVO, AYN Thor) are reported in user comments, both recovered (QDL / fastboot).
- On 2026-10-20 Retroid announced mainline Linux support for the Pocket 6, Nova and Duo: kernel `RetroidPocket/linux` branch `retroidpocket/v7.3`, plus audio topology and UCM config repos. Reported working: panel, touch, gamepad, audio, Wi-Fi / Bluetooth (WCN7850), GPU, video decode / encode, USB-C DisplayPort, UFS, microSD, fan. No distribution image, installer or boot instructions were published, and it is "downstream" (Retroid's own branch), not upstream.
- ROCKNIX has no true suspend (it uses "fake suspend"), and Eden / GameNative are not available on it.

## Route A: ROCKNIX on the Nova (the quick test)

Purpose: learn, in a few days, how well Linux actually runs on this hardware, and how fast the GPU is against Android, with an installer other people already use.

| Phase | Work | Done when | Risk |
|---|---|---|---|
| 0 Prepare | Download the stock Nova firmware image and note the recovery route (fastboot, EDL / QDL tools). Back up the stock ABL and the key partitions with the ROCKNIX scripts. Confirm we can run scripts as root on the Nova. Back up `_nebulos` (done: `_backup_nova_before_reset_2026-12-07`). | Recovery path written down and tested up to the point of flashing | Low |
| 1 Boot | Image a microSD with the SM8550 nightly, copy OpenABL, flash, boot Linux. | ROCKNIX reaches EmulationStation on the Nova | Medium: a bad ABL flash can need fastboot / EDL recovery |
| 2 Hardware report | Check display, touch, sticks and buttons, audio, Wi-Fi, Bluetooth, brightness, sleep (fake suspend), battery and charging, fan, USB-C, temperature. | A table: works / partly / broken, per item | None |
| 3 Performance | Run a GPU / CPU benchmark and the games ROCKNIX already ships (Azahar), then a few of our cores rebuilt for Linux aarch64 (candidates: zelda3, smw, supermetroid, Ship of Harkinian, the NES recomps) against the same game on Android. | Frame rates side by side | None |

Time: phases 0–2 about 1–2 days, phase 3 about 3–5 days. Android stays installed throughout (boot mode switch).

Go / no-go after Route A: if display, input, audio and sleep are good and Turnip performance is within about 10% of Android, Route B is worth doing.

## Route B: our own Nebulos image on Retroid's kernel

Only after Route A. Instead of ROCKNIX, a small purpose-built system:

1. **Boot test (RAM only, nothing flashed):** build `RetroidPocket/linux` v7.3 for arm64 (Docker / Linux VM on the Mac), pack it with a Nova device tree and a minimal initramfs (busybox, Mesa Turnip, SDL, a test program), and start it with `fastboot boot`. Success: panel lit, touch and buttons read, GPU renders a Vulkan test. Nothing on the Nova is changed; a power cycle returns to Android. About 2–4 days (first build of a kernel for this board is the unknown).
2. **Root file system on the microSD** (Buildroot or Debian arm64): the kernel from step 1, audio topology and UCM files, firmware blobs, Wayland compositor (Sway or cage), then a Nebulos launcher. 1–2 weeks to something bootable that runs one game.
3. **Nebulos frontend rewrite:** the game grid, settings, Accreator sync target (Accreator currently pushes through adb to Android folders; a Linux target needs a different transfer, e.g. SSH / rsync over USB or Wi-Fi). 2–4 weeks.
4. **Cores:** port in order of cost. Cheap: native recomps and ports that build on desktop Linux (zelda3, smw, supermetroid, Ship, NES / GB recomps, sm64, Azahar). Expensive: everything on the Odyssey runtime (Switch games: Dread, Odyssey, Wonder, Link's Awakening, ...) and the Wii / GameCube / PS2 recomps, which assume Android's runtime pieces. A Linux version of the shared Switch runtime is the largest single task (several weeks, uncertain).
5. **Polish and risk:** sleep and battery (ROCKNIX itself has only fake suspend), charging when off, updates, recovery path for other users.

Rough total for a daily-driver Nebulos OS with most current games: 3–6 months of focused work. A smaller first target (boots to the game list and runs the desktop-style cores) is realistic in about 4–6 weeks.

## Recommendation

1. Do Route A phases 0–3 first. It is mostly reversible, uses a tested installer, and answers the performance and hardware questions with data.
2. If it passes, do the Route B RAM-only boot test, then decide between "Nebulos as a launcher on ROCKNIX" and "our own image".
3. Keep the Android app as the supported product the whole time; nothing in either route needs us to stop shipping it.

## Open questions

- Can we run scripts as root on the Nova's Android (needed for `flash_abl.sh`)? If not, the same step can be done from fastboot with the unlocked bootloader.
- Is the stock Nova firmware package available for recovery? Check before any flashing.
- Does the Nova's Android allow booting from the microSD first (as the Odin 2 does) once OpenABL is installed?

## Route B step 1 result (2026-12-09): RAM-only boot test prepared, could not be started

Built in a Lima Debian 13 arm64 VM (`limactl` instance `novabuild`, kernel tree `~/linux` inside it): Retroid kernel `retroidpocket/v7.3` (7.3.0-g2209a42da1a8),
defconfig plus panel (IL97680A), rsinput gamepad, HTR3212 LEDs, AW88166 amp as modules, the Nova DT `qcs8550-retroidpocket-rpnova.dtb`.
Initramfs (busybox, all modules, init script that prints display/input/audio/GPU status to tty0 and echoes raw input events) and an Android boot image
v2 (`nova-test-v2.img`) : only the finished image is on the Mac (`nova-linux/nova-test-v2.img`); kernel tree, `Image`, dtb and initramfs stay inside the VM (`~/linux`, `~/initramfs.cpio.zst`).

Blocker: the Nova's stock bootloader gives no usable fastboot to the Mac.
- `adb reboot bootloader` and `fastboot reboot bootloader` (from fastbootd) both just boot Android. `adb reboot fastboot` gives fastbootd (userspace), which refuses `boot`.
- Volume Down + Power at power-off shows a boot menu ("START", Recovery Mode, Restart Bootloader, START, Power Off, Switch Boot Mode, Emergency Mode). Keys work only with the USB cable unplugged; with the cable in, the menu does nothing and restarts into Android after 5-10 s. No USB device was logged by the Mac while in the menu (0.2 s polling), after the macOS accessory permission was set to allow.
- Not tried: Restart Bootloader with the cable plugged in right after, a different Mac port/cable, Emergency Mode (may be EDL), Switch Boot Mode (may change boot setting for good).

## ROCKNIX route research (2026-12-09)
- ROCKNIX lists the Retroid Pocket Nova as a supported device (rocknix.org/devices/retroid/retroid-pocket-nova). Install replaces the ABL with ROCKNIX-ABL (github.com/ROCKNIX/abl; stock restore = flash original abl.elf by fastboot or QFIL/EDL).
- This Nova: user build, no root, `adb root` refused, no su. BUT the stock Retroid settings app (com.rp.settings) has "Run script as Root" (RunScriptActivity); it warns to run only scripts provided by the vendor, so it may check the script. Not tried yet.
- Recovery exists: github.com/portare-ch/nova_recovery (master) is an EDL (Qualcomm 9008) kit for the Nova: loader/rp6_loader.elf, backup/abl_a.img, abl_b.img (Portare BIOS v1.4.2), xbl_a.img, uses bkerler/edl. Entry: power off, hold VOL UP + VOL DOWN, then insert the USB cable (black screen); or Volume Down menu > Emergency download mode. Verified by its author on a Nova on 2026-10-23: printgpt, read abl_a, write+read back abl_b. EDL needs no root and no working ABL.
- The Nova's own boot menu (START, Recovery Mode, Restart Bootloader, Switch Boot Mode, Emergency Mode) may be Portare BIOS, not Qualcomm's stock ABL (not confirmed).
- No Android factory image for the Nova is published (that kit says so). Android repair after a bad flash would need Retroid's firmware.
- Safe next step: EDL read-only backup of abl_a/abl_b/xbl and the key boot partitions to the Mac, compare with the kit's files. Needs the user's hands (button combo + cable).

## EDL backup done (2026-12-09)
Entered EDL (VOL UP + VOL DOWN, then cable), read-only, with portare-ch/nova_recovery (`nova-linux/nova_recovery`, venv `.venv`, loader `rp6_loader.elf`). Works on this Nova.
Saved to `nova-linux/edl-backup/` (SHA256SUMS inside): abl_a, abl_b (LUN 4, identical to each other, 1 MiB, NOT the kit's Portare BIOS: this is our stock ABL),
boot_a, vendor_boot_a, dtbo_a, vbmeta_a, init_boot_a, loader_a (LUN 4), xbl_a and xbl_config_a (LUN 1; xbl_a matches the kit's file). Reset out of EDL with `edl.py reset`; Nova booted Android.
Restore the stock ABL: enter EDL, `edl.py w abl_a edl-backup/abl_a.img --lun=4 --memory=ufs --loader=loader/rp6_loader.elf` (same for abl_b), read back and compare hashes.
Not backed up: the other slot's boot/vendor_boot (b slot), userdata. Android factory image still unavailable.

## ROCKNIX flash plan (2026-12-09, not started)
Files (need user OK to download): ROCKNIX-SM8550.aarch64-20261202.img.gz (about 1.6 GB, github.com/ROCKNIX/distribution, latest release 20261202, plus .sha256) and rocknix-abl-v1.2.tar.gz (about 1.4 MB, github.com/ROCKNIX/abl, the `openabl` folder with the ABL and scripts).
Steps, each with a stop point:
0. Backup done (nova-linux/edl-backup). Check the microSD card to use (size, nothing needed on it) and that the Nova battery is above 50%.
1. Download both files, verify sha256, unpack the tar and READ the scripts and the ABL file list (does it list the Nova? what exactly do flash_abl.sh and backup_abl.sh write?). Stop if the script writes anything beyond abl_a/abl_b.
2. Write the image to the microSD on the Mac (diskutil, `dd`; only the card, confirm the disk number with the user first).
3. Install ROCKNIX-ABL: preferred route = write it over EDL like the backup (`edl.py w abl_a ... abl_b ...`, read back, hash match, `--lun=4`), because it needs no root and its restore is proven. Alternative = the stock "Run script as Root" feature. Only after the user says yes.
4. Boot: hold Vol- (ROCKNIX docs) into the ABL menu, pick Device model = Retroid Pocket Nova, then Start. Android stays on internal storage.
5. Hardware report and performance tests (see Route A phases 2-3).
Back out at any time: EDL, write edl-backup/abl_a.img and abl_b.img back, verify hashes.

### Flash plan step 1 done (2026-12-09)
Downloaded to `nova-linux/rocknix/`: ROCKNIX-SM8550.aarch64-20261202.img.gz (sha256 verified, unpacked .img 2.2 GB) and abl/rocknix-abl-v1.2.tar.gz.
Image contents: partition 1 (FAT "ROCKNIX") has `dtbs/qcs8550-retroidpocket-rpnova.dtb` (the Nova is in the image), `KERNEL`, `SYSTEM`, and `openabl/` with abl_signed-SM8550.elf (532480 bytes, sha256 2a2808d1...) and three scripts.
The scripts are plain `dd`: backup_abl.sh copies abl_a/abl_b to /sdcard/openabl; flash_abl.sh writes the ELF to abl_a and abl_b; restore_backup_abl.sh writes them back. Nothing else is touched. The ELF in the image is a different build from the standalone v1.2 release (252 KB) and from the Portare BIOS in the recovery kit (same size, different bytes). Use the one inside the image (it pairs with this image).
Next: microSD card (user chooses and inserts it; confirm the disk number before any write), then write the image, then the EDL write of abl_a/abl_b (user approval).

### Flash plan step 2 done (2026-12-09)
ROCKNIX image written to the 256 GB SD card (user ran `sudo dd ... of=/dev/rdisk4 bs=4m`: 2198863872 bytes, matches the image size). Verified: KERNEL md5 matches, openabl/ and dtbs/qcs8550-retroidpocket-rpnova.dtb present. Card ejected; it goes into the Nova.
Next gate: write the ROCKNIX ABL (the one inside the image) to abl_a and abl_b over EDL, with read-back hash check. Needs the user's yes. Restore = edl-backup/abl_a.img and abl_b.img.

### Flash plan step 3 done (2026-12-09)
ROCKNIX ABL (from the image, sha256 2a2808d1..., padded to 1 MiB = rocknix/rocknix_abl_padded_1MiB.img, sha256 b3b91feb...) written over EDL to abl_b then abl_a, read back, hashes match. Reset out of EDL.
Restore stock: enter EDL (power off, hold VOL UP + VOL DOWN, plug cable), `edl.py w abl_a ../edl-backup/abl_a.img` and abl_b the same (--lun=4 --memory=ufs --loader=loader/rp6_loader.elf), read back, compare. A failed edl command leaves Sahara in an error state: unplug, power off, re-enter EDL.
Note: pass edl args literally, zsh does not split a $A variable.

## ROCKNIX test results (2026-12-09)
Test setup: ROCKNIX 20261202 (Linux 7.3.5) from the SD card through OpenABL, device model Retroid Pocket Nova, against stock Android 13 on the same Nova (adb serial ced121b5). The Mac reached ROCKNIX over SSH on Wi-Fi.

### Hardware
| Part | Result |
|---|---|
| Display, touch, sticks, buttons | Work (user confirmed) |
| Wi-Fi | Works. The Nova fell off the network when idle and came back after a wake. Wi-Fi power save was turned off for the tests. |
| GPU | Works: Adreno 740 with Turnip (Mesa), Vulkan 1.4. vkmark score 5161 (vertex 5923 fps, shading 4508, texture 5052). |
| CPU, memory | 8 cores up to 2.96 GHz, 11 GB RAM. Governor is ondemand. |
| Battery | Reports level and status. |
| Sound | Does not work. A sound card exists and PipeWire routes to the speaker, but the kernel log shows no `aw88` amp driver. Likely the speaker amp. |
| Bluetooth | Not tested (the `bluetoothctl` check hung). A DualSense controller showed up as an input device. |
| Suspend | Fake suspend only (ROCKNIX limit). |
| Not checked | Brightness range, fan, USB-C video, temperature under long load. |

### Performance (same static aarch64 program on both, `nova-linux/bench/cpubench`)
| | One thread | Eight threads |
|---|---|---|
| Android 13 | 0.40 s | 0.72 s |
| ROCKNIX | 0.42 s | 0.87 s |
| ROCKNIX, performance governor | 0.41 s | 0.89 s |

One-thread speed is the same. Android is about 20% faster on eight threads, and the performance governor did not change that (likely core scheduling). No GPU comparison: Android has no command-line Vulkan benchmark. A real comparison needs one game core built for both.

### Battery (on battery, Wi-Fi on, about 50% brightness)
| | Screen on, idle | All cores busy |
|---|---|---|
| ROCKNIX (battery current x voltage, 60 s) | 1.33 W | 4.85 W |
| Android (charge counter over about 12.9 min) | about 2.0 W | not measured |

Caveats: the 50% brightness setting may not give the same real brightness on both systems. The Android figure has a small error from the seconds the cable was plugged in at each end. Screen-off drain was NOT measured on either system. ROCKNIX has only fake suspend (chip stays awake), so its standby drain is probably much worse than Android's deep sleep. This is the main open battery risk.

### Quality-of-life on ROCKNIX
- Sound missing (see above).
- No Eden and no GameNative: those are Android-only.
- No Android apps.
- Fake suspend only.
- Bluetooth untested.
- Wi-Fi drops while idle.

### Test method notes
- SSH needs enabling in ROCKNIX Network settings (default root login).
- Android scripts started over adb die when the USB cable is unplugged. Wi-Fi adb was flaky on the Mac (restart the adb server, then connect). The Android battery number came from `charge_counter` before and after a timed unplug.

### Verdict so far
Speed is not the problem: CPU is close and the GPU works. Screen-on battery looked better on ROCKNIX. The open questions are screen-off battery, sound, Bluetooth and the lost Android-only emulators. Without a real suspend, the user's rule (same speed but worse battery means not worth it) is not yet ruled out. The user paused the work.

### Restored to stock (2026-12-09)
User asked to go back. In EDL, `edl-backup/abl_b.img` then `abl_a.img` written back, both read back with hash 39615e0d...e280a (matches the backup). Nova boots Android. The ROCKNIX SD card is unused now. To retry, redo flash plan step 3 (ROCKNIX ABL = nova-linux/rocknix/rocknix_abl_padded_1MiB.img, sha256 b3b91feb...).
