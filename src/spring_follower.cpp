// SpringFollower: a damped spring between two stops.
#include "rallytrophy.h"
#include "spring_follower.h"

// FUNCTION: RALLYTROPHY 0x46d720
SpringFollower::SpringFollower()
{
    lower = upper = velocity = position = rest = damping = stiffness = 0;
}

// Advances the spring by dt. The spring and damper act only at and below the rest position. a (an acceleration, weight
// 0.375) and b (the share of gravity) work against them. Bounces off the lower stop at half speed; stops at the upper
// one.
// FUNCTION: RALLYTROPHY 0x46d740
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

// FUNCTION: RALLYTROPHY 0x46d800
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x46d820
// SYMBOL: _$E22
