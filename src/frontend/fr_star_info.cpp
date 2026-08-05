#include "frontend.hpp"
//
#include <format>
//#include <ranges>
#include <MINGUI/widgets/container.hpp>
#include <MINGUI/widgets/label.hpp>
#include "engine.hpp"
#include "level.hpp"
#include "map.hpp"
#include "player/camera.hpp"

class FrStarInfo : public Container {
    Label* x = nullptr;
    Label* y = nullptr;
    const Map& map;
    const Camera& camera;
public:
    FrStarInfo(const Map& map, const Camera& camera) :
        Container(Align::center | Align::right, Orientation::horizontal), map(map), camera(camera) {
        auto names = addNode(new Layout(Orientation::vertical));
        names->addNode(new Label("X"));
        names->addNode(new Label("Y"));
        auto stats = addNode(new Layout(Orientation::vertical));
        x = stats->addNode(new Label("0"));
        y = stats->addNode(new Label("0"));
    }

    void callback(UIContext& context) {
        const Point mouse_pos = context.getMousePosition();
        const PixelCoord world_pos = camera.fromScreenToMap(PixelCoord(mouse_pos.x, mouse_pos.y));
        const Chunk chunk = map.getChunkByWorldPosition(world_pos.x, world_pos.y);

        //find closest star

        x->setText(std::format("{}", 0));
        y->setText(std::format("{}", 0));
    }
};

std::unique_ptr<Container> frontend::initStarInfo(Engine& engine) {
    Level& level = engine.getLevel();
    return std::make_unique<FrStarInfo>(level.getMap(), level.getCamera());
}
