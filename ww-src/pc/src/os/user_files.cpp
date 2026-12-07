// Log file and save backups in the user directory (see pc/include/pc/user_files.h).
#include "pc/user_files.h"

#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_stdinc.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace fs = std::filesystem;

namespace {

constexpr size_t kKeep = 10;

// The directory Aurora uses as its user path (derived from the app name the same way).
fs::path user_dir() {
    fs::path dir;
    if (char* p = SDL_GetPrefPath(nullptr, "The Wind Waker")) {
        dir = fs::u8path(p);
        SDL_free(p);
    }
    return dir;
}

std::string timestamp() {
    std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d_%H-%M-%S", &tm);
    return buf;
}

// Deletes the oldest entries of `dir` (names sort by date) so that at most kKeep remain.
void prune(const fs::path& dir) {
    std::error_code ec;
    std::vector<fs::path> entries;
    for (const auto& e : fs::directory_iterator(dir, ec)) {
        entries.push_back(e.path());
    }
    std::sort(entries.begin(), entries.end());
    while (entries.size() > kKeep) {
        fs::remove_all(entries.front(), ec);
        entries.erase(entries.begin());
    }
}

#ifndef _WIN32
using DWORD = unsigned long;
constexpr DWORD STD_ERROR_HANDLE = 0;
#endif
bool has_stream(DWORD which) {
#ifdef _WIN32
    HANDLE h = GetStdHandle(which);
    return h != nullptr && h != INVALID_HANDLE_VALUE && GetFileType(h) != FILE_TYPE_UNKNOWN;
#else
    (void)which;
    return true;
#endif
}

}  // namespace

#ifdef __ANDROID__
#include <android/log.h>
#include <pthread.h>
#include <unistd.h>
// Android has no console: send stdout and stderr to logcat (tag "wwpc").
static void* android_log_pump(void* arg) {
    int fd = (int)(intptr_t)arg;
    char buf[2048];
    std::string line;
    ssize_t n;
    while ((n = read(fd, buf, sizeof(buf))) > 0) {
        for (ssize_t i = 0; i < n; i++) {
            if (buf[i] == '\n') {
                __android_log_write(ANDROID_LOG_INFO, "wwpc", line.c_str());
                line.clear();
            } else {
                line.push_back(buf[i]);
            }
        }
    }
    return nullptr;
}
static void android_log_redirect() {
    int fds[2];
    if (pipe(fds) != 0) return;
    dup2(fds[1], 1);
    dup2(fds[1], 2);
    pthread_t t;
    pthread_create(&t, nullptr, android_log_pump, (void*)(intptr_t)fds[0]);
    pthread_detach(t);
}
#endif

extern "C" void pc_log_file_init(void) {
#ifdef __ANDROID__
    android_log_redirect();
    return;
#endif
    if (has_stream(STD_ERROR_HANDLE)) {
        return;  // started from a terminal or with redirected output: keep it
    }
    fs::path dir = user_dir();
    if (dir.empty()) {
        return;
    }
    dir /= "logs";
    std::error_code ec;
    fs::create_directories(dir, ec);
    fs::path file = dir / ("wwpc-" + timestamp() + ".log");
    FILE* f = nullptr;
#ifdef _WIN32
    f = _wfreopen(file.wstring().c_str(), L"w", stderr);
#else
    f = std::freopen(file.string().c_str(), "w", stderr);
#endif
    if (f != nullptr) {
        std::setvbuf(stderr, nullptr, _IONBF, 0);  // a crash must not lose the end of the log
    }
#ifdef _WIN32
    _wfreopen(file.wstring().c_str(), L"a", stdout);
#endif
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    prune(dir);
}

extern "C" void pc_save_backup(void) {
    fs::path dir = user_dir();
    if (dir.empty()) {
        return;
    }
    // Aurora keeps the PAL memory card as GCI files in EUR\Card A.
    const fs::path card = dir / "EUR" / "Card A";
    std::error_code ec;
    if (!fs::exists(card, ec)) {
        return;  // first save: nothing to back up yet
    }
    const fs::path backups = dir / "Sauvegardes de secours";
    const fs::path dst = backups / timestamp();
    fs::create_directories(dst, ec);
    bool copied = false;
    for (const auto& e : fs::directory_iterator(card, ec)) {
        if (e.is_regular_file()) {
            fs::copy_file(e.path(), dst / e.path().filename(), fs::copy_options::overwrite_existing, ec);
            copied = copied || !ec;
        }
    }
    if (!copied) {
        fs::remove_all(dst, ec);
        return;
    }
    std::fprintf(stderr, "[pc] save backup: %s\n", dst.string().c_str());
    prune(backups);
}
