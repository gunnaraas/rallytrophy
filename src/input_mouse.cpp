// Mouse position helpers. Layout-local view, as used by the race-mode callers.
#include "rallytrophy.h"

// The cursor position: a static data member of the mouse input (hence the guarded destructor), at 0x57ba00.
struct MousePosition {
    float x, y;
    MousePosition() : x(0), y(0) {}
    ~MousePosition() {}
};

class MouseInput {
public:
    void SetPosition(MousePosition* position);
    static MousePosition cursor;
};

MousePosition MouseInput::cursor;

// FUNCTION: RALLYTROPHY 0x4b6d00
// original: FUN_004b6d00
void MouseInput::SetPosition(MousePosition* position)
{
    SetCursorPos((int)position->x, (int)position->y);
    cursor.x = position->x;
    cursor.y = position->y;
}

// FUNCTION: RALLYTROPHY 0x4b6d40
// original: FUN_004b6d40
// SYMBOL: _$E19
// Compiler-generated initialiser of MouseInput::cursor.
void Anchor4b6d40();

// FUNCTION: RALLYTROPHY 0x4b6d60
// SYMBOL: _$E22
void Anchor4b6d60();
