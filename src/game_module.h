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
#include "arcade_settings.h"
#include "backup.h"
#include "cabinet.h"
#include "controls.h"
#include "drive.h"
#include "look.h"
#include "menu_sound.h"
#include "shadows.h"
#include "sound_places.h"
#include "timing.h"
#include "version.h"
#include "wide.h"
#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>

namespace siren {

// its lines in settings.ini
struct Lines : ui::GameLines {
    int car_shadows = 0;   // 0 the arcade's, 1 live, 2 live, high (shadows.h)
    ArcadeSettings arcade;   // Game options (arcade_settings.h)
    bool arcade_known = false;   // false: none in the file yet (taken from the EEPROM)
    bool load_line(const char* key, const std::string&, int v) override {
        if (arcade_line(key, v, arcade)) return arcade_known = true;
        if (strcmp(key, "car_shadows")) return false;
        car_shadows = std::clamp(v, 0, 2);
        return true;
    }
    void save_lines(FILE* f) const override { fprintf(f, "# the vehicles' shadows: 0 the arcade's, 1 live, 2 live, high\ncar_shadows = %d\n", car_shadows); if (arcade_known) arcade_save(f, arcade); }
};

// its rows in the menus: Light and shadow's Car shadows, Game options
struct Rows : ui::GameRows {
    explicit Rows(Lines& l) : opt(l) {}
    enum Id { CAR_SHADOWS, DIFFICULTY, UNITS, LEVER, STEERING, FREE_PLAY, ATTRACT_SOUND, BACK = -1 };
    static int shadows_at(int quality) { return std::clamp(quality - 2, 0, 2); }   // Lowest to Medium the arcade's, High live, Highest live, high
    void set_quality(int level) override { opt.car_shadows = shadows_at(level); }
    bool quality_is(int level) const override { return opt.car_shadows == shadows_at(level); }
    void keep_quality() override { kept_ = opt.car_shadows; }
    void restore_quality() override { opt.car_shadows = kept_; }
    void rows(Slot slot, const std::string&, const ui::GameList&, std::vector<ui::GameRow>& out) const override {
        out.clear();
        if (slot == Slot::Arcade) {
            using R = ui::GameRow;
            out = {
                {"Game", "", R::SECTION, 0},
                {"Difficulty", "As the cabinet's own setting: Normal as it came.", R::CHOICE, DIFFICULTY},
                {"Units", "The way to the hospital and the speedometer: metres and km/h, or feet and mph.", R::CHOICE, UNITS},
                {"Gear lever", "Manual gears (MT). Up / down: a press a gear. 4-speed: a gate with a place for each gear, for a wheel with a shifter (Controls: Gear 1 to 4).", R::CHOICE, LEVER},
                {"Wheel force", "The cabinet's STEERING REACTION: how strong a force the game gives its wheel, 1 to 7 (4 as it came), or none. Controls has the strength for your own wheel.", R::CHOICE, STEERING},
                {"Cabinet", "", R::SECTION, 0},
                {"Free play", "No coins needed: press start. Off: insert a coin first (5 or Back).", R::TOGGLE, FREE_PLAY},
                {"Attract sound", "Sound while the game waits for a player.", R::TOGGLE, ATTRACT_SOUND},
                {"Back", "Kept in the board's EEPROM, as on the cabinet; changed here, they apply when the board starts.", R::BUTTON, BACK},
            };
            return;
        }
        if (slot != Slot::Display) return;
        ui::GameRow r;
        r.label = "Car shadows"; r.kind = ui::GameRow::CHOICE; r.id = CAR_SHADOWS;
        r.hint = "Arcade: the game's flat patches and hard-edged shadow. Live: every vehicle casts its own shape from the sun. High: finer edges, more GPU work.";
        out.push_back(r);
    }
    int rows_key(const std::string&, const ui::GameList&) const override { return 0; }
    std::string value_text(const std::string&, int id, int) const override {
        static const char* const shadows[3] = {"Arcade", "Live", "Live, high"};
        static const char* const levels[5] = {"Very easy", "Easy", "Normal", "Hard", "Very hard"};
        const ArcadeSettings& a = opt.arcade;
        switch (id) {
        case CAR_SHADOWS: return shadows[std::clamp(opt.car_shadows, 0, 2)];
        case DIFFICULTY: return levels[std::clamp(a.difficulty, 0, 4)];
        case UNITS: return a.miles ? "Feet, mph" : "Metres, km/h";
        case LEVER: return a.four_speed ? "4-speed" : "Up / down";
        case STEERING: return a.steering ? std::to_string(a.steering) : "Off";
        }
        return "";
    }
    bool toggle(const std::string&, int id) const override { return id == FREE_PLAY ? opt.arcade.free_play() : id == ATTRACT_SOUND && opt.arcade.advertise; }
    ui::Request activate(const std::string&, int id, int, int dir, ui::PageMove& move) override {
        ArcadeSettings& a = opt.arcade;
        auto step = [&](int v, int n) { return (v + (dir < 0 ? n - 1 : 1)) % n; };
        switch (id) {
        case CAR_SHADOWS: opt.car_shadows = step(opt.car_shadows, 3); return ui::Request::SettingsChanged;
        case DIFFICULTY: a.difficulty = step(a.difficulty, 5); break;
        case UNITS: a.miles = !a.miles; break;
        case LEVER: a.four_speed = !a.four_speed; break;
        case STEERING: a.steering = step(a.steering, 8); break;
        case FREE_PLAY:
            if (a.free_play()) a.coin_setting = std::clamp(coins_, 1, 26);
            else { coins_ = a.coin_setting; a.coin_setting = ArcadeSettings::FREE_PLAY; }
            break;
        case ATTRACT_SOUND: a.advertise = !a.advertise; break;
        case BACK: move.back = true; return ui::Request::None;
        default: return ui::Request::None;
        }
        opt.arcade_known = true;
        return ui::Request::ArcadeChanged;
    }
    bool free_play(const std::string&) const override { return opt.arcade.free_play(); }
    std::vector<ui::GameChoice> choices(const ui::GameList&) const override { return {}; }
    int chosen(const std::string&, const ui::GameList&) const override { return 0; }
    void choose(const ui::GameChoice&) override {}

private:
    Lines& opt;
    int kept_ = 0;
    int coins_ = 1;   // the coin setting before free play
};

// the scene's additions: the flat quads' full width (wide.h), and live shadows at this level of Car shadows (0: the game's)
inline void live_shadows(m3::Scene& s, int level) {
    static const auto plain = std::make_shared<FullWidth>();
    if (!level) { s.extras = plain; return; }
    auto* x = dynamic_cast<Shadows*>(s.extras.get());
    if (!x) { auto made = std::make_shared<Shadows>(); x = made.get(); s.extras = made; }
    x->level = level;
}

// at the wheel in a game (TECHNICAL 2 "At the wheel"): not the scenes, the score or the attract mode
inline bool driving(const m3::Model3& b) {
    auto word = [&](uint32_t a) { return uint32_t(b.ram[a]) << 24 | uint32_t(b.ram[a + 1]) << 16 | uint32_t(b.ram[a + 2]) << 8 | b.ram[a + 3]; };
    return word(0x1f036c) == 6 && word(0x1f01e0) == 0xb;   // game_mode, game_scene
}

struct Headless : app::HeadlessGame {
    NewsPlace news;   // the news line for a wide picture (wide.h)
    std::shared_ptr<NewsPlace> news_shown = std::make_shared<NewsPlace>();
    void after_frame(m3::Model3& b) override { news.frame(b); }
    const uint32_t* overlay(m3::Model3&, int) override { *news_shown = news; return nullptr; }   // (called before each picture)
    Driver driver;   // --drive and the like (tests)
    int shadows = 0;   // --live-shadows
    bool print_force = false;   // --print-force
    std::string usage() const override { return std::string(Driver::usage()) + "            [--live-shadows 1|2]  (every vehicle casts its own shadow; 2: high)\n            [--print-force]  (each frame of driving: the byte sent to the wheel, its force, a crash's shake)\n"; }
    bool arg(const std::string& a, const std::function<std::string()>& next) override {
        if (a == "--live-shadows") { shadows = std::clamp(atoi(next().c_str()), 0, 2); return true; }
        if (a == "--print-force") { print_force = true; return true; }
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
        if (print_force && b.frame && driving(b)) printf("force %llu: %02x %+d shake %d\n", (unsigned long long)b.frame - 1, b.io.port_value[4], wheel_force(b.io.port_value[4]), Wheel::shake(b));
    }
};

class Module : public app::GameModule {
public:
    // ---- identity
    std::string name() const override { return "Siren603"; }
    std::string version() const override { return siren603_version(); }
    ui::ProgramText program_text() const override {
        ui::ProgramText t;
        t.name = "Siren603"; t.version = version();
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
    const ui::ActionSet* actions() override { return &action_set(); }
    void cabinet(const ui::ActionState& a, m3::Inputs& in) override { cabinet_.inputs(a, in, four_speed_); }
    ui::GameLines* lines() override { return &lines_; }
    ui::GameRows* rows() override { return &rows_; }
    std::unique_ptr<m3::WideLayout> wide_layout() override { return std::make_unique<Wide>(headless_.news_shown); }
    void render_flags() override { shadows_ = lines_.car_shadows; }   // read by the scene thread's next walk
    void prepare(app::Shell& s) override { sh_ = &s; arcade_changed(); s.fe.did = [this](ui::FrontEnd::Did d) { menu_sound_.did(d); }; s.prep.logo_board = siren::logo_board(); s.prep.title = [](const std::string&) { return std::string("Emergency Call Ambulance"); }; }   // the menus' logo, font and title picture (look.h)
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
    void eeprom_in(m3::Model3& b, bool first) override {
        backup_counters_ready(b);
        std::lock_guard<std::mutex> l(arcade_mu_);
        if (!arcade_known_ && (arcade_known_ = arcade_get(b.eeprom, arcade_))) arcade_.coin_setting = ArcadeSettings::FREE_PLAY;   // the first time: free play (our default)
        if (arcade_known_) arcade_put(b.eeprom, arcade_);
        if (first && arcade_known_ && !lines_.arcade_known) { lines_.arcade = arcade_; lines_.arcade_known = true; }   // (before the threads)
        else if (new_cabinet_) arcade_found_ = arcade_known_;   // the main thread takes them (frame_start)
        new_cabinet_ = false;
    }
    void link_start(m3::Model3&) override {}
    void music(int m) override { menu_sound_.run(*sh_, m); }
    bool hold(m3::Model3&) override { return false; }
    bool booted(m3::Model3&) override { return true; }
    bool fast(m3::Model3&) override { return false; }
    void inputs(m3::Model3& b) override {
        cabinet_connect(b);
        board_timing(b);
    }
    void after_frame(m3::Model3& b) override {
        const bool d = driving(b);
        driving_ = d;
        four_speed_ = b.ram[LEVER_SETTING] == 1;
        wheel_.frame(b, d);
        new_cabinet(b);
        news_.frame(b);
    }
    void scene(m3::Model3&, m3::Scene& s) override { live_shadows(s, shadows_); }
    std::string slow_status(m3::Model3&) override { return ""; }
    void numbers(m3::Model3&, app::GameNumbers&) override {}
    std::string dump_state(m3::Model3&) override { return ""; }
    void dump(FILE*, m3::Model3&, const m3::Scene*) override {}
    bool audio(m3::Model3&, int) override { return false; }
    void sheets(m3::Model3&, app::SheetCopy&, bool) override {}
    std::unique_ptr<app::FrameExtra> new_extra() override { return std::make_unique<Extra>(); }
    void publish(m3::Model3&, m3::TileMem&, app::FrameExtra* e) override { static_cast<Extra*>(e)->news = news_; }

    // ---- the picture
    int layers_key(int) override { return 0; }
    void below(const app::FrameExtra*, const m3::Scene*, uint32_t*, int, int) override {}
    void above(const app::FrameExtra*, uint32_t*, int) override {}
    const uint32_t* overlay(const app::FrameExtra* e, int) override {   // (called before the layers are given to the renderer)
        if (e) *headless_.news_shown = static_cast<const Extra*>(e)->news;
        return nullptr;
    }
    const void* graft_sheets(const m3::Scene*, const uint16_t*[2], std::shared_ptr<const void>&) override { return nullptr; }

    // ---- main thread
    void frame_start(double) override {
        const ui::Settings& st = sh_->settings;
        if (arcade_found_.exchange(false) && !lines_.arcade_known) {
            std::lock_guard<std::mutex> l(arcade_mu_);
            lines_.arcade = arcade_;
            lines_.arcade_known = true;
        }
        menu_sound_.levels(float(st.music_volume) / 100.0f * sh_->fe.music_level(), float(st.sfx_volume) / 100.0f);
    }
    bool frame_input(double) override { return true; }
    void screen_input(float, bool, bool, bool, ui::Input&) override {}
    void request(double) override {}
    void settings_changed() override {}
    void arcade_changed() override {
        std::lock_guard<std::mutex> l(arcade_mu_);
        arcade_ = lines_.arcade;
        arcade_known_ = lines_.arcade_known;
    }
    void game_chosen() override {}
    void game_changed() override {}
    void quit_to_menu() override {}
    bool pad_racing() override { return driving_; }   // a pad's Start: the pause menu at once
    bool pad_selecting() override { return false; }

private:
    struct Extra : app::FrameExtra { NewsPlace news; };   // with each published frame

    // a new cabinet's first power on: once the game has written its own settings
    // the board starts again with ours in them (free play), so the first start is
    // as the later ones (TECHNICAL 2 "The game's settings")
    void new_cabinet(const m3::Model3& b) {
        {
            std::lock_guard<std::mutex> l(arcade_mu_);
            if (arcade_known_) return;
        }
        if (!eeprom::valid(b.eeprom)) { settled_ = 0; return; }
        if (++settled_ < 30) return;   // its second copy written too
        settled_ = 0;
        printf("new cabinet: the game's settings written (frame %llu), started again with free play\n", (unsigned long long)b.frame);
        new_cabinet_ = true;
        sh_->restart = true;
    }

    NewsPlace news_;   // the game thread's
    Lines lines_;
    Rows rows_{lines_};
    std::atomic<int> shadows_{0};
    std::atomic<bool> driving_{false};   // set by the game thread, read by the main one
    std::atomic<bool> four_speed_{false};   // the running game's GEAR LEVER setting (game thread; read by the main one)
    Cabinet cabinet_;
    Wheel wheel_;   // the game thread's
    std::mutex arcade_mu_;   // the settings as the board takes them (its thread's, from lines_ when they change)
    ArcadeSettings arcade_;
    bool arcade_known_ = false;
    int settled_ = 0;             // frames the new settings have stood (game thread)
    bool new_cabinet_ = false;    // this restart is new_cabinet's (game thread)
    std::atomic<bool> arcade_found_{false};   // arcade_ is for the menus to take
    Headless headless_;
    app::Shell* sh_ = nullptr;
    MenuSound menu_sound_;
};

} // namespace siren
