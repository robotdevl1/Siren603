// Siren603's game: app::GameModule (core/src/core/app/game_module.h) for
// Emergency Call Ambulance (MAME `eca`). Most hooks still do nothing, as in
// core603's test app it began from; fill them as the game needs. Our code (MIT).
#pragma once
#include "core/app/game_module.h"
#include "core/app/headless.h"
#include "core/ui/frontend.h"
#include "core/ui/logo.h"
#include "core/ui/prepare.h"
#include "core/ui/settings.h"
#include "core/video/wide_layout.h"
#include "backup.h"
#include "cabinet.h"
#include "drive.h"
#include "look.h"
#include "menu_sound.h"
#include "shadows.h"
#include "sound_places.h"
#include "timing.h"
#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <cstring>
#include <memory>

namespace siren {

// its lines in settings.ini
struct Lines : ui::GameLines {
    int car_shadows = 0;   // 0 the arcade's, 1 live, 2 live, high (shadows.h)
    bool load_line(const char* key, const std::string&, int v) override {
        if (strcmp(key, "car_shadows")) return false;
        car_shadows = std::clamp(v, 0, 2);
        return true;
    }
    void save_lines(FILE* f) const override { fprintf(f, "# the vehicles' shadows: 0 the arcade's, 1 live, 2 live, high\ncar_shadows = %d\n", car_shadows); }
};

// its rows in the menus: Display's Car shadows
struct Rows : ui::GameRows {
    explicit Rows(Lines& l) : opt(l) {}
    enum Id { CAR_SHADOWS };
    static int shadows_at(int quality) { return std::clamp(quality - 2, 0, 2); }   // Lowest to Medium the arcade's, High live, Highest live, high
    void set_quality(int level) override { opt.car_shadows = shadows_at(level); }
    bool quality_is(int level) const override { return opt.car_shadows == shadows_at(level); }
    void keep_quality() override { kept_ = opt.car_shadows; }
    void restore_quality() override { opt.car_shadows = kept_; }
    void rows(Slot slot, const std::string&, const ui::GameList&, std::vector<ui::GameRow>& out) const override {
        out.clear();
        if (slot != Slot::Display) return;
        ui::GameRow r;
        r.label = "Car shadows"; r.kind = ui::GameRow::CHOICE; r.id = CAR_SHADOWS;
        r.hint = "Arcade: the game's flat patches and hard-edged shadow. Live: every vehicle casts its own shape from the sun. High: finer edges, more GPU work.";
        out.push_back(r);
    }
    int rows_key(const std::string&, const ui::GameList&) const override { return 0; }
    std::string value_text(const std::string&, int id, int) const override {
        static const char* const names[3] = {"Arcade", "Live", "Live, high"};
        return id == CAR_SHADOWS ? names[std::clamp(opt.car_shadows, 0, 2)] : "";
    }
    bool toggle(const std::string&, int) const override { return false; }
    ui::Request activate(const std::string&, int id, int, int dir, ui::PageMove&) override {
        if (id != CAR_SHADOWS) return ui::Request::None;
        opt.car_shadows = (opt.car_shadows + (dir < 0 ? 2 : 1)) % 3;
        return ui::Request::SettingsChanged;
    }
    bool free_play(const std::string&) const override { return false; }
    std::vector<ui::GameChoice> choices(const ui::GameList&) const override { return {}; }
    int chosen(const std::string&, const ui::GameList&) const override { return 0; }
    void choose(const ui::GameChoice&) override {}

private:
    Lines& opt;
    int kept_ = 0;
};

// the scene's additions for this level of Car shadows (0: none, the game's walk as it is)
inline void live_shadows(m3::Scene& s, int level) {
    if (!level) { s.extras.reset(); return; }
    auto* x = dynamic_cast<Shadows*>(s.extras.get());
    if (!x) { auto made = std::make_shared<Shadows>(); x = made.get(); s.extras = made; }
    x->level = level;
}

// at the wheel in a game (TECHNICAL 2 "At the wheel"): not the scenes, the score or the attract mode
inline bool driving(const m3::Model3& b) {
    auto word = [&](uint32_t a) { return uint32_t(b.ram[a]) << 24 | uint32_t(b.ram[a + 1]) << 16 | uint32_t(b.ram[a + 2]) << 8 | b.ram[a + 3]; };
    return word(0x1f036c) == 6 && word(0x1f01e0) == 0xb;   // game_mode, game_scene
}

// plain widescreen
struct Wide : m3::WideLayout {
    bool frame(const m3::Scene&, int) override { return false; }
    void layers(const m3::Scene&, uint32_t*, uint32_t*, int, const uint8_t*) override {}
    void viewport_shifts(const m3::Scene&, float, std::vector<float>&) override {}
};

struct Headless : app::HeadlessGame {
    Driver driver;   // --drive and the like (tests)
    int shadows = 0;   // --live-shadows
    std::string usage() const override { return std::string(Driver::usage()) + "            [--live-shadows 1|2]  (every vehicle casts its own shadow; 2: high)\n"; }
    bool arg(const std::string& a, const std::function<std::string()>& next) override {
        if (a == "--live-shadows") { shadows = std::clamp(atoi(next().c_str()), 0, 2); return true; }
        return driver.arg(a, next);
    }
    void scene(m3::Model3&, m3::Scene& s) override { live_shadows(s, shadows); }
    bool before_power(m3::Model3&) override { return driver.ready(); }
    ui::LogoBoard logo_board() override { return siren::logo_board(); }
    void from_3d(m3::Model3& b, m3::Scene& s) override { board_timing(b); live_shadows(s, shadows); }
    void inputs(m3::Model3& b) override {
        if (b.frame == 0) backup_counters_ready(b);   // (the headless tool has no eeprom_in)
        cabinet_connect(b);
        board_timing(b);
        driver.inputs(b);
    }
};

class Module : public app::GameModule {
public:
    // ---- identity
    std::string name() const override { return "Siren603"; }
    std::string version() const override { return "0.0"; }
    ui::ProgramText program_text() const override {
        ui::ProgramText t;
        t.name = "Siren603"; t.version = "0.0";
        t.tagline = "Emergency Call Ambulance"; t.caption = "for your own ROMs";
        t.music_help = "The menus' tune. In the game, tunes and effects come from one board: Effects.";
        t.effects_help = "The game's sound: tunes, voices, crashes, traffic.";
        t.engine_label = "Siren"; t.engine_help = "The sirens alone, against the other effects."; t.engine_half = false;
        t.program = "siren603"; t.headless = "siren603_headless"; t.app_id = "org.siren603";
        return t;
    }
    std::vector<app::GameSet> sets() const override { return {{"eca", "Emergency Call Ambulance"}}; }
    std::vector<std::string> prepare_sets() const override { return {"eca"}; }
    std::string romsets() const override;   // tools/romsets.json, built in (game_module.cpp)
    std::string window_title(const std::string&) const override { return "Siren603"; }
    std::string roms_title(const std::string&) const override { return "Siren603"; }
    std::string roms_hint(const std::string&) const override { return ""; }
    std::string usage() const override { return ""; }
    app::HeadlessGame* headless() override { return &headless_; }

