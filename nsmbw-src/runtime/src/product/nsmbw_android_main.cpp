// Android entry: SDL3's activity calls SDL_main on its own thread once the window exists. The Nebulos activity has already set the
// environment (XDG_DATA_HOME / HOME for the game's data folder, NSMBW_EXE_DIR for dsp_coef.bin and the seeds) and written Config.toml
// (paths.dvd_root = the extracted disc), so this only runs the game. The game logs to stdout / stderr, which Android drops: both go to logcat (tag "nsmbw")
// and to files/nsmbw/data/nsmbw.log.
#include <SDL3/SDL_main.h>
#include <dirent.h>
#include <dlfcn.h>
#include <signal.h>
#include <sys/uio.h>
#include <ucontext.h>
#include <sys/syscall.h>
#include <unwind.h>
#include <filesystem>
#include <android/log.h>
#include <pthread.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <string>

extern "C" int NsmbwGameMain();

namespace {
int g_pipe[2] = {-1, -1};
FILE* g_file = nullptr;

void* Pump(void*) {
    std::string line;
    char buf[1024];
    for (;;) {
        const ssize_t n = read(g_pipe[0], buf, sizeof(buf));
        if (n <= 0) break;
        for (ssize_t i = 0; i < n; ++i) {
            if (buf[i] == '\n') {
                __android_log_write(ANDROID_LOG_INFO, "nsmbw", line.c_str());
                if (g_file) { std::fputs(line.c_str(), g_file); std::fputc('\n', g_file); std::fflush(g_file); }
                line.clear();
            } else line += buf[i];
        }
    }
    return nullptr;
}

void RedirectLogs() {
    if (pipe(g_pipe) != 0) return;
    if (const char* home = std::getenv("HOME")) g_file = std::fopen((std::string(home) + "/nsmbw.log").c_str(), "w");
    setvbuf(stdout, nullptr, _IOLBF, 0);
    setvbuf(stderr, nullptr, _IOLBF, 0);
    dup2(g_pipe[1], 1);
    dup2(g_pipe[1], 2);
    pthread_t t;
    pthread_create(&t, nullptr, Pump, nullptr);
    pthread_detach(t);
}

// Diagnostics: NSMBW_STACKS=<seconds> dumps every thread's native stack to logcat once, that long after start (a hang finder: shell cannot signal the app).
struct Unw { int n; };
_Unwind_Reason_Code UnwCb(struct _Unwind_Context* c, void* arg) {
    auto* u = static_cast<Unw*>(arg);
    const uintptr_t pc = _Unwind_GetIP(c);
    if (!pc) return _URC_END_OF_STACK;
    Dl_info info{};
    if (dladdr(reinterpret_cast<void*>(pc), &info)) {
        std::fprintf(stderr, "[stack]   #%d %s+0x%zx (%s)\n", u->n, info.dli_sname ? info.dli_sname : "?", pc - reinterpret_cast<uintptr_t>(info.dli_saddr ? info.dli_saddr : info.dli_fbase), info.dli_fname ? info.dli_fname : "?");
    } else std::fprintf(stderr, "[stack]   #%d 0x%zx\n", u->n, pc);
    return ++u->n > 40 ? _URC_END_OF_STACK : _URC_NO_REASON;
}
void Sym(const char* tag, uintptr_t pc) {
    Dl_info info{};
    if (dladdr(reinterpret_cast<void*>(pc), &info) && info.dli_fname) {
        const uintptr_t base = reinterpret_cast<uintptr_t>(info.dli_fbase);
        std::fprintf(stderr, "[stack]   %s %s+0x%zx (%s +0x%zx)\n", tag, info.dli_sname ? info.dli_sname : "?",
                     info.dli_saddr ? pc - reinterpret_cast<uintptr_t>(info.dli_saddr) : 0, info.dli_fname, pc - base);
    } else std::fprintf(stderr, "[stack]   %s 0x%zx\n", tag, pc);
}
void StackHandler(int, siginfo_t*, void* ctx) {
    auto* uc = static_cast<ucontext_t*>(ctx);
    std::fprintf(stderr, "[stack] thread %d\n", (int)syscall(SYS_gettid));
    Sym("pc", uc->uc_mcontext.pc);
    Sym("lr", uc->uc_mcontext.regs[30]);
    // frame-pointer chain
    uintptr_t fp = uc->uc_mcontext.regs[29];
    for (int i = 0; i < 24 && fp > 0x1000 && (fp & 7) == 0; ++i) {
        uintptr_t f[2] = {0, 0};
        struct iovec local{f, sizeof(f)}, remote{reinterpret_cast<void*>(fp), sizeof(f)};
        if (process_vm_readv(getpid(), &local, 1, &remote, 1, 0) != (ssize_t)sizeof(f)) break;   // never touch memory that may be unmapped
        Sym("fp", f[1]);
        const uintptr_t next = f[0];
        if (next <= fp) break;
        fp = next;
    }
}
void* StackWatchdog(void* arg) {
    sleep(static_cast<unsigned>(reinterpret_cast<uintptr_t>(arg)));
    struct sigaction sa{};
    sa.sa_sigaction = StackHandler; sa.sa_flags = SA_SIGINFO | SA_RESTART; sigemptyset(&sa.sa_mask);
    sigaction(SIGUSR2, &sa, nullptr);
    if (DIR* d = opendir("/proc/self/task")) {
        while (dirent* e = readdir(d)) {
            const int tid = std::atoi(e->d_name);
            if (tid > 0) { syscall(SYS_tgkill, getpid(), tid, SIGUSR2); usleep(50 * 1000); }
        }
        closedir(d);
    }
    return nullptr;
}
}  // namespace

extern "C" __attribute__((visibility("default"))) int SDL_main(int, char**) {
    RedirectLogs();
    // Aurora looks for its seed files (initial_pipeline_cache.db, initial_texture_preload.txt) in the working directory
    if (const char* e = std::getenv("NSMBW_EXE_DIR")) { if (chdir(e) != 0) std::perror("[nsmbw] chdir"); }
    if (const char* w = std::getenv("NSMBW_STACKS")) { pthread_t t; pthread_create(&t, nullptr, StackWatchdog, reinterpret_cast<void*>(static_cast<uintptr_t>(std::atoi(w)))); pthread_detach(t); }
    {
        const char* x = std::getenv("XDG_DATA_HOME"); const char* h = std::getenv("HOME"); const char* e = std::getenv("NSMBW_EXE_DIR");
        std::fprintf(stderr, "[nsmbw] env XDG_DATA_HOME=%s HOME=%s NSMBW_EXE_DIR=%s\n", x ? x : "(null)", h ? h : "(null)", e ? e : "(null)");
        if (x) {
            std::error_code ec;
            const auto cfg = std::filesystem::path(x) / "WiiCompiled" / "Config.toml";
            std::fprintf(stderr, "[nsmbw] %s exists=%d size=%ju\n", cfg.c_str(), (int)std::filesystem::exists(cfg, ec), (uintmax_t)(std::filesystem::exists(cfg, ec) ? std::filesystem::file_size(cfg, ec) : 0));
        }
    }
    const int result = NsmbwGameMain();
    std::fprintf(stderr, "[nsmbw] NsmbwGameMain returned %d\n", result);
    std::fflush(stderr);
    usleep(300 * 1000);   // let the log pump drain
    return result;
}
