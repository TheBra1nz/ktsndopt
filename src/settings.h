#pragma once

namespace soundopt {
constexpr int channels = 5;
constexpr int arguments = channels * 8;
constexpr int stateSize = channels * 4;

// Both trackbars in the legacy dialog use positions 0..20.
constexpr int position(int percent) {
    return percent < 0 ? 0 : percent > 100 ? 20 : percent / 5;
}

struct Channel {
    bool available, enabled;
    int volume, defaultVolume;
    bool showDuck, duck;
    int duckVolume, defaultDuckVolume;
};

struct Settings {
    Channel items[channels];

    void read(const int *p) {
        for (auto &c : items) {
            c = {p[0] != 0, p[1] != 0, position(p[2]), position(p[3]),
                 p[4] != 0, p[5] != 0, position(p[6]), position(p[7])};
            p += 8;
        }
    }

    int firstPage() const {
        if (items[3].available) return 3;
        for (int i = 0; i < channels; ++i) if (items[i].available) return i;
        return -1;
    }

    void write(unsigned char *out) const {
        for (const auto &c : items) {
            *out++ = c.enabled ? 1 : 0;
            *out++ = static_cast<unsigned char>(c.volume * 5);
            *out++ = c.duck ? 1 : 0;
            *out++ = static_cast<unsigned char>(c.duck ? c.duckVolume * 5 : 100);
        }
    }
};

// Called on the TJS thread. Return 1 on OK, 0 on Cancel, -1 on creation failure.
int showDialog(Settings &settings);
}
