#pragma once
#include "vec.h"
#include "quat.h"

enum class State {
    Edit,
    Play,
    Pause
};

struct BodyState {
    vec3 position{};
    quat orientation = quat::identity();
    vec3 velocity{};
    vec3 angularVelocity{};
    bool asleep;
    float sleepTimer;
};
