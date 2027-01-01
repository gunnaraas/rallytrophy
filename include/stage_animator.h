#pragma once
// StageAnimator, the base of TexScroller and WaterAnimator (vtable 0x4e1fb4).
// History: analysis/history/headers.md
class StageAnimator {
public:
    StageAnimator();                   // 0x4bb130 (sets the time stamp to -1)
    virtual ~StageAnimator() {}        // 0x46fe80, scalar deleting destructor 0x46fe90
    virtual void Update() = 0;
    int stamp;                         // 0x04: RenderDevice::frame of the last Update (-1 until the first one)
};
