#pragma once
// Stage animator base. The constructor 0x4bb130 stores the vtable 0x4e1fb4 (slot 0 the scalar deleting destructor
// 0x46fe90, whose body 0x46fe80 sits out of line; slot 1 _purecall) and -1 at +4; TexScroller (0x4764c0) and
// WaterAnimator (0x46fa80) derive from it, and nothing else uses the vtable.
class StageAnimator {
public:
    StageAnimator();                   // 0x4bb130 (sets the time stamp to -1)
    virtual ~StageAnimator() {}        // 0x46fe80 out of line, scalar deleting destructor 0x46fe90
    virtual void Update() = 0;
    int stamp;                         // 0x04: RenderDevice::frame of the last Update (-1 until the first one)
};
