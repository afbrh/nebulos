#ifndef J3DCLUSTERLOADER_H
#define J3DCLUSTERLOADER_H

#include "JSystem/JUtility/JUTDataHeader.h"
#include "helpers/endian.h"

#if TARGET_PC
// File offsets stay 32-bit; they are resolved with JSUConvertOffsetToPtr at use.
#define OFFSET_PTR_V0 BE(u32)
#else
#define OFFSET_PTR_V0 void*
#endif

class J3DDeformData;

class J3DClusterBlock : public JUTDataBlockHeader {
private:
    friend class J3DClusterLoader;
    friend class J3DClusterLoader_v15;

    /* 0x08 */ BE(u16) mClusterNum;
    /* 0x0A */ BE(u16) mClusterKeyNum;
    /* 0x0C */ BE(u16) mClusterVertexNum;
    /* 0x0E */ BE(u16) mVtxPosNum;
    /* 0x10 */ BE(u16) mVtxNrmNum;
    /* 0x14 */ OFFSET_PTR_V0 mClusterPointer;
    /* 0x18 */ OFFSET_PTR_V0 mClusterKeyPointer;
    /* 0x1C */ OFFSET_PTR_V0 mClusterVertex;
    /* 0x20 */ OFFSET_PTR_V0 mVtxPos;
    /* 0x24 */ OFFSET_PTR_V0 mVtxNrm;
    /* 0x28 */ OFFSET_PTR_V0 mClusterName;
    /* 0x2C */ OFFSET_PTR_V0 mClusterKeyName;
};

#if TARGET_PC
// Big-endian file layouts of J3DCluster / J3DClusterKey / J3DClusterVertex. The runtime classes hold
// host pointers, so the loader converts each record instead of copying it.
struct J3DClusterFileData {
    /* 0x00 */ BE(f32) mMaxAngle;
    /* 0x04 */ BE(f32) mMinAngle;
    /* 0x08 */ BE(u32) mClusterKey;
    /* 0x0C */ u8 mFlags;
    /* 0x0D */ u8 field_0xd[0x10 - 0x0D];
    /* 0x10 */ BE(u16) mKeyNum;
    /* 0x12 */ BE(u16) mPosNum;
    /* 0x14 */ BE(u16) mNrmNum;
    /* 0x16 */ BE(u16) mClusterVertexNum;
    /* 0x18 */ BE(u32) mPosDstIdx;
    /* 0x1C */ BE(u32) mClusterVertex;
    /* 0x20 */ BE(u32) mDeformer;
};  // Size: 0x24
static_assert(sizeof(J3DClusterFileData) == 0x24);

struct J3DClusterKeyFileData {
    /* 0x00 */ BE(u16) mPosNum;
    /* 0x02 */ BE(u16) mNrmNum;
    /* 0x04 */ BE(u32) mPosFlag;
    /* 0x08 */ BE(u32) mNrmFlag;
};  // Size: 0x0C
static_assert(sizeof(J3DClusterKeyFileData) == 0x0C);

struct J3DClusterVertexFileData {
    /* 0x00 */ BE(u16) mNum;
    /* 0x04 */ BE(u32) mSrcIdx;
    /* 0x08 */ BE(u32) mDstIdx;
};  // Size: 0x0C
static_assert(sizeof(J3DClusterVertexFileData) == 0x0C);
#endif

struct J3DClusterLoaderDataBase {
    static void* load(const void*);
};

class J3DClusterLoader {
public:
    virtual void* load(const void*) = 0;
    virtual ~J3DClusterLoader() {}
};

class J3DClusterLoader_v15 : public J3DClusterLoader {
public:
    J3DClusterLoader_v15();
    ~J3DClusterLoader_v15();
    void* load(const void*);
    void readCluster(const J3DClusterBlock*);

private:
    /* 0x04 */ J3DDeformData* mpDeformData;
};

#endif /* J3DCLUSTERLOADER_H */
