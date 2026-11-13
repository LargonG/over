#pragma once

#include <owlet/engine/app.h>

namespace owlet::utils {

using gl::Context;
using os::Window;

struct DefaultApp : engine::App<DefaultApp> {
    DefaultApp() : engine::App<DefaultApp>() {}
    virtual ~DefaultApp() {}

    virtual void Update(Context* /*gl*/, float /*dt*/) {}
    virtual void OnError(int32 /*err_code*/, std::string_view /*description*/) {}

    virtual void OnInput(Window& /*window*/, int32 /*key_code*/, int32 /*scan_code*/, int32 /*action*/,
                         int32 /*mode*/) {}

    virtual void OnMouseButton(Window& /*window*/, int32 /*button_key*/, int32 /*button_action*/,
                               int32 /*button_mods*/) {}
    virtual void OnCursorPosition(Window& /*window*/, float /*cursor_x*/, float /*cursor_y*/) {}
    virtual void OnCursorPositionChanged(Window& /*window*/, float /*delta_x*/, float /*delta_y*/) {}

  protected:
};

}    // namespace owlet::utils
