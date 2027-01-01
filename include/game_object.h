#pragma once

#include "math.h"

class GameObject {
    public:
    GameObject() = default;

    Vector2 mPos {0, 0};
    Vector2 mDim {0, 0};
};