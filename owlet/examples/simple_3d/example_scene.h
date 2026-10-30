#pragma once

#include <owlet/3d/core.h>
#include <owlet/controllers/fpv_controller.h>
#include <owlet/engine/scene.h>
#include <owlet/gl/core.h>

namespace example {
using namespace owlet;

struct ExampleSceneImplementation;

struct ExampleScene : engine::Scene {
    ExampleScene(gl::Context* gl);
    // Inherited via Scene
    void Load() override;
    void Unload() override;

    void Update(float dt) override;
    void OnInput(int32 key_code, int32 scan_code, int32 key_action, int32 key_mode) override;
    void OnCursorPositionChanged(float delta_x, float delta_y);

  protected:
    std::unique_ptr<ExampleSceneImplementation> m_impl;
};
}    // namespace example
