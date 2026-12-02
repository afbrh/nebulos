#pragma once
// Stub: the Mac tool reads the disc through nod, which decrypts it; the raw-image reader that needs Crypto++ is not used.
#include <cstddef>
namespace CryptoPP {
struct AES {};
template <class C> struct CBC_Mode {
    struct Decryption {
        void SetKeyWithIV(const unsigned char*, size_t, const unsigned char*, size_t) {}
        void ProcessData(unsigned char*, const unsigned char*, size_t) {}
    };
};
}
