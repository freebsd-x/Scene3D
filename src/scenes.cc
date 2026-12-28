#include "scenes.h"

#include "xkit/translator.h"

namespace demo {

using namespace fbx::x3d;
using fbx::xkit::tr;

namespace {

// The light of a room, and of the sun in it: the same in every scene.
constexpr Color kRoomLight{0.24f, 0.26f, 0.32f}, kSunlight{1, 0.96f, 0.88f};

// A ring lying flat, `thick` through: a shape made here, a corner at a time.
std::shared_ptr<const Mesh> ring(float radius, float thick, int around = 96, int across = 24, float flat = 1) {
    std::vector<Vertex> v;
    std::vector<uint32_t> i;
    for (int a = 0; a <= around; ++a)
        for (int b = 0; b <= across; ++b) {
            const float u = 2 * kPi * static_cast<float>(a) / static_cast<float>(around), w = 2 * kPi * static_cast<float>(b) / static_cast<float>(across);
            const Vec3 out{std::sin(u), 0, std::cos(u)};
            const Vec3 at = out * (radius + thick * std::cos(w)) + Vec3{0, thick * flat * std::sin(w), 0};
            v.push_back({.at = at, .normal = normalize(out * std::cos(w) * flat + Vec3{0, std::sin(w), 0}),
                         .u = static_cast<float>(a) / static_cast<float>(around), .v = static_cast<float>(b) / static_cast<float>(across),
                         .tangent = {std::cos(u), 0, -std::sin(u), 1}});
        }
    const auto row = static_cast<uint32_t>(across + 1);
    for (uint32_t a = 0; a < static_cast<uint32_t>(around); ++a)
        for (uint32_t b = 0; b < static_cast<uint32_t>(across); ++b) {
            const uint32_t p = a * row + b, q = p + row;
            i.insert(i.end(), {p, q, p + 1, p + 1, q, q + 1});
        }
    return Mesh::make(std::move(v), std::move(i));
}

Node& camera(Stage& s, float degrees_up) {
    Node& eye = s.scene->root().add("camera");
    eye.camera = Camera{.fov_y = degrees(degrees_up)};
    eye.move = s.from;
    eye.lookAt(s.middle);
    return eye;
}

}  // namespace

Stage shapes() {
    Stage s{.scene = std::make_shared<Scene>(), .power = 1, .middle = {0, 0.3f, 0.1f}, .from = {2.7f, 3.3f, 6.9f}};
    Scene& scene = *s.scene;
    Node& root = scene.root();
    scene.sky = Color::fromSrgb(30, 36, 50);
    scene.ambient = kRoomLight;

    // The table they're on.
    Node& table = root.add(Mesh::box({5.4f, 0.12f, 3.6f}), {.base = Color::fromSrgb(148, 156, 170), .rough = 0.85f});
    table.name = tr("Table");
    table.move.y = -0.06f;

    Node& cube = root.add(Mesh::box({0.9f, 0.9f, 0.9f}), {.base = Color::fromSrgb(64, 132, 246), .rough = 0.35f});
    cube.name = tr("Cube");
    cube.move = {-1.7f, 0.47f, 0.5f};

    Node& ball = root.add(Mesh::sphere(0.5f, 64), {.base = Color::fromSrgb(214, 58, 62), .rough = 0.22f});
    ball.name = tr("Ball");
    ball.move = {-0.55f, 0.5f, -0.6f};

    Node& gold = root.add(ring(0.42f, 0.17f), {.base = Color::fromSrgb(255, 200, 96), .metal = 1, .rough = 0.3f});
    gold.name = tr("Gold ring");
    gold.move = {0.75f, 0.75f, -0.5f};

    Node& chalk = root.add(Mesh::sphere(0.36f, 48), {.base = Color::fromSrgb(236, 234, 226), .rough = 1});
    chalk.name = tr("Chalk ball");
    chalk.move = {1.9f, 0.36f, -0.3f};

    Node& glass = root.add(Mesh::box({1.0f, 0.9f, 0.08f}), {.base = {0.45f, 0.85f, 0.75f, 0.35f}, .rough = 0.08f, .alpha = AlphaMode::Blend});
    glass.name = tr("Glass");
    glass.move = {0.35f, 0.45f, 0.95f};
    glass.turn = Quat::around({0, 1, 0}, degrees(-12));

    Node& sun = root.add("sun");
    sun.light = Light{.color = kSunlight, .power = s.power};
    sun.turn = Quat::looking({-0.6f, -1, -0.55f});
    s.light = &sun;
    Node& lamp = root.add("lamp");
    lamp.light = Light{.kind = Light::Kind::Point, .color = {0.45f, 0.6f, 1}, .power = 1.2f};
    lamp.move = {2.4f, 1.6f, 1.6f};
    camera(s, 36);

    s.move = [&cube, &gold, &ball, at = 0.0f](float seconds) mutable {
        at = std::fmod(at + seconds, 1000 * kPi);
        cube.turn = Quat::around({0, 1, 0}, at * 0.7f);
        gold.turn = Quat::around({0, 1, 0}, at) * Quat::around({1, 0, 0}, degrees(70));
        const float bounce = std::abs(std::sin(at * 2));
        ball.move.y = 0.5f + bounce * 0.6f;
    };
    s.move(0.35f);
    return s;
}

Stage planets() {
    Stage s{.scene = std::make_shared<Scene>(), .power = 14, .from = {0, 5.2f, 10.5f}};
    Scene& scene = *s.scene;
    scene.sky = Color::fromSrgb(6, 8, 18);
    scene.ambient = {0.05f, 0.05f, 0.07f};
    const auto ball = Mesh::sphere(1, 64);

    Node& sun = scene.root().add(ball, {.base = {0, 0, 0}, .rough = 1, .glow = {1.5f, 0.95f, 0.35f}});
    sun.name = tr("The Sun");
    sun.scale = {0.95f, 0.95f, 0.95f};
    Node& light = scene.root().add("light");
    light.light = Light{.kind = Light::Kind::Point, .color = {1, 0.95f, 0.85f}, .power = s.power};
    s.light = &light;

    struct Planet {
        const char* name;
        float away, size, years, days, lean;
        Color color;
    };
    const std::array all{Planet{"Mercury", 1.7f, 0.13f, 1.6f, 0.3f, 0, Color::fromSrgb(168, 156, 146)},
                         Planet{"Venus", 2.4f, 0.24f, 1.15f, 0.2f, 3, Color::fromSrgb(232, 200, 140)},
                         Planet{"Earth", 3.3f, 0.27f, 0.85f, 3, 23, Color::fromSrgb(64, 124, 220)},
                         Planet{"Mars", 4.2f, 0.19f, 0.65f, 2.9f, 25, Color::fromSrgb(206, 96, 58)},
                         Planet{"Saturn", 5.6f, 0.46f, 0.35f, 5, 27, Color::fromSrgb(224, 196, 146)}};
    struct Going {
        Node *arm, *planet;
        float years, days, lean;
    };
    std::vector<Going> going;
    for (const Planet& p : all) {
        scene.root().add(ring(p.away, 0.008f, 160, 6), {.base = {0, 0, 0}, .rough = 1, .glow = {0.05f, 0.06f, 0.1f}}).name = "path";
        Node& arm = scene.root().add();   // turned, it carries the planet round
        Node& planet = arm.add(ball, {.base = p.color, .rough = 0.75f});
        planet.name = tr(p.name);
        planet.move = {p.away, 0, 0};
        planet.scale = {p.size, p.size, p.size};
        going.push_back({&arm, &planet, p.years, p.days, degrees(p.lean)});
    }
    Node& moon = going[2].planet->add(ball, {.base = Color::fromSrgb(190, 190, 194), .rough = 0.95f});
    moon.name = tr("Moon");
    moon.move = {1.9f, 0, 0};
    moon.scale = {0.27f, 0.27f, 0.27f};
    Node& rings = going[4].planet->add(ring(1.75f, 0.42f, 128, 24, 0.02f), {.base = Color::fromSrgb(206, 182, 140, 0.75f), .rough = 0.9f, .alpha = AlphaMode::Blend});
    rings.name = tr("Saturn's rings");
    camera(s, 38);

    s.move = [going, at = 0.0f](float seconds) mutable {
        at = std::fmod(at + seconds, 4000 * kPi);
        for (size_t i = 0; i < going.size(); ++i) {
            const Going& g = going[i];
            g.arm->turn = Quat::around({0, 1, 0}, at * g.years * 0.5f + static_cast<float>(i) * 1.9f);
            g.planet->turn = Quat::around({0, 0, 1}, g.lean) * Quat::around({0, 1, 0}, at * g.days * 0.4f);
        }
    };
    s.move(1);
    return s;
}

namespace {
// The room a node and all under it take, in the world.
void roomOf(const Node& n, const Mat4& above, Box& room) {
    const Mat4 world = above * n.placement();
    for (const Part& p : n.parts)
        if (p.mesh) room.add(transformed(world, p.mesh->bounds()));
    for (const auto& c : n.children()) roomOf(*c, world, room);
}
}  // namespace

Stage model(Model m) {
    Stage s;
    Box room;
    if (m.root) roomOf(*m.root, {}, room);
    if (room.empty() || !finite(room.low) || !finite(room.high)) return s;
    const float size = std::max(length(room.high - room.low), 1e-4f);
    s.scene = std::make_shared<Scene>();
    s.scene->sky = Color::fromSrgb(30, 34, 44);
    s.scene->ambient = kRoomLight;
    // Stood on a floor at its lowest, its middle over the floor's: it turns about that.
    Node& table = s.scene->root().add(tr("Model"));
    Node& placed = table.add(std::move(m.root));
    placed.move = placed.move - Vec3{room.centre().x, room.low.y, room.centre().z};
    s.scene->root().add(Mesh::plane(size * 4, size * 4), {.base = Color::fromSrgb(120, 124, 132), .rough = 0.9f}).name = tr("Table");
    Node& sun = s.scene->root().add(tr("Sunlight"));
    sun.light = Light{.color = kSunlight, .power = 1, .shadows = true};
    // From the side, so that the shade falls where it's seen.
    sun.turn = Quat::looking(Vec3{-4, -5, 1});
    s.light = &sun;
    s.power = 1;
    s.middle = {0, (room.high.y - room.low.y) / 2, 0};
    s.from = s.middle + Vec3{11, 8, 20} * (size / 16);
    Node& eye = camera(s, 40);
    eye.camera->near = size / 200;
    eye.camera->far = size * 40;
    // It turns to be seen from every side; and moves as its file says, if that says anything.
    s.move = [&table, moves = std::move(m.animations), at = 0.0f](float seconds) mutable {
        at += seconds;
        if (!moves.empty()) moves.front().apply(at);
        table.turn = Quat::around({0, 1, 0}, at * 0.5f);
    };
    return s;
}

}  // namespace demo
