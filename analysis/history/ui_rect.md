# Attempt history: src/ui_rect.cpp

## Notes moved from the source (2027-01-01)

### GetDefaultPoint (0x439080)

FUNCTION: RALLYTROPHY 0x439080
Returns a copy of FontPen::end. The original also keeps a dead zero store to its first stack slot, which the compiler emits for
the by-value return of a Vec2.

### UIRect::UIRect (0x4390a0)

The class's own constructor, out of line as its place between the functions of this file says. The symbols with A_Rect are
those under an earlier class name.
