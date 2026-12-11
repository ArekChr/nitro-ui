#pragma once

#include <uv.h>

namespace margelo::nitro::core {
// The libuv loop of the ArkTS main thread, which is also the thread that runs JavaScript.
// The runtime sets it before evaluating any bundle.
void setHarmonyMainLoop(uv_loop_t* loop);
uv_loop_t* harmonyMainLoop();
} // namespace margelo::nitro::core