    // ---- set-up
    void register_looks() override { siren::register_looks(); }
    ui::GameLines* lines() override { return &lines_; }
    ui::GameRows* rows() override { return &rows_; }
    std::unique_ptr<m3::WideLayout> wide_layout() override { return std::make_unique<Wide>(); }
    void render_flags() override { shadows_ = lines_.car_shadows; }   // read by the scene thread's next walk
    void prepare(app::Shell& s) override { sh_ = &s; s.fe.did = [this](ui::FrontEnd::Did d) { menu_sound_.did(d); }; s.prep.logo_board = siren::logo_board(); s.prep.title = [](const std::string&) { return std::string("Emergency Call Ambulance"); }; }   // the menus' logo, font and title picture (look.h)
    std::vector<std::string> prepare_tags() override { return {}; }
    void prep_looked() override {}
    void attach(m3::Model3& b) override { b.hooks = std::make_shared<SoundPlaces>(); }
    void save_moved(const std::string&) override {}
    void board_ready() override { menu_sound_.start(sh_->data_root + "/eca"); }
    void stop() override { menu_sound_.stop(); }

    // ---- board life
    app::Link link() const override { return app::Link::NONE; }
    bool before_restart(m3::Model3&) override { return true; }
    void set_loaded(m3::Model3&) override {}
    void eeprom_in(m3::Model3& b, bool) override { backup_counters_ready(b); }
    void link_start(m3::Model3&) override {}
    void music(int m) override { menu_sound_.run(*sh_, m); }
    bool hold(m3::Model3&) override { return false; }
    bool booted(m3::Model3&) override { return true; }
    bool fast(m3::Model3&) override { return false; }
    void inputs(m3::Model3& b) override {
        cabinet_connect(b);
        board_timing(b);
    }
    void after_frame(m3::Model3& b) override { driving_ = driving(b); }
    void scene(m3::Model3&, m3::Scene& s) override { live_shadows(s, shadows_); }
    std::string slow_status(m3::Model3&) override { return ""; }
    void numbers(m3::Model3&, app::GameNumbers&) override {}
    std::string dump_state(m3::Model3&) override { return ""; }
    void dump(FILE*, m3::Model3&, const m3::Scene*) override {}
    bool audio(m3::Model3&, int) override { return false; }
    void sheets(m3::Model3&, app::SheetCopy&, bool) override {}
    std::unique_ptr<app::FrameExtra> new_extra() override { return std::make_unique<app::FrameExtra>(); }
    void publish(m3::Model3&, m3::TileMem&, app::FrameExtra*) override {}

    // ---- the picture
    int layers_key(int) override { return 0; }
    void below(const app::FrameExtra*, const m3::Scene*, uint32_t*, int, int) override {}
    void above(const app::FrameExtra*, uint32_t*, int) override {}
    const uint32_t* overlay(const app::FrameExtra*, int) override { return nullptr; }
    const void* graft_sheets(const m3::Scene*, const uint16_t*[2], std::shared_ptr<const void>&) override { return nullptr; }

    // ---- main thread
    void frame_start(double) override {
        const ui::Settings& st = sh_->settings;
        menu_sound_.levels(float(st.music_volume) / 100.0f * sh_->fe.music_level(), float(st.sfx_volume) / 100.0f);
    }
    bool frame_input(double) override { return true; }
    void screen_input(float, bool, bool, bool, ui::Input&) override {}
    void request(double) override {}
    void settings_changed() override {}
    void arcade_changed() override {}
    void game_chosen() override {}
    void game_changed() override {}
    void quit_to_menu() override {}
    bool pad_racing() override { return driving_; }   // a pad's Start: the pause menu at once
    bool pad_selecting() override { return false; }

private:
    Lines lines_;
    Rows rows_{lines_};
    std::atomic<int> shadows_{0};
    std::atomic<bool> driving_{false};   // set by the game thread, read by the main one
    Headless headless_;
    app::Shell* sh_ = nullptr;
    MenuSound menu_sound_;
};

} // namespace siren
