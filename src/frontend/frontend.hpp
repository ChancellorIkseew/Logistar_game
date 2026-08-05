#pragma once
#include <memory>

class Engine;
namespace mingui { class Container; }
using namespace mingui;

namespace frontend {
    std::unique_ptr<Container> initStarInfo(Engine& engine);
}
