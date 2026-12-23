#include "io/FfbResistOnMove.h"

#include "core/Log.h"
#include "io/FfbEffectInternal.h"
#include "io/FfbEffectList.h"

FfbResistOnMove::FfbResistOnMove() {
    if (!DeviceReady()) {
        return;
    }
    WriteLogLine("\nJOYSTICK: cFFBEF_ResistOnMove: enumerate (DIEFT_CONSTANT)");
    if (!platform::FfbQueryEffects(platform::FfbEffectFamily::ConstantForce)) {
        WriteLogLine("\nJOYSTICK: cFFBEF_ResistOnMove: enumerate (DIEFT_CONSTANT) failed\n");
        return;
    }
    platform::FfbEffectDesc desc = MakeEffectDesc(platform::FfbEffectType::ConstantForce, platform::kFfbInfinite, platform::kFfbNominalMax);
    desc.mConstantMagnitude      = 0;
    mLastValue                   = 0;
    const int32 hr               = platform::FfbCreateEffect(desc, &mEffect);
    if (hr < 0) {
        LogCreateEffectFailure("CreateEffect(cFFBEF_ResistOnMove) failed - %08Xh\n", hr);
        return;
    }
    gFfbEffectList.PushBack(this);
}

void FfbResistOnMove::SetForce(float force) {
    if (!mEffect) {
        return;
    }
    const int32 magnitude = static_cast<int32>(static_cast<double>(force) * 10000.0f);
    if (AbsValue(mLastValue) * 0.05 < AbsDiff(magnitude, mLastValue)) {
        mLastValue = magnitude;
        platform::FfbSetConstantForce(mEffect, magnitude);
    }
    StartIfStopped();
}
