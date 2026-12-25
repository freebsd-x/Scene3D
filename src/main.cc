// 3D Demo: a scene in an app's window. The engine is sdk/x3d; the scenes are in scenes.cc.

#include "scenes.h"
#include "x3d_view/scene_view.h"

#include "xkit/application.h"
#include "xkit/translator.h"
#include "xkit/widget.h"

using namespace fbx::xkit;
using fbx::x3d::Hit;
using fbx::x3d::SceneView;

int main() {
    std::array stages{demo::shapes(), demo::planets()};
    size_t now = 0;

    const auto view = std::make_shared<SceneView>(stages[0].scene);
    view->setFlexGrow(1);
    view->setOrbit(true, stages[0].middle);
    view->setAccessibilityLabel(tr("A 3D scene: drag to turn it, scroll to zoom"));
    view->onFrame([&](float seconds) { stages[now].move(seconds); });
    view->setPlaying(true);

    const auto words = [](std::string text, ThemeRole role) {
        auto t = std::make_shared<TextWidget>(std::move(text), textSize(TextRole::Body));
        t->setColor(role);
        return t;
    };
    const auto told = words(tr("Drag to turn it, scroll to zoom, click a thing to see its name."), ThemeRole::TextSecondary);
    told->setFlexGrow(1);
    view->onTap([&](const std::optional<Hit>& hit) {
        // (A thing's part may be nameless, or a line that's only drawn: then what it's in.)
        const auto* n = hit ? hit->node : nullptr;
        while (n && (n->name.empty() || n->name == "path")) n = n->parent();
        told->setText(n ? n->name : tr("Nothing there."));
    });

    const auto light = std::make_shared<SliderWidget>(1.0f, 0.0f, 2.0f, [&](float v) {
        auto& s = stages[now];
        s.light->light->power = s.power * v;
        view->redraw();
    });
    light->setFixedSize(140, 0);
    light->setAccessibilityLabel(tr("Lighting"));
    const auto moving = std::make_shared<SwitchWidget>(true, [&](bool on) { view->setPlaying(on); });
    moving->setAccessibilityLabel(tr("Motion"));

    const auto look = [&] {   // as at first
        auto& s = stages[now];
        auto* eye = s.scene->root().find("camera");
        eye->move = s.from;
        eye->lookAt(s.middle);
        view->redraw();
    };
    const auto choose = std::make_shared<SegmentedControlWidget>(std::vector<std::string>{tr("Shapes"), tr("Planets")}, 0, [&](int i) {
        now = static_cast<size_t>(i);
        auto& s = stages[now];
        view->setScene(s.scene);
        view->setOrbit(true, s.middle);
        s.light->light->power = s.power * light->value();
        told->setText("");
    });
    const auto reset = std::make_shared<ButtonWidget>(tr("Reset view"), look);
    reset->setFontSize(textSize(TextRole::Body));
    reset->setFixedSize(0, 28);

    const auto bar = std::make_shared<FlexRow>(std::vector<std::shared_ptr<Widget>>{
        choose, told, words(tr("Lighting"), ThemeRole::Text), light, words(tr("Motion"), ThemeRole::Text), moving, reset});
    bar->setCrossAxisAlignment(CrossAxisAlignment::Center);
    bar->setGap(space::m);
    bar->setPadding(space::m);
    bar->setBackgroundColor(ThemeRole::Surface);

    const auto root = std::make_shared<FlexColumn>(std::vector<std::shared_ptr<Widget>>{view, bar});
    root->setBackgroundColor(ThemeRole::Background);

    return XApplication::Run(root, "/tmp/freebsdx.sock", false, false, [&](XBusClient&) {
        XApplication::setTitle(tr("3D Demo"));
        if (!SceneView::prepare()) told->setText(trf("This computer can't draw in 3D: {0}", {SceneView::problem()}));
    });
}
