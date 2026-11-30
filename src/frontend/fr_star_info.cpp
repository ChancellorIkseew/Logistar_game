#include "frontend.hpp"
//
#include <format>
#include <MINGUI/widgets/container.hpp>
#include <MINGUI/widgets/label.hpp>
#include "engine.hpp"
#include "level.hpp"

class FrStarInfo : public Container {
    Label* x = nullptr;
    Label* y = nullptr;
    Label* name = nullptr;
    Engine& engine;
public:
    FrStarInfo(Engine& engine) :
        Container(Align::center | Align::right, Orientation::horizontal), engine(engine) {
        auto names = addNode(new Layout(Orientation::vertical));
        names->addNode(new Label("X"));
        names->addNode(new Label("Y"));
        names->addNode(new Label("Name"));
        auto stats = addNode(new Layout(Orientation::vertical));
        x = stats->addNode(new Label("0"));
        y = stats->addNode(new Label("0"));
        name = stats->addNode(new Label("0"));
    }

    void callback(UIContext& context) {
        const FloatPoint world_pos = engine.getLevel().getCamera().fromScreenToMap(engine.getWindow().getInput().getMouseCoord());
        auto star = engine.getLevel().getMap().findNearestStar(world_pos);
        if (!star)
            return;
        x->setText(std::format("{}", star->pos.x));
        y->setText(std::format("{}", star->pos.y));
        name->setText(std::format("{}{}-{}", char('A' + char((star->pos.x + 1000.f) / 100.f)),
            int((star->pos.y + 1000.f) / 100.f), star->index_in_chunk + 1));
        markDirty();
    }
};

std::unique_ptr<Container> frontend::initStarInfo(Engine& engine) {
    return std::make_unique<FrStarInfo>(engine);
}
