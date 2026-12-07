// Host versions of the MWCC PowerPC intrinsics declared in include/global.h.
#include <stdint.h>
#include <string.h>

int __cntlzw(unsigned int v) {
    int n = 0;
    if (v == 0) {
        return 32;
    }
    while (!(v & 0x80000000u)) {
        v <<= 1;
        n++;
    }
    return n;
}

// rlwimi: rotate `val` left by `shift`, then insert it into `dst` under the mask MB..ME (big-endian
// bit numbering, bit 0 is the MSB).
int __rlwimi(int dst, int val, int shift, int mb, int me) {
    uint32_t v = (uint32_t)val;
    uint32_t rot = shift ? (v << shift) | (v >> (32 - shift)) : v;
    uint32_t mask;
    uint32_t begin = 0xFFFFFFFFu >> mb;
    uint32_t end = 0xFFFFFFFFu << (31 - me);
    mask = (mb <= me) ? (begin & end) : (begin | end);
    return (int)((rot & mask) | ((uint32_t)dst & ~mask));
}

// dcbz zeroes the whole 32-byte cache block containing the address.
void __dcbz(void* addr, int offset) {
    uintptr_t p = ((uintptr_t)addr + offset) & ~(uintptr_t)31;
    memset((void*)p, 0, 32);
}

void __dcbf(void* addr, int offset) {
    (void)addr;
    (void)offset;
}

void __sync(void) {}

int __abs(int v) {
    return v < 0 ? -v : v;
}
