// textures.hpp - deterministic procedural textures (no image files required).
#pragma once

#include "engine.hpp"

namespace rc {

inline std::uint32_t hashU(std::uint32_t x) {
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    x ^= x >> 16;
    return x;
}

inline double noise01(int x, int y, int seed) {
    const std::uint32_t h = hashU(std::uint32_t(x) * 374761393u +
                                  std::uint32_t(y) * 668265263u +
                                  std::uint32_t(seed) * 2246822519u);
    return double(h & 0xFFFFFFu) / 16777215.0;
}

inline Color jitter(Color c, int x, int y, int seed, int amp) {
    const double n = noise01(x, y, seed) - 0.5;
    const int d = int(n * 2.0 * amp);
    return rgb(std::clamp(rOf(c) + d, 0, 255), std::clamp(gOf(c) + d, 0, 255),
               std::clamp(bOf(c) + d, 0, 255));
}

inline void makeBrick(Texture& t, int seed, Color brick) {
    t.resize(64, 64);
    for (int y = 0; y < 64; ++y) {
        for (int x = 0; x < 64; ++x) {
            const int row = y / 16;
            const int off = (row & 1) ? 16 : 0;
            const int bx = (x + off) % 32;
            const int by = y % 16;
            Color c;
            if (by < 2 || bx < 2) {
                c = rgb(92, 74, 64);
            } else {
                const int id = ((x + off) / 32) * 7 + row * 13;
                const int k = int(noise01(id, row, seed) * 26) - 13;
                c = rgb(std::clamp(rOf(brick) + k, 0, 255), std::clamp(gOf(brick) + k, 0, 255),
                        std::clamp(bOf(brick) + k, 0, 255));
            }
            t.set(x, y, jitter(c, x, y, seed, 7));
        }
    }
}

inline void makeStone(Texture& t, int seed, Color base, int blockW, int blockH) {
    t.resize(64, 64);
    for (int y = 0; y < 64; ++y) {
        for (int x = 0; x < 64; ++x) {
            const int bx = x % blockW;
            const int by = y % blockH;
            Color c;
            if (bx < 2 || by < 2) {
                c = rgb(40, 42, 46);
            } else {
                const int id = (x / blockW) * 31 + (y / blockH) * 17;
                const int k = int(noise01(id, 0, seed) * 30) - 15;
                c = rgb(std::clamp(rOf(base) + k, 0, 255), std::clamp(gOf(base) + k, 0, 255),
                        std::clamp(bOf(base) + k, 0, 255));
            }
            t.set(x, y, jitter(c, x, y, seed, 10));
        }
    }
}

inline void makeWood(Texture& t, int seed, Color base, bool door) {
    t.resize(64, 64);
    for (int y = 0; y < 64; ++y) {
        for (int x = 0; x < 64; ++x) {
            const int plank = x / 8;
            const int px = x % 8;
            int k = int(noise01(plank, y / 3, seed) * 24) - 12;
            if (px == 0) k -= 26;                       // plank gap
            k += int(noise01(x, y, seed + 7) * 10) - 5; // grain
            Color c = rgb(std::clamp(rOf(base) + k, 0, 255), std::clamp(gOf(base) + k, 0, 255),
                          std::clamp(bOf(base) + k, 0, 255));
            if (door) {
                // metal bands
                if ((y >= 6 && y < 12) || (y >= 50 && y < 56)) {
                    c = rgb(96, 100, 108);
                    if (x % 12 < 2) c = rgb(60, 64, 70);
                    if ((x % 12 >= 4 && x % 12 < 7) && (y % 12 >= 2 && y % 12 < 5))
                        c = rgb(190, 195, 205); // rivet highlight
                }
            }
            t.set(x, y, jitter(c, x, y, seed, 6));
        }
    }
}

inline void makeMetal(Texture& t, int seed) {
    t.resize(64, 64);
    for (int y = 0; y < 64; ++y) {
        for (int x = 0; x < 64; ++x) {
            const int bx = x % 32, by = y % 32;
            Color c = rgb(96, 104, 118);
            if (bx < 2 || by < 2) c = rgb(52, 58, 68);
            if ((bx - 26) * (bx - 26) + (by - 26) * (by - 26) < 9) c = rgb(150, 158, 172);
            if ((bx - 26) * (bx - 26) + (by - 26) * (by - 26) < 3) c = rgb(30, 34, 40);
            t.set(x, y, jitter(c, x, y, seed, 8));
        }
    }
}

inline void makeConcrete(Texture& t, int seed) {
    t.resize(64, 64);
    for (int y = 0; y < 64; ++y)
        for (int x = 0; x < 64; ++x) {
            const int n = int(noise01(x, y, seed) * 34) - 17;
            const int seam = (x % 32 < 1 || y % 32 < 1) ? -22 : 0;
            const int v = std::clamp(118 + n + seam, 0, 255);
            t.set(x, y, rgb(v, v - 3, v - 6));
        }
}

inline void makeFloor(Texture& t, int seed) {
    t.resize(64, 64);
    for (int y = 0; y < 64; ++y)
        for (int x = 0; x < 64; ++x) {
            const int tx = x / 32, ty = y / 32;
            const int lx = x % 32, ly = y % 32;
            Color c = ((tx + ty) & 1) ? rgb(70, 72, 78) : rgb(58, 60, 66);
            if (lx < 2 || ly < 2) c = rgb(44, 45, 50);
            c = jitter(c, x, y, seed, 9);
            t.set(x, y, c);
        }
}

inline void makeCeiling(Texture& t, int seed) {
    t.resize(64, 64);
    for (int y = 0; y < 64; ++y)
        for (int x = 0; x < 64; ++x) {
            Color c = rgb(66, 68, 78);
            // very subtle panel seams: low contrast so they do not alias into rays
            if ((x % 32 < 1) || (y % 32 < 1)) c = rgb(56, 58, 67);
            c = jitter(c, x, y, seed, 4);
            t.set(x, y, c);
        }
}

inline void makeLamp(Texture& t) {
    t.resize(64, 64);
    for (int y = 0; y < 64; ++y)
        for (int x = 0; x < 64; ++x) {
            const double dx = x - 31.5, dy = y - 31.5;
            const double r = std::sqrt(dx * dx + dy * dy);
            if (r > 23.0) {
                t.set(x, y, 0);
                continue;
            }
            Color c;
            if (r < 6.0) {
                c = rgb(255, 252, 226);                    // filament
            } else if (r < 13.0) {
                c = blend(rgb(255, 238, 170), rgb(255, 190, 90), (r - 6.0) / 7.0);
            } else if (r < 19.0) {
                c = blend(rgb(250, 160, 60), rgb(180, 96, 34), (r - 13.0) / 6.0);
            } else if (r < 21.5) {
                c = rgb(58, 56, 54);                        // metal frame
            } else {
                c = rgb(30, 28, 26);
            }
            t.set(x, y, c);
        }
}

inline void makeBarrel(Texture& t) {
    t.resize(64, 64);
    for (int y = 0; y < 64; ++y)
        for (int x = 0; x < 64; ++x) {
            const double dx = (x - 31.5) / 18.0;
            if (std::fabs(dx) > 1.0 || y < 8 || y > 56) {
                t.set(x, y, 0);
                continue;
            }
            const double shade = 1.0 - 0.55 * dx * dx;
            int r = int(122 * shade), g = int(78 * shade), b = int(42 * shade);
            if (x % 18 == 0) { r = 60; g = 44; b = 30; }
            if ((y > 14 && y < 19) || (y > 45 && y < 50)) { r = 78; g = 80; b = 86; }
            if (y < 10) { r = 150; g = 104; b = 58; }
            t.set(x, y, rgb(r, g, b));
        }
}

inline void makePillar(Texture& t) {
    t.resize(64, 64);
    for (int y = 0; y < 64; ++y)
        for (int x = 0; x < 64; ++x) {
            if (x < 18 || x > 45) {
                t.set(x, y, 0);
                continue;
            }
            double shade = 1.0 - std::fabs((x - 31.5) / 14.0) * 0.45;
            if (y < 6 || y > 57) shade *= 1.25;
            int v = int(150 * shade);
            if (x == 18 || x == 45) v = int(v * 0.55);
            t.set(x, y, rgb(v, v - 6, v - 14));
        }
}

inline void makeCrate(Texture& t) {
    t.resize(64, 64);
    for (int y = 8; y < 56; ++y)
        for (int x = 8; x < 56; ++x) {
            int v = 118 + int(noise01(x / 2, y / 2, 3) * 24);
            if (x < 12 || x > 51 || y < 12 || y > 51) v = 74;
            if (std::abs((x - 32) - (y - 32)) < 2 || std::abs((x - 32) + (y - 32)) < 2) v = 86;
            t.set(x, y, rgb(v, int(v * 0.72), int(v * 0.45)));
        }
}

inline Textures makeTextures() {
    Textures T;
    T.wall.resize(8);
    makeBrick(T.wall[0], 11, rgb(146, 68, 52));
    makeStone(T.wall[1], 23, rgb(126, 128, 136), 32, 32);
    makeWood(T.wall[2], 31, rgb(120, 82, 48), false);
    makeStone(T.wall[3], 41, rgb(96, 122, 104), 16, 32);
    makeStone(T.wall[4], 53, rgb(92, 104, 132), 32, 16);
    makeMetal(T.wall[5], 61);
    makeConcrete(T.wall[6], 71);
    makeStone(T.wall[7], 83, rgb(138, 126, 108), 16, 16);

    makeFloor(T.floor, 91);
    makeCeiling(T.ceiling, 97);
    makeWood(T.door, 101, rgb(132, 92, 52), true);

    T.sprites.resize(4);
    makeLamp(T.sprites[0]);
    makeBarrel(T.sprites[1]);
    makePillar(T.sprites[2]);
    makeCrate(T.sprites[3]);
    return T;
}

} // namespace rc

