#ifndef J3DJOINTFACTORY_H
#define J3DJOINTFACTORY_H

#include "JSystem/J3DGraphBase/J3DTransform.h"
#include "dolphin/types.h"
#include "helpers/endian.h"

class J3DJoint;
struct ResNTAB;

struct J3DJointInitData {
    /* 0x00 */ BE(u16) mKind;
    /* 0x02 */ bool mScaleCompensate;
#if TARGET_PC
    // Big-endian file layout of J3DTransformInfo.
    struct {
        /* 0x00 */ BE(Vec) mScale;
        /* 0x0C */ BE(s16) mRotation[3];
        /* 0x14 */ BE(Vec) mTranslate;
    } /* 0x04 */ mTransformInfo;
#else
    /* 0x04 */ J3DTransformInfo mTransformInfo;
#endif
    /* 0x24 */ BE(f32) mRadius;
    /* 0x28 */ BE(Vec) mMin;
    /* 0x2C */ BE(Vec) mMax;
};  // Size: 0x30

struct J3DJointBlock {
    /* 0x00 */ BE(u32) mMagic;
    /* 0x04 */ BE(u32) mSize;

    /* 0x08 */ BE(u16) mJointNum;
    /* 0x0A */ u16 _pad;

#if TARGET_PC
    // 32-bit offsets from the start of the block.
    /* 0x0C */ BE(u32) mpJointInitData;
    /* 0x10 */ BE(u32) mpIndexTable;
    /* 0x14 */ BE(u32) mpNameTable;
#else
    /* 0x0C */ J3DJointInitData* mpJointInitData;
    /* 0x10 */ u16* mpIndexTable;
    /* 0x14 */ ResNTAB* mpNameTable;
#endif
};  // Size: 0x18

struct J3DJointFactory {
    J3DJointFactory(J3DJointBlock const&);
    J3DJoint* create(int);

    /* 0x0 */ J3DJointInitData* mJointInitData;
    /* 0x4 */ BE(u16)* mIndexTable;

    u16 getKind(int no) const { return mJointInitData[mIndexTable[no]].mKind; }
    u8 getScaleCompensate(int no) const { return mJointInitData[mIndexTable[no]].mScaleCompensate; }
#if TARGET_PC
    J3DTransformInfo getTransformInfo(int no) const {
        const J3DJointInitData& data = mJointInitData[mIndexTable[no]];
        J3DTransformInfo info;
        info.mScale = data.mTransformInfo.mScale;
        info.mRotation.x = data.mTransformInfo.mRotation[0];
        info.mRotation.y = data.mTransformInfo.mRotation[1];
        info.mRotation.z = data.mTransformInfo.mRotation[2];
        info.mTranslate = data.mTransformInfo.mTranslate;
        return info;
    }
    f32 getRadius(int no) const { return mJointInitData[mIndexTable[no]].mRadius; }
    Vec getMin(int no) const { return mJointInitData[mIndexTable[no]].mMin; }
    Vec getMax(int no) const { return mJointInitData[mIndexTable[no]].mMax; }
#else
    const J3DTransformInfo& getTransformInfo(int no) const {
        return mJointInitData[mIndexTable[no]].mTransformInfo;
    }
    f32 getRadius(int no) const { return mJointInitData[mIndexTable[no]].mRadius; }
    Vec& getMin(int no) const { return mJointInitData[mIndexTable[no]].mMin; }
    Vec& getMax(int no) const { return mJointInitData[mIndexTable[no]].mMax; }
#endif
};

#endif /* J3DJOINTFACTORY_H */