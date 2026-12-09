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
