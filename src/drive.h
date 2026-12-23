// The headless tool's own driver (tests only): finds a way to the hospital,
// records the car's line, and drives along a recorded line (TECHNICAL 4).
//   --find-drive FILE    tries wheel positions ahead in forked copies of the
//                        running board and writes the presses it kept, for
//                        --press (Linux; ~2.5 minutes for a case)
//   --record-line FILE   the car's place, heading, speed and wheel, a line a frame
//   --drive FILE         drives along such a line, putting itself right
//   --look-ahead N       frames --find-drive tries a position for (default 100; more: fewer hard brakings, slower)
//   --drive-from N       the frame any of them begins (default 2790, the first case)
//   --hold-health N[,N..]  from frame N the patient is never let below a fifth,
//                        as sm_drive.py's: to compare pictures. Presses found
//                        with it are played back with it, and the same N. Ends
//                        3 m from the hospital, until the next N (a case each)
// The car's addresses: tools/dev/program_map.csv. Our code (MIT).
#pragma once
#include "core/board/model3.h"
#include "core/recomp/jit.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
#include <vector>
#ifdef __linux__
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace siren {

class Driver {
    enum : uint32_t { HEALTH = 0x2ac120, CAR_X = 0x2ac194, CAR_Z = 0x2ac19c, SPEED = 0x2ac1e0, FWD_X = 0x2ac1fc, FWD_Z = 0x2ac204,
                    CASE = 0x1f0208, FULL_HEALTH = 0x1f0210, WAY = 0x1f0368, WAY_DONE = 0x38, WAY_LENGTHS = 0x13127c,
                    HEALTH_SET = 0x2ad140, HEALTH_CEILING = 0x2ad174 };   // the counter HEALTH is a copy of; a float a crash lowers
    static constexpr float KMH = 21.7f;          // a speed of 1 in the game
    struct At { float x, z, v, fx, fz, wheel; };
    struct Try { int wheel, then, gas, brake; };

    static int word(const m3::Model3& b, uint32_t a) { return int(uint32_t(b.ram[a]) << 24 | uint32_t(b.ram[a + 1]) << 16 | uint32_t(b.ram[a + 2]) << 8 | b.ram[a + 3]); }
    static float real(const m3::Model3& b, uint32_t a) { const int v = word(b, a); float f; memcpy(&f, &v, 4); return f; }
    // metres to the hospital: the case's length less the way done, as the game works it out for the screen
    static float to_hospital(const m3::Model3& b) {
        const uint32_t way = uint32_t(word(b, WAY)), n = uint32_t(word(b, CASE));
        if (n > 3 || way < 0x1000 || way > 0x7fff00) return 1e6f;
        return std::max(0.f, 10 * (real(b, WAY_LENGTHS + 4 * n) - real(b, way + WAY_DONE)));
    }
    static void put(m3::Model3& b, uint32_t a, uint32_t v) { for (int i = 0; i < 4; i++) b.ram[a + uint32_t(i)] = uint8_t(v >> (24 - 8 * i)); }
    void hold(m3::Model3& b) {
        const int health = word(b, HEALTH), full = word(b, FULL_HEALTH);
        if (b.frame > holds_.front() + 200 && to_hospital(b) <= 3) { holds_.erase(holds_.begin()); return; }   // till the next: the score counts the health down
        if (health <= 0 || health * 5 >= full) return;
        const float c = float(full) / 4;
        uint32_t v; memcpy(&v, &c, 4);
        put(b, HEALTH_CEILING, v); put(b, HEALTH_SET, uint32_t(full / 4));
    }
    static At car(const m3::Model3& b) { return {real(b, CAR_X), real(b, CAR_Z), real(b, SPEED), real(b, FWD_X), real(b, FWD_Z), float(b.inputs.analog[0])}; }

    std::string find_, record_, drive_;
    uint64_t from_ = 2790;
    int ahead_ = 100;   // frames a try is driven before it is judged
    FILE* out_ = nullptr;
    std::vector<At> line_;
    size_t at_ = 0;
    float worst_ = 0;
    bool done_ = false;
    std::vector<uint64_t> holds_;   // the frames --hold-health begins, those not yet ended
    Try now_{0x80, 0x80, 0xff, 0};
    // in a forked copy
    bool copy_ = false;
    uint64_t copy_from_ = 0;
    int copy_health_ = 0, copy_wheel_ = 0x80, pipe_ = -1;
    Try copy_try_{};

    static void set(m3::Model3& b, int wheel, int gas, int brake) { b.inputs.analog[0] = uint8_t(wheel); b.inputs.analog[1] = uint8_t(gas); b.inputs.analog[2] = uint8_t(brake); }

    void along(m3::Model3& b) {
        const At c = car(b);
        float best = 1e18f;
        for (size_t i = at_, end = std::min(line_.size(), at_ + 200); i < end; i++) {
            const float d = std::hypot(line_[i].x - c.x, line_[i].z - c.z);
            if (d < best) { best = d; at_ = i; }
        }
        worst_ = std::max(worst_, best);
        const At& p = line_[at_];
        const float turn = std::atan2(c.fx * p.fz - c.fz * p.fx, c.fx * p.fx + c.fz * p.fz);   // the heading's error
        const float side = p.fx * (p.z - c.z) - p.fz * (p.x - c.x);                             // the line to the right: +
        const float want = std::max(1.5f, line_[std::min(line_.size() - 1, at_ + 8)].v);
        set(b, int(std::clamp(p.wheel + 200 * turn + 0.5f * side, 0.f, 255.f)), c.v < want + 0.12f ? 0xff : 0, c.v > want + 0.6f ? 0xff : 0);
    }

#ifdef __linux__
    static constexpr int STEP = 40;
    // runs each try in a copy of this process, three at once: true in a copy
    bool tries(m3::Model3& b, const std::vector<Try>& v, std::vector<Try>& tried, std::vector<float>& score) {
        std::vector<int> fds;
        int live = 0;
        while (fds.size() < v.size() || live) {
            if (fds.size() < v.size() && live < 3) {
                int p[2];
                if (pipe(p)) { perror("find-drive: pipe"); exit(1); }
                const pid_t pid = fork();
                if (pid < 0) { perror("find-drive: fork"); exit(1); }
                if (!pid) {
                    alarm(8);   // a copy that hangs ends itself
                    copy_ = true; pipe_ = p[1]; copy_try_ = v[fds.size()];
                    set(b, copy_try_.wheel, copy_try_.gas, copy_try_.brake);
                    return true;
                }
                close(p[1]); fds.push_back(p[0]); live++;
            } else { wait(nullptr); live--; }
        }
        for (size_t i = 0; i < fds.size(); i++) {
            float s = 1e9f;
            if (read(fds[i], &s, 4) != 4) s = 1e9f;
            close(fds[i]); tried.push_back(v[i]); score.push_back(s);
        }
        return false;
    }
    void in_copy(m3::Model3& b) {
        const int k = int(b.frame - copy_from_);
        if (k >= ahead_) {   // metres left, damage beyond the clock's, less for speed
            float s = to_hospital(b) + 0.5f * float(std::max(0, copy_health_ - word(b, HEALTH) - k)) - 0.3f * KMH * real(b, SPEED)
                    + 0.01f * float(std::abs(copy_try_.wheel - copy_wheel_)) + 0.003f * float(std::abs(copy_try_.wheel - 0x80));
            if (!std::isfinite(s)) s = 1e9f;
            _exit(write(pipe_, &s, 4) == 4 ? 0 : 1);
        }
        if (k < STEP) set(b, copy_try_.wheel, copy_try_.gas, copy_try_.brake);
        else set(b, copy_try_.then, 0xff, 0);
    }
    void find(m3::Model3& b) {
        if ((b.frame - from_) % STEP == 0) {
            if (b.jit) b.jit->wait_idle();   // no compiler thread at work while forking
            fflush(nullptr);
            copy_from_ = b.frame; copy_health_ = word(b, HEALTH); copy_wheel_ = now_.wheel;
            std::vector<Try> t; std::vector<float> s;
            if (tries(b, {{0x80, 0x80, 0xff, 0}, {0x6c, 0x80, 0xff, 0}, {0x94, 0x80, 0xff, 0}}, t, s)) return;
            const float v = real(b, SPEED) * KMH, good = to_hospital(b) - v / 3.6f * float(ahead_) / 57.5f * 0.93f - 0.3f * v + 1.5f;
            if (*std::min_element(s.begin(), s.end()) > good)   // straight on costs damage or way: look wider
                if (tries(b, {{0x00, 0x80, 0xff, 0}, {0x00, 0x30, 0xff, 0}, {0x30, 0x60, 0xff, 0}, {0x50, 0x80, 0xff, 0}, {0xff, 0x80, 0xff, 0}, {0xff, 0xd0, 0xff, 0},
                              {0xd0, 0xa0, 0xff, 0}, {0xb0, 0x80, 0xff, 0}, {0x80, 0x20, 0xff, 0}, {0x80, 0xe0, 0xff, 0}, {0x00, 0x00, 0, 0xff}, {0xff, 0xff, 0, 0xff}}, t, s)) return;
            now_ = t[size_t(std::min_element(s.begin(), s.end()) - s.begin())];
            const unsigned long long f = b.frame, u = f + STEP - 1;
            fprintf(out_, "%s%llu-%llu:a0=%02x,%llu-%llu:%s", f == from_ ? "" : ",", f, u, unsigned(now_.wheel), f, u, now_.gas ? "gas" : "brake");
        }
        set(b, now_.wheel, now_.gas, now_.brake);
    }
#else
    void in_copy(m3::Model3&) {}
    void find(m3::Model3&) { fprintf(stderr, "--find-drive: Linux only\n"); exit(1); }
#endif

public:
    static const char* usage() {
        return "            [--find-drive FILE | --record-line FILE | --drive FILE] [--drive-from N] [--look-ahead N] [--hold-health N[,N..]]  (tests: a way to the hospital found, as --press's;\n"
               "             the car's line recorded; a recorded line driven, from frame N, default 2790;\n             frames each try of the search runs, default 100)\n";
    }
    bool arg(const std::string& a, const std::function<std::string()>& next) {
        if (a == "--find-drive") find_ = next();
        else if (a == "--record-line") record_ = next();
        else if (a == "--drive") drive_ = next();
        else if (a == "--hold-health") {
            const std::string v = next();
            for (size_t i = 0; i < v.size(); i = std::min(v.find(',', i), v.size() - 1) + 1) holds_.push_back(strtoull(v.c_str() + i, nullptr, 10));
        }
        else if (a == "--drive-from") from_ = strtoull(next().c_str(), nullptr, 10);
        else if (a == "--look-ahead") ahead_ = std::clamp(atoi(next().c_str()), 60, 300);
        else return false;
        return true;
    }
    bool ready() {   // the files opened: false, said why
        const std::string& o = !find_.empty() ? find_ : record_;
        if (!o.empty() && !(out_ = fopen(o.c_str(), "w"))) { perror(o.c_str()); return false; }
        if (drive_.empty()) return true;
        FILE* f = fopen(drive_.c_str(), "r");
        if (!f) { perror(drive_.c_str()); return false; }
        At p;
        while (fscanf(f, "%f %f %f %f %f %f", &p.x, &p.z, &p.v, &p.fx, &p.fz, &p.wheel) == 6) line_.push_back(p);
        fclose(f);
        if (line_.empty()) fprintf(stderr, "%s: no line in it\n", drive_.c_str());
        return !line_.empty();
    }
    void inputs(m3::Model3& b) {
        if (!holds_.empty() && b.frame >= holds_.front()) hold(b);
        if (done_ || b.frame < from_ || (!out_ && line_.empty())) return;
        if (copy_) { in_copy(b); return; }
        const int left = int(to_hospital(b)), health = word(b, HEALTH);
        if (b.frame > from_ + 200 && (left <= 3 || health <= 0)) {
            done_ = true;
            printf("drive: %s at frame %llu, %d m left, health %.1f", left <= 3 ? "arrived" : "the patient lost", (unsigned long long)b.frame, left, 100. * health / std::max(1, word(b, FULL_HEALTH)));
            if (!line_.empty()) printf(", at most %.1f m off the line", worst_ / 10);
            printf("\n");
            if (out_) { fclose(out_); out_ = nullptr; }
            return;
        }
        if ((b.frame - from_) % 200 == 0) {
            printf("drive: %llu: %d m, health %d of %d, %.0f km/h\n", (unsigned long long)b.frame, left, health, word(b, FULL_HEALTH), real(b, SPEED) * KMH);
            fflush(stdout);
        }
        if (!line_.empty()) along(b);
        else if (!find_.empty()) find(b);
        else { const At c = car(b); fprintf(out_, "%.1f %.1f %.3f %.4f %.4f %.0f\n", c.x, c.z, c.v, c.fx, c.fz, c.wheel); }
    }
};

} // namespace siren
