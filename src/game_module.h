// Siren603's game: app::GameModule (core/src/core/app/game_module.h) for
// Emergency Call Ambulance (MAME `eca`). Most hooks still do nothing, as in
// core603's test app it began from; fill them as the game needs. Our code (MIT).
#pragma once
#include "core/app/game_module.h"
#include "core/app/headless.h"
#include "core/ui/frontend.h"
#include "core/ui/logo.h"
#include "core/ui/settings.h"
#include "core/video/wide_layout.h"
#include "backup.h"
#include "cabinet.h"
#include "drive.h"
#include "timing.h"

namespace siren {

// no lines of its own in settings.ini
struct Lines : ui::GameLines {
    bool load_line(const char*, const std::string&, int) override { return false; }
    void save_lines(FILE*) const override {}
};

// no rows of its own in the menus
struct Rows : ui::GameRows {
    void rows(Slot, const std::string&, const ui::GameList&, std::vector<ui::GameRow>& out) const override { out.clear(); }
    int rows_key(const std::string&, const ui::GameList&) const override { return 0; }
    std::string value_text(const std::string&, int, int) const override { return ""; }
    bool toggle(const std::string&, int) const override { return false; }
    ui::Request activate(const std::string&, int, int, int, ui::PageMove&) override { return ui::Request::None; }
    bool free_play(const std::string&) const override { return false; }
    std::vector<ui::GameChoice> choices(const ui::GameList&) const override { return {}; }
    int chosen(const std::string&, const ui::GameList&) const override { return 0; }
    void choose(const ui::GameChoice&) override {}
};

// plain widescreen
struct Wide : m3::WideLayout {
    bool frame(const m3::Scene&, int) override { return false; }
    void layers(const m3::Scene&, uint32_t*, uint32_t*, int, const uint8_t*) override {}
    void viewport_shifts(const m3::Scene&, float, std::vector<float>&) override {}
};

struct Headless : app::HeadlessGame {
    Driver driver;   // --drive and the like (tests)
    std::string usage() const override { return Driver::usage(); }
    bool arg(const std::string& a, const std::function<std::string()>& next) override { return driver.arg(a, next); }
    bool before_power(m3::Model3&) override { return driver.ready(); }
    ui::LogoBoard logo_board() override { return {}; }
    void from_3d(m3::Model3& b, m3::Scene&) override { board_timing(b); }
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
        t.program = "siren603"; t.headless = "siren603_headless"; t.app_id = "org.siren603";
        return t;
    }
    std::vector<app::GameSet> sets() const override { return {{"eca", "Emergency Call Ambulance"}}; }
    std::vector<std::string> prepare_sets() const override { return {}; }
    std::string romsets() const override;   // tools/romsets.json, built in (game_module.cpp)
    std::string window_title(const std::string&) const override { return "Siren603"; }
    std::string roms_title(const std::string&) const override { return "Siren603"; }
    std::string roms_hint(const std::string&) const override { return ""; }
    std::string usage() const override { return ""; }
    app::HeadlessGame* headless() override { return &headless_; }

    // ---- set-up
    void register_looks() override {}
    ui::GameLines* lines() override { return &lines_; }
    ui::GameRows* rows() override { return &rows_; }
    std::unique_ptr<m3::WideLayout> wide_layout() override { return std::make_unique<Wide>(); }
    void render_flags() override {}
    void prepare(app::Shell&) override {}
    std::vector<std::string> prepare_tags() override { return {}; }
    void prep_looked() override {}
    void attach(m3::Model3&) override {}
    void save_moved(const std::string&) override {}
    void board_ready() override {}
    void stop() override {}

    // ---- board life
    app::Link link() const override { return app::Link::NONE; }
    bool before_restart(m3::Model3&) override { return true; }
    void set_loaded(m3::Model3&) override {}
    void eeprom_in(m3::Model3& b, bool) override { backup_counters_ready(b); }
    void link_start(m3::Model3&) override {}
    void music(int) override {}
    bool hold(m3::Model3&) override { return false; }
    bool booted(m3::Model3&) override { return true; }
    bool fast(m3::Model3&) override { return false; }
    void inputs(m3::Model3& b) override {
        cabinet_connect(b);
        board_timing(b);
    }
    void after_frame(m3::Model3&) override {}
    void scene(m3::Model3&, m3::Scene&) override {}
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
    void frame_start(double) override {}
    bool frame_input(double) override { return true; }
    void screen_input(float, bool, bool, bool, ui::Input&) override {}
    void request(double) override {}
    void settings_changed() override {}
    void arcade_changed() override {}
    void game_chosen() override {}
    void game_changed() override {}
    void quit_to_menu() override {}
    bool pad_racing() override { return false; }
    bool pad_selecting() override { return false; }

private:
    Lines lines_;
    Rows rows_;
    Headless headless_;
};

} // namespace siren
