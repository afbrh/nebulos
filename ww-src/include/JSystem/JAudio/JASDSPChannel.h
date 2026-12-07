#ifndef JASDSPCHANNEL_H
#define JASDSPCHANNEL_H

#include "dolphin/os/OSTime.h"
#include "global.h"

// The channel "sign" is the owning TChannel's address, so it needs pointer width on PC.
#define JAS_DSPCH_SIGN DUSK_IF_ELSE(uintptr_t, u32)

namespace JASystem {
    class TChannel;

    namespace DSPInterface {
        class DSPBuffer;
    }

    extern OSTick history[];
    extern f32 DSP_LIMIT_RATIO;
    extern OSTick old_time;

    class TDSPChannel {
    public:
        TDSPChannel() {
            field_0xc = NULL;
            mCallback = NULL;
        }
        ~TDSPChannel() {}
        void init(u8);
        int allocate(JAS_DSPCH_SIGN);
        void free();
        bool forceStop();
        void forceDelete();
        void play();
        void stop();
        static void initAll();
        static TDSPChannel* alloc(u32, JAS_DSPCH_SIGN);
        static int free(TDSPChannel*, JAS_DSPCH_SIGN);
        static TDSPChannel* getLower();
        static TDSPChannel* getLowerActive();
        static BOOL breakLower(u8);
        static bool breakLowerActive(u8);
        static void updateAll();
        void onUpdate(u32);
        static int getNumBreak();

        u8 getNumber() { return mNumber; }
        u8 getStatus() { return mStatus; }
        u8 getPriority() { return mPriority; }
        void setPriority(u8 priority) { mPriority = priority; }
        u16 getPriorityTime() { return mPriorityTime; }
        void setPriorityTime(u16 time) { mPriorityTime = time; }
        u16 getCBInterval() { return mCBInterval; }
        void setCBInterval(u16 interval) { mCBInterval = interval; }
        void decCBInterval() {
            if (mCBInterval != 0) {
                mCBInterval--;
            }
        }
        TChannel* getLogicalChannel() {
            if (mCallback != NULL) {
                return (TChannel*)field_0x8; // ?? is this userdata?
            } else {
                return NULL;
            }
        }
        BOOL isFree() {
            if (mStatus == 1) {
                return TRUE;
            } else {
                return FALSE;
            }
        }
        // is this right?
        BOOL checkSign(JAS_DSPCH_SIGN value) {
            if (field_0x8 == value) {
                return TRUE;
            } else {
                return FALSE;
            }
        }

        // TODO
        void forceStop(TDSPChannel*) {}
        void release(TDSPChannel*, u32) {}

        /* 0x00 */ u8 mNumber;
        /* 0x01 */ u8 mStatus;
        /* 0x02 */ u8 field_0x2;
        /* 0x03 */ u8 mPriority;
        /* 0x04 */ u16 mPriorityTime;
        /* 0x06 */ u16 mCBInterval;
        /* 0x08 */ JAS_DSPCH_SIGN field_0x8;
        /* 0x0C */ DSPInterface::DSPBuffer* field_0xc;
        /* 0x10 */ int (*mCallback)(TDSPChannel*, u32);

        static int smnFree;
        static TDSPChannel* DSPCH;
        static int smnUse;
    };
}

#endif /* JASDSPCHANNEL_H */
