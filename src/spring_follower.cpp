// SpringFollower (0x46d720-0x46d7f8, stub 0x46d800). Map: analysis/range-46a8a0.md section 5.
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "spring_follower.h"

// FUNCTION: RALLYTROPHY 0x46d720
SpringFollower::SpringFollower()
{
    lower = upper = velocity = position = rest = damping = stiffness = 0;
}

// FUNCTION: RALLYTROPHY 0x46d740
// One step of a damped spring between two stops. The spring pushes back only below the rest position. a (an acceleration, weight 0.375) and b
// (the share of gravity) work against it; it bounces off the lower stop at half speed. Moves the trunk and hood lids (Car::UpdateSpringPoints).
void SpringFollower::Update(float dt, float a, float b)
{
    float old = position;
    float acc;
    if (position - rest > 0.0f)
        acc = 0.0f;
    else
        acc = -((position - rest) * stiffness) - velocity * damping;
    acc = acc - a * 0.375f - b * 9.81f;
    position = velocity * dt + position;
    if (position < lower) {
        position = lower;
        if (old > lower)
            velocity *= -0.5f;
        else
            velocity = 0;
    }
    if (position > upper) {
        position = upper;
        velocity = 0;
    }
    velocity = acc * dt + velocity;
}

// FUNCTION: RALLYTROPHY 0x46d7f0
void SpringFollower::Reset()
{
    velocity = position = 0;
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x46d800
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x46d820
// SYMBOL: _$E22
