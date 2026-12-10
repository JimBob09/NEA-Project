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
    vec3 velocity{};
    vec3 force{};

    quat orientation = quat::identity();
    vec3 angularVelocity{};
    vec3 torque{};
};
