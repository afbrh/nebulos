#ifndef _global_h_
#define _global_h_

#include "dolphin/types.h"

#define ARRAY_SIZE(o) (sizeof(o) / sizeof(o[0]))
#define ARRAY_SSIZE(o) ((int)(sizeof(o) / sizeof(o[0])))

// Align X to the previous N bytes (N must be power of two)
#define ALIGN_PREV(X, N) ((X) & ~((N)-1))
// Align X to the next N bytes (N must be power of two)
#define ALIGN_NEXT(X, N) ALIGN_PREV(((X) + (N-1)), N)
#define IS_ALIGNED(X, N) (((X) & ((N)-1)) == 0)
#define IS_NOT_ALIGNED(X, N) (((X) & ((N)-1)) != 0)

// Silence unused parameter warnings.
// TP debug suggests the original devs used something like this.
#define UNUSED(x) ((void)(x))

#define JUT_EXPECT(...)
#define ASSERT(...)
#define LOGF(FMT, ...)

#define _SDA_BASE_(dummy) 0
#define _SDA2_BASE_(dummy) 0

#ifndef offsetof
#define offsetof(type, member) ((size_t) & (((type*)0)->member))
#endif

#define SQUARE(x) ((x) * (x))

#if defined(__cplusplus) && __cplusplus >= 201103L
#define COMPOUND_LITERAL(x)
#else
#define COMPOUND_LITERAL(x) (x)
#endif

#ifdef __MWERKS__
#define GLUE(a, b) a##b
#define GLUE2(a, b) GLUE(a, b)
#define STATIC_ASSERT(cond) typedef char GLUE2(static_assertion_failed, __LINE__)[(cond) ? 1 : -1]
#define ALIGN_DECL(alignment, decl) decl ATTRIBUTE_ALIGN(alignment)
#define SECTION_DATA __declspec(section ".data")
#define SECTION_INIT __declspec(section ".init")
#define ASM asm
#define WEAKFUNC __declspec(weak)
#else
#define STATIC_ASSERT(...)
#if defined(_MSC_VER) && !defined(__clang__)
// ATTRIBUTE_ALIGN is empty on MSVC (see pc/include/dolphin/types.h), but the alignment matters
// here: it sets the size of file structures such as J3DTexCoordInfo.
#define ALIGN_DECL(alignment, decl) __declspec(align(alignment)) decl
#else
#define ALIGN_DECL(alignment, decl) ATTRIBUTE_ALIGN(alignment) decl
#endif
#define SECTION_DATA
#define SECTION_INIT
#define ASM
#define WEAKFUNC
#endif

// Intrinsics
#ifdef __MWERKS__
extern int __cntlzw(uint);
extern int __rlwimi(int, int, int, int, int);
extern void __dcbz(void*, int);
extern void __sync();
#else
#ifdef __cplusplus
extern "C" {
#endif
// Reimplemented for PC in pc/src/intrinsics.c.
extern int __cntlzw(unsigned int);
extern int __rlwimi(int, int, int, int, int);
extern void __dcbf(void*, int);
extern void __dcbz(void*, int);
extern void __sync();
extern int __abs(int);
#ifdef __cplusplus
}
#endif
#endif

#define VERSION_DEMO 0
#define VERSION_JPN 1
#define VERSION_USA 2
#define VERSION_PAL 3

#if VERSION == VERSION_DEMO
    #define VERSION_SELECT(DEMO, JPN, USA, PAL) (DEMO)
    #define DEMO_SELECT(DEMO, RETAIL) (DEMO)
#elif VERSION <= VERSION_JPN
    #define VERSION_SELECT(DEMO, JPN, USA, PAL) (JPN)
    #define DEMO_SELECT(DEMO, RETAIL) (RETAIL)
#elif VERSION == VERSION_USA
    #define VERSION_SELECT(DEMO, JPN, USA, PAL) (USA)
    #define DEMO_SELECT(DEMO, RETAIL) (RETAIL)
#elif VERSION == VERSION_PAL
    #define VERSION_SELECT(DEMO, JPN, USA, PAL) (PAL)
    #define DEMO_SELECT(DEMO, RETAIL) (RETAIL)
#endif

#ifdef __MWERKS__
#define SJIS(character, value) character
#else
#define SJIS(character, value) ((u32)value)
#endif

#if defined(__MWERKS__) || !defined(__cplusplus)
#define TYPEOF(value) __typeof__(value)
#else
#define TYPEOF(value) decltype(value)
#endif
#define POINTER_ADD_TYPE(type_, ptr_, offset_) ((type_)((uintptr_t)(ptr_) + (uintptr_t)(offset_)))
#define POINTER_ADD(ptr_, offset_) POINTER_ADD_TYPE(TYPEOF(ptr_), ptr_, offset_)

// Comparing a reference to NULL is tautological on modern compilers but is needed for matching.
#if defined(__MWERKS__)
#define IS_REF_NULL(r) (&(r) == NULL)
#define IS_REF_NONNULL(r) (&(r) != NULL)
#else
#define IS_REF_NULL(r) (0)
#define IS_REF_NONNULL(r) (1)
#endif

#ifndef NO_INLINE
#ifdef __MWERKS__
#define NO_INLINE __attribute__((never_inline))
#else
#define NO_INLINE
#endif
#endif

// Multi-character literals longer than 4 bytes (e.g. 'ari_os'). MWCC packs every character into a
// big-endian integer, GCC/Clang/MSVC truncate to int. This produces the MWCC value everywhere.
#ifdef __MWERKS__
#define MULTI_CHAR(x) (x)
#elif defined(__cplusplus)
template <int N>
inline constexpr unsigned long long MultiCharLiteral(const char (&buf)[N]) {
    static_assert(N - 1 >= 3 && N - 1 <= 10, "MULTI_CHAR literal must be 1-8 characters");
    unsigned long long out = 0;
    for (int i = 1; i < N - 2; i++) {
        out = (out << 8) | static_cast<unsigned char>(buf[i]);
    }
    return out;
}
#define MULTI_CHAR(x) MultiCharLiteral(#x)
#endif

#define CRASH(msg) OSPanic(__FILE__, __LINE__, "%s", msg)

// One-line PC/GameCube switches, so short changes don't need a full #if block.
// Names follow Dusklight so its changes can be ported with few edits.
#if TARGET_PC
#define IF_DUSK(statement) statement
#define IF_DUSK_BLOCK(cond) if (cond) {
#define IF_DUSK_BLOCK_END }
#define IF_DUSK_ARG(expr) , expr
#define IF_NOT_DUSK(statement)
#define DUSK_IF_ELSE(dusk, orig) dusk
#else
#define IF_DUSK(statement)
#define IF_DUSK_ARG(expr)
#define IF_DUSK_BLOCK(cond)
#define IF_DUSK_BLOCK_END
#define IF_NOT_DUSK(statement) statement
#define DUSK_IF_ELSE(dusk, orig) orig
#endif
#define DUSK_CONST IF_DUSK(const)
#define DUSK_CONSTEXPR IF_DUSK(constexpr)
#define DUSK_GAME_DATA
#define DUSK_GAME_EXTERN extern

#if TARGET_PC && defined(__cplusplus)
#include <cmath>
#include <math.h>
using std::isnan;
#endif

// Hack to make strings with no references appear in the string pool for matching.
#define DEAD_STRING(s) OSReport(s)

// Hack to trick the compiler into not inlining functions that use this macro.
#define FORCE_DONT_INLINE \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; \
    (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0; (void*)0;

#endif
