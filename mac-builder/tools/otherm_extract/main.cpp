// otherm_extract <disc image> <out dir>: unpacks Metroid: Other M (USA, R3OE01 rev 1) to sys/ and files/, the same code the Android app runs.
#include "nod_disc.h"
#include <fcntl.h>
#include <unistd.h>
#include <cstdio>
int main(int argc, char** argv) {
    if (argc != 3) { std::fprintf(stderr, "usage: otherm_extract <image> <out dir>\n"); return 2; }
    int fd = open(argv[1], O_RDONLY);
    if (fd < 0) { std::perror("open"); return 1; }
    std::string error;
    DiscImage::Info info;
    if (!NodDisc::Probe(fd, info, error)) { std::fprintf(stderr, "error: %s\n", error.c_str()); return 1; }
    if (info.id != "R3OE01" || info.revision != 1) { std::fprintf(stderr, "error: this is %s revision %d, not R3OE01 revision 1\n", info.id.c_str(), info.revision); return 1; }
    int last = -1;
    bool ok = NodDisc::Extract(fd, argv[2], [&](int d, int t) { int p = t > 0 ? d * 100 / t : 0; if (p != last && p % 10 == 0) { last = p; std::printf("%d%%\n", p); std::fflush(stdout); } }, error);
    if (!ok) { std::fprintf(stderr, "error: %s\n", error.c_str()); return 1; }
    return 0;
}
