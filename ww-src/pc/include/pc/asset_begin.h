// PC: include before dtk-generated asset headers (build/<VERSION>/include/assets/*.h), and
// include "pc/asset_end.h" after them. No include guard on purpose.
//
// The generated headers put ATTRIBUTE_ALIGN after the declarator (`u8 x[] ATTRIBUTE_ALIGN(32) = {`),
// which MSVC's __declspec(align) does not accept. Host GX (Aurora) does not need 32-byte aligned
// display lists, vertex arrays or textures, so the attribute is dropped inside the asset headers.
#pragma push_macro("ATTRIBUTE_ALIGN")
#undef ATTRIBUTE_ALIGN
#define ATTRIBUTE_ALIGN(num)

// Display-list macros used by generated material DLs. Defined here (the headers only define them
// #ifndef LOAD_BP_REG) so IMAGE_ADDR does not truncate a 64-bit pointer: a texture address cannot be
// stored in a 24-bit BP register on PC. Code that calls such a DL must load the texture itself with
// GXInitTexObj/GXLoadTexObj after GXCallDisplayList.
#ifndef LOAD_BP_REG
#define U32_AS_U8(v) (((v) >> 24) & 0xFF), (((v) >> 16) & 0xFF), (((v) >> 8) & 0xFF), (((v) >> 0) & 0xFF)
#define U24_AS_U8(v) (((v) >> 16) & 0xFF), (((v) >> 8) & 0xFF), (((v) >> 0) & 0xFF)
#define U16_AS_U8(v) (((v) >> 8) & 0xFF), (((v) >> 0) & 0xFF)
#define IMAGE_ADDR(addr) 0
#define LOAD_BP_REG(reg, value) GX_CMD_LOAD_BP_REG, reg, U24_AS_U8(value)
#define LOAD_XF_REG(reg, num_args, ...) GX_CMD_LOAD_XF_REG, U16_AS_U8(num_args-1), U16_AS_U8(reg), __VA_ARGS__
#define LOAD_CP_REG(reg, value) GX_CMD_LOAD_CP_REG, reg, U32_AS_U8(value)
#endif
