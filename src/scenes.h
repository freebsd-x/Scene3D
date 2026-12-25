#pragma once

#include "x3d/scene.h"

#include <functional>

namespace demo {

// A scene, and how it moves.
struct Stage {
    std::shared_ptr<fbx::x3d::Scene> scene;
    std::function<void(float seconds)> move;
    fbx::x3d::Node* light = nullptr;   // the one the slider's for
    float power = 1;                   // how strong it is, as made
    fbx::x3d::Vec3 middle, from;       // what's looked at, and from where at first
};

Stage shapes();
Stage planets();

}  // namespace demo
