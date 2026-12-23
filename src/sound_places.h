// Where the sirens and the crew's directions lie in the sample ROM, for the
// core's own slider (Settings, Siren) and to play the directions louder
// (TECHNICAL 3 "The siren and the directions"). Our code (MIT).
#pragma once
#include "core/board/board_hooks.h"

namespace siren {

constexpr float DIRECTIONS_GAIN = 1.7f;   // brings them level with the patient's report at a case's start

struct SoundPlaces : m3::BoardHooks {
    using Places = std::vector<std::pair<uint32_t, uint32_t>>;
    // messages A0 14 00 and 02 (the ambulance's wail and yelp, a sample for each side), 04 and 06 (other sirens)
    Places engine_samples(const m3::Config&) override { return {{0x190bc8, 0x1d30c8}, {0x50b746, 0x52998e}, {0x692556, 0x6b37b2}}; }
    // A0 25 nn ("Turn right here!", "We're almost there!") and A0 2A 00 and 01 ("Next, turn right")
    Places voice_samples(const m3::Config&, float& gain) override {
        gain = DIRECTIONS_GAIN;
        return {{0x48c610, 0x4bec30}, {0xa43af8, 0xa5a6c6}, {0x837f40, 0x83d8fa}};
    }
};

} // namespace siren
