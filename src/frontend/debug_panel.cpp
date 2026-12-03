#include "frontend.hpp"
//
#include <format>
#include "engine.hpp"
#include "engine/util/platform/platform.hpp"
#include "gui/common.hpp"
#include "gui/global.hpp"

namespace plt = util::platform;
static constexpr uint64_t NS_PER_SECOND = 1'000'000'000;
static constexpr uint32_t BLACK = 0x00'00'00'FF;

void frontend::drawDebugPanel(Engine& engine) {
    static uint64_t updateTimer = 1001;
    static plt::MemoryUsage memUsage = plt::MemoryUsage(0, 0);
    const Window& window = engine.getWindow();
    updateTimer += window.getRealFrameDelayMs();
    if (updateTimer > 1000) {
        updateTimer = 0;
        memUsage = plt::getMemoryUsage();
    }

    pw::CanvasProps canvas;
    canvas.size = IntPoint(220, 100);
    canvas.pos = IntPoint(pw::global::windowSize.x - canvas.size.x, 0);
    canvas.color = BLACK;

    pw::Canvas c(canvas);
    pw::label(c, std::format("FPS|TPS: {}", NS_PER_SECOND / std::max<uint64_t>(window.getRealFrameDelayNs(), 1)));
    pw::label(c, std::format("Frame|tick time MS: {}", window.getRealFrameDelayMs()));
    pw::label(c, std::format("Mem reserved MB: {}", memUsage.reservedMB));
    pw::label(c, std::format("Mem used MB    : {}", memUsage.usedMB));
}
