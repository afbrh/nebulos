#pragma once

// Emulates a console reboot (OSResetSystem): starts a fresh instance of the game and exits this
// one. WWPC_NO_RELAUNCH=1 just exits (useful for automated tests).
[[noreturn]] void pc_relaunch_and_exit();
