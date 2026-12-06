#include <owlet/engine/core.h>

#include <shm/app.h>

namespace owlet {

void Run() {
    auto app = std::make_unique<shm::App>();
    app->Run();
}

WL_DEF_EMPTY_CALLBACKS

}    // namespace owlet
