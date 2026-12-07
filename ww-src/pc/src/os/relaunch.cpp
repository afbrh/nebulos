// System reset (see pc/include/pc/relaunch.h): a GameCube OSResetSystem reboots the console into
// the game. The PC port can't reinitialize every static of the game in place, so it starts a new
// instance of itself (same command line, environment and working directory) and exits.
#include "pc/relaunch.h"

#include <cstdio>
#include <cstdlib>
#include <cwchar>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

void pc_relaunch_and_exit() {
    std::fflush(stdout);
    std::fflush(stderr);
    const char* disable = std::getenv("WWPC_NO_RELAUNCH");
    if (disable == nullptr || disable[0] == '0') {
        STARTUPINFOW si{};
        si.cb = sizeof(si);
        PROCESS_INFORMATION pi{};
        // CreateProcessW may modify the command line buffer, so pass a copy.
        const wchar_t* cmd = GetCommandLineW();
        size_t len = wcslen(cmd) + 1;
        wchar_t* buf = (wchar_t*)std::malloc(len * sizeof(wchar_t));
        if (buf != nullptr) {
            wmemcpy(buf, cmd, len);
            if (CreateProcessW(nullptr, buf, nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
                CloseHandle(pi.hThread);
                CloseHandle(pi.hProcess);
            } else {
                std::fprintf(stderr, "[pc] reset: could not relaunch (error %lu)\n", GetLastError());
            }
            std::free(buf);
        }
    }
    ExitProcess(0);
}
#else
void pc_relaunch_and_exit() {
    std::fflush(stdout);
    std::exit(0);
}
#endif
