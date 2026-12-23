// Live shadows (the core's Scene::shadow, its TECHNICAL 5k; here TECHNICAL 4
// "Live shadows"): what the game puts a shadow under casts its own shape from
// the scene's sun instead. The game's own are taken out of the picture: a flat
// quad at each vehicle's foot, and the ambulance's projected on the road. At
// level 0 this object is not used at all. Our code (MIT).
#pragma once
#include "core/video/scene.h"
#include "core/video/scene_extras.h"
#include "wide.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace siren {

class Shadows : public FullWidth {
    static constexpr float UNIT = 10;             // units in a metre
    static constexpr float NEAR_BY = 90 * UNIT;   // vehicles further off keep the game's shadow
    static constexpr float RANGE = 125 * UNIT;    // the core fades shadows from three quarters of this: whole up to NEAR_BY
    static constexpr float CONTACT = 0.7f;        // the light lost right under a vehicle
    static constexpr uint32_t AMBULANCE = 0x053a3a, AMBULANCE_SHADOW = 0x04035c;   // static nodes (program_map.csv)
    static constexpr uint32_t PATCH_TEX[2] = {0x0012012d, 0x001e00a9};             // the flat quads' textures

    // a placed node of the walk (depth 2) and the models drawn below it
    struct Node { uint32_t top, first, count; bool ambulance, shadow; float own[4][3]; };
    // a vehicle that casts: its box along its own axes, from its place (view space, unit axes)
    struct Caster { float at[3], axis[3][3], lo[3], hi[3]; float up = 0; };   // up: metres over the ground, where the game says so

    mutable std::vector<Node> nodes_;
    mutable bool have_world_ = false;
    mutable float world_[4][3] = {};   // world -> view space

