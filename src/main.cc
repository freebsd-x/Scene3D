// 3D Demo: a scene in an app's window. The engine is sdk/x3d; the scenes are in scenes.cc.

#include "scenes.h"
#include "x3d_view/scene_view.h"
#include "x3d_view/texture_file.h"

#include "xkit/application.h"
#include "xkit/file_dialog.h"
#include "xkit/translator.h"
#include "xkit/widget.h"

#include <cerrno>
#include <cstdio>
#include <expected>
#include <unistd.h>
#include <vector>

using namespace fbx::xkit;
using fbx::x3d::Hit;
using fbx::x3d::SceneView;

namespace {
constexpr size_t kModel = 2;   // which stage a model from a file is

// A model from an open file: all of it must be in that one file (.glb, or a .gltf that
// names no other), since the one file is all the user gave us.
std::expected<fbx::x3d::Model, std::string> modelFrom(int fd) {
    std::string bytes;
    char some[1 << 16];
    for (ssize_t n; (n = ::read(fd, some, sizeof some)) != 0;) {
        if (n < 0) {
            if (errno == EINTR) continue;
            return std::unexpected(std::string{"it can't be read"});
        }
        if (bytes.size() + static_cast<size_t>(n) > (size_t{256} << 20)) return std::unexpected(std::string{"it's over 256 MB"});
        bytes.append(some, static_cast<size_t>(n));
    }
    fbx::x3d::GltfSource from;
    from.picture = [](std::string_view picture, const fbx::x3d::Texture::Options& o) { return fbx::x3d::textureFromBytes(picture, o); };
    return fbx::x3d::loadGltf(bytes, from);
}
}  // namespace

int main() {
    std::vector<demo::Stage> stages{demo::shapes(), demo::planets(), demo::Stage{}};
    size_t now = 0;
    XBusClient* bus = nullptr;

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
    const auto show = [&](size_t which) {
        now = which;
        auto& s = stages[now];
        view->setScene(s.scene);
        view->setOrbit(true, s.middle);
        s.light->light->power = s.power * light->value();
        told->setText("");
    };
    std::shared_ptr<SegmentedControlWidget> choose;
    // A model the user picks; none picked, or one that can't be shown: what was there stays.
    const auto open = [&] {
        if (!bus) return;
        XFileDialog::pickToOpen(*bus, tr("Open a 3D Model"), "", [&](XFileDialog::Picked p) {
            choose->setSelected(static_cast<int>(now));
            if (p.cancelled) return view->redraw();
            if (!p.fd) return told->setText(trf("Couldn't open that file: {0}", {p.error}));
            auto read = modelFrom(p.fd.get());
            if (!read) {
                std::fprintf(stderr, "scene3d: %s: %s\n", p.path.c_str(), read.error().c_str());
                return told->setText(tr("This model can't be read."));
            }
            const size_t without = read->left_out.size();
            for (const auto& what : read->left_out) std::fprintf(stderr, "scene3d: %s: shown without %s\n", p.path.c_str(), what.c_str());
            demo::Stage made = demo::model(std::move(*read));
            if (!made.scene) return told->setText(tr("This model has nothing to show."));
            stages[kModel] = std::move(made);
            choose->setSelected(static_cast<int>(kModel));
            show(kModel);
            if (without) told->setText(trf("Shown without {0} of its features.", {std::to_string(without)}));
        });
    };
    choose = std::make_shared<SegmentedControlWidget>(std::vector<std::string>{tr("Shapes"), tr("Planets"), tr("Model")}, 0, [&](int i) {
        if (static_cast<size_t>(i) == kModel && !stages[kModel].scene) return open();   // (none yet: pick one)
        show(static_cast<size_t>(i));
    });
    const auto another = std::make_shared<ButtonWidget>(tr("Open model…"), open);
    another->setFontSize(textSize(TextRole::Body));
    another->setFixedSize(0, 28);
    const auto reset = std::make_shared<ButtonWidget>(tr("Reset view"), look);
    reset->setFontSize(textSize(TextRole::Body));
    reset->setFixedSize(0, 28);

    // Two rows: in one they ran out of a narrow window, or one shown at 200%.
    const auto row = [](std::vector<std::shared_ptr<Widget>> in) {
        auto r = std::make_shared<FlexRow>(std::move(in));
        r->setCrossAxisAlignment(CrossAxisAlignment::Center);
        r->setGap(space::m);
        return r;
    };
    const auto apart = std::make_shared<Spacer>(0, 0, true);
    told->setWrap(true);
    const auto bar = std::make_shared<FlexColumn>(std::vector<std::shared_ptr<Widget>>{
        row({choose, another, told}),
        row({words(tr("Lighting"), ThemeRole::Text), light, words(tr("Motion"), ThemeRole::Text), moving, apart, reset})});
    bar->setCrossAxisAlignment(CrossAxisAlignment::Stretch);
    bar->setGap(space::s);
    bar->setPadding(space::m);
    bar->setBackgroundColor(ThemeRole::Surface);

    const auto root = std::make_shared<FlexColumn>(std::vector<std::shared_ptr<Widget>>{view, bar});
    root->setBackgroundColor(ThemeRole::Background);

    return XApplication::Run(root, "/tmp/freebsdx.sock", false, false, [&](XBusClient& xbus) {
        bus = &xbus;
        XApplication::setTitle(tr("3D Demo"));
        if (!SceneView::prepare()) told->setText(trf("This computer can't draw in 3D: {0}", {SceneView::problem()}));
    });
}
