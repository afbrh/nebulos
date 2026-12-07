#pragma once
// Files in the player's user directory, %APPDATA%\The Wind Waker (see pc/src/os/user_files.cpp).

#ifdef __cplusplus
extern "C" {
#endif

// Call first thing in main: when the game has no console (started from a shortcut), send
// stdout/stderr to logs\wwpc-<date>.log (the 10 most recent logs are kept).
void pc_log_file_init(void);

// Call before the game writes its save: copies the memory card files to
// "Sauvegardes de secours\<date>\" (the 10 most recent backups are kept).
void pc_save_backup(void);

#ifdef __cplusplus
}
#endif