    static float dot(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

    // the whole-screen viewports of the world (not the patient's, the monitor's or the HUD's)
    static bool world_view(const m3::Scene& s, uint32_t vp) {
        return vp < s.viewports.size() && s.viewports[vp].priority < 2 && s.viewports[vp].x <= 1 && s.viewports[vp].x + s.viewports[vp].w >= 495;
    }
    // a placed node's axes and place in view space; false: no room in it
    bool frame(const Node& n, Caster& c) const {
        for (int r = 0; r < 4; r++) {
            float v[3];
            for (int j = 0; j < 3; j++) v[j] = n.own[r][0] * world_[0][j] + n.own[r][1] * world_[1][j] + n.own[r][2] * world_[2][j] + (r == 3 ? world_[3][j] : 0);
            const float l = r == 3 ? 1 : std::sqrt(dot(v, v));
            if (!(l > 1e-6f)) return false;
            for (int j = 0; j < 3; j++) (r == 3 ? c.at : c.axis[r])[j] = v[j] / l;
        }
        for (int j = 0; j < 3; j++) { c.lo[j] = 1e9f; c.hi[j] = -1e9f; }
        return true;
    }
    static void widen(Caster& c, const float* p) {
        const float d[3] = {p[0] - c.at[0], p[1] - c.at[1], p[2] - c.at[2]};
        for (int a = 0; a < 3; a++) { const float x = dot(d, c.axis[a]); c.lo[a] = std::min(c.lo[a], x); c.hi[a] = std::max(c.hi[a], x); }
    }
    // the six vertices from k: the flat quad the game draws under a vehicle
    static bool patch(const m3::Scene& s, uint32_t k, const Caster& c) {
        if (std::find(std::begin(PATCH_TEX), std::end(PATCH_TEX), s.alpha[k].tex0) == std::end(PATCH_TEX)) return false;
        Caster q = c;
        for (int j = 0; j < 3; j++) { q.lo[j] = 1e9f; q.hi[j] = -1e9f; }
        for (uint32_t i = k; i < k + 6; i++) widen(q, s.alpha[i].pos);
        const float w = q.hi[0] - q.lo[0], h = q.hi[1] - q.lo[1], l = q.hi[2] - q.lo[2];
        return h < 0.5f && w > 14 && w < 60 && l > 40 && l < 130;
    }
    // a car that may leave the ground has a second shadow, a placed node of its own: one black
    // quad, solid and untextured, on the ground right below the car however high it is
    static bool ground_quad(const m3::Scene& s, const Node& n) {
        if (n.count != 1) return false;
        const m3::SceneInstance& in = s.instances[n.first];
        if (in.opaque_count != 6 || in.alpha_count || !world_view(s, in.viewport)) return false;
        const m3::SceneVertex& v = s.opaque[in.first_opaque];
        return !v.tex0 && !(v.color & 0xffffff);
    }
    // out of the picture: polygons of no size
    static void take_out(std::vector<m3::SceneVertex>& v, uint32_t first, uint32_t count) {
        for (uint32_t i = first; i < first + count; i++) std::copy(v[first].pos, v[first].pos + 3, v[i].pos);
    }

public:
    int level = 0;   // 1 live, 2 live, high (0: not used)

    void begin(uint32_t) const override { nodes_.clear(); have_world_ = false; }
    bool keep_hidden() const override { return level > 0; }   // whole vehicles cast, not only the sides the eye sees

    Car at_car_node(const CarNode& cn, m3::SceneDraw& d) const override {
        if (!cn.placed) return Car::Walk;
        Node n{cn.top, uint32_t(d.scene().instances.size()), 0, false, (cn.child & 0xffffff) == AMBULANCE_SHADOW, {}};
        for (int r = 0; r < 4; r++) std::copy(cn.own[r], cn.own[r] + 3, n.own[r]);
        nodes_.push_back(n);
        if (!have_world_ || n.shadow) {
            const auto c = d.coord();
            for (int r = 0; r < 4; r++)
                for (int j = 0; j < 3; j++)
                    world_[r][j] = cn.parent[r][0] * c[0][j] + cn.parent[r][1] * c[1][j] + cn.parent[r][2] * c[2][j] + (r == 3 ? c[3][j] : 0.0f);
            have_world_ = true;
        }
        return Car::Walk;
    }
    // (the first static node of each branch: below the placed node walked last)
    At at_node(NodeAsk& a) const override {
        if (a.addr == AMBULANCE && !nodes_.empty()) nodes_.back().ambulance = true;
        return At::Walk;
    }
    void after_car_node(const CarNode& cn, uint32_t, m3::SceneDraw& d) const override {
        if (cn.placed && !nodes_.empty()) nodes_.back().count = uint32_t(d.scene().instances.size()) - nodes_.back().first;
    }

    void built(m3::Scene& s) const override {
        FullWidth::built(s);
        s.shadow.level = level;
        if (!level || !have_world_) return;
        std::vector<Caster> casters;
        uint32_t sun_vp = ~0u;   // the viewport the game's own shadows are in: its sun
        auto cast = [&](const Node& n, Caster& c) {
            for (uint32_t i = n.first; i < n.first + n.count; i++) {
                m3::SceneInstance& in = s.instances[i];
                if (!world_view(s, in.viewport)) continue;
                for (uint32_t k = in.first_opaque; k < in.first_opaque + in.opaque_count; k++) widen(c, s.opaque[k].pos);
                for (uint32_t k = in.first_hidden; k < in.first_hidden + in.hidden_count; k++) widen(c, s.hidden[k].pos);
                s.mark_caster(in);
            }
        };
        std::vector<const Node*> grounds;
        for (const Node& n : nodes_)
            if (ground_quad(s, n)) grounds.push_back(&n);
        const Node* shadow = nullptr;
        for (const Node& n : nodes_) {
            if (n.shadow) shadow = &n;
            Caster c;
            if (n.shadow || n.ambulance || !n.count || !frame(n, c)) continue;
            float reach = NEAR_BY;
            const Node* ground = nullptr;
            for (const Node* g : grounds)
                if (g != &n && std::fabs(g->own[3][0] - n.own[3][0]) < 1 && std::fabs(g->own[3][2] - n.own[3][2]) < 1 && n.own[3][1] > g->own[3][1]) ground = g;
            if (ground) {   // (up to 0.4 m between the two on the road)
                c.up = std::max(0.0f, (n.own[3][1] - ground->own[3][1]) / UNIT - 0.4f);
                if (c.up > 0) {   // in the air: its shadow comes in with the distance's fade, not at once
                    reach = RANGE;
                    take_out(s.opaque, s.instances[ground->first].first_opaque, 6);
                }
            }
            if (dot(c.at, c.at) > reach * reach) continue;
            bool found = false;
            for (uint32_t i = n.first; i < n.first + n.count; i++) {
                m3::SceneInstance& in = s.instances[i];
                if (!world_view(s, in.viewport)) continue;
                for (uint32_t k = in.first_alpha; k + 6 <= in.first_alpha + in.alpha_count; k += 6)
                    if (patch(s, k, c)) { take_out(s.alpha, k, 6); found = true; sun_vp = in.viewport; }
            }
            if (!found) continue;
            if (ground) take_out(s.opaque, s.instances[ground->first].first_opaque, 6);
            cast(n, c);
            if (c.lo[0] < c.hi[0]) casters.push_back(c);
        }
        if (shadow && shadow->count) {   // the ambulance: its body at its shadow's place, and what stands there with it (its wheels)
            auto away = [&](const Node& n, const Node& to) { return std::hypot(n.own[3][0] - to.own[3][0], n.own[3][1] - to.own[3][1], n.own[3][2] - to.own[3][2]); };
            const Node* body = nullptr;
            for (const Node& n : nodes_)
                if (n.ambulance && n.count && away(n, *shadow) < 2 * UNIT && (!body || away(n, *shadow) < away(*body, *shadow))) body = &n;
            Caster c;
            if (body && frame(*body, c)) {
                cast(*body, c);
                for (const Node& n : nodes_)
                    if (&n != body && n.top == body->top && !n.shadow && away(n, *body) < 3 * UNIT) cast(n, c);
                for (uint32_t i = shadow->first; i < shadow->first + shadow->count; i++) {
                    const m3::SceneInstance& in = s.instances[i];
                    take_out(s.opaque, in.first_opaque, in.opaque_count);
                    take_out(s.alpha, in.first_alpha, in.alpha_count);
                    sun_vp = in.viewport;
                }
                if (c.lo[0] < c.hi[0]) casters.push_back(c);
            }
        }
        if (casters.empty() || sun_vp >= s.viewports.size()) return;

        // view space to the world's (its axes are of unit length, at right angles)
        auto direction = [&](const float* v, float* out) { for (int r = 0; r < 3; r++) out[r] = dot(v, world_[r]); };
        const m3::SceneViewport& v = s.viewports[sun_vp];
        direction(v.sun, s.shadow.sun);
        if (!(s.shadow.sun[1] > 0.05f)) s.shadow.sun[1] = 0.05f;   // (never from below the road)
        std::copy(&world_[0][0], &world_[0][0] + 12, &s.shadow.world[0][0]);
        // what a level road loses without its sun, and a fifth more: by day as dark as the game's own
        const float sun = v.sun_intensity * s.shadow.sun[1];
        s.shadow.strength = std::clamp(1.2f * sun / std::max(sun + v.ambient, 1e-3f), 0.0f, 0.65f);
        s.shadow.contact = CONTACT;
        s.shadow.range = RANGE;
        s.shadow.unit = UNIT;
        std::sort(casters.begin(), casters.end(), [](const Caster& a, const Caster& b) { return (a.up > 0) != (b.up > 0) ? a.up > 0 : dot(a.at, a.at) < dot(b.at, b.at); });   // those in the air first: only the first ten count
        s.shadow.feet.clear();
        for (const Caster& c : casters) {   // the middle of its box, on the ground
            m3::SceneShadow::Foot f;
            float p[3];
            for (int j = 0; j < 3; j++) p[j] = c.at[j] + c.axis[0][j] * (c.lo[0] + c.hi[0]) / 2 + c.axis[1][j] * c.lo[1] + c.axis[2][j] * (c.lo[2] + c.hi[2]) / 2 - world_[3][j];
            direction(p, f.at);
            direction(c.axis[0], f.side);
            direction(c.axis[2], f.along);
            f.half[0] = (c.hi[0] - c.lo[0]) / 2;
            f.half[1] = (c.hi[2] - c.lo[2]) / 2;
            f.pale = 1 - 1 / (1 + 0.6f * c.up);   // 1 m up: 0.63 of its shadow left, 4 m: 0.29
            s.shadow.feet.push_back(f);
        }
        s.shadow.on = true;
    }
};

} // namespace siren
