// engine.hpp — a compact, deterministic Wolfenstein-style raycasting engine.
//
// Design goals (mirrors the "raycasting manual" in ../):
//   * pure C++17, no dependencies beyond the standard library
//   * every projection routine is a free function so tests can call it directly
//   * fixed-point-free: doubles everywhere, deterministic on a given platform
//
// Coordinate system: x -> right, y -> down (screen/map convention), grid cell = 1 unit.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace rc {

using Color = std::uint32_t;

inline Color rgb(int r, int g, int b) {
    return (Color)(((r & 255) << 16) | ((g & 255) << 8) | (b & 255));
}
inline int rOf(Color c) { return int((c >> 16) & 255); }
inline int gOf(Color c) { return int((c >> 8) & 255); }
inline int bOf(Color c) { return int(c & 255); }

inline Color blend(Color a, Color b, double t) {
    if (t <= 0.0) return a;
    if (t >= 1.0) return b;
    const int r = int(rOf(a) * (1 - t) + rOf(b) * t);
    const int g = int(gOf(a) * (1 - t) + gOf(b) * t);
    const int bl = int(bOf(a) * (1 - t) + bOf(b) * t);
    return rgb(r, g, bl);
}

// Halve each channel exactly like the manual: (c >> 1) & 0x7F7F7F.
inline Color darken(Color c) { return (c >> 1) & 0x7F7F7F; }

struct Vec2 {
    double x = 0.0, y = 0.0;
    Vec2() = default;
    Vec2(double x_, double y_) : x(x_), y(y_) {}
};

inline Vec2 operator+(Vec2 a, Vec2 b) { return {a.x + b.x, a.y + b.y}; }
inline Vec2 operator-(Vec2 a, Vec2 b) { return {a.x - b.x, a.y - b.y}; }
inline Vec2 operator*(Vec2 a, double s) { return {a.x * s, a.y * s}; }
inline double dot(Vec2 a, Vec2 b) { return a.x * b.x + a.y * b.y; }
inline double length(Vec2 a) { return std::sqrt(dot(a, a)); }

inline Vec2 fromAngle(double radians) { return {std::cos(radians), std::sin(radians)}; }

// ---------------------------------------------------------------------------
// Textures
// ---------------------------------------------------------------------------
struct Texture {
    int w = 0, h = 0;
    std::vector<Color> px;

    void resize(int W, int H) {
        w = W;
        h = H;
        px.assign(size_t(W) * size_t(H), 0);
    }
    Color at(int x, int y) const { return px[size_t(y) * size_t(w) + size_t(x)]; }
    void set(int x, int y, Color c) { px[size_t(y) * size_t(w) + size_t(x)] = c; }
    bool empty() const { return w <= 0 || h <= 0; }
};

struct Textures {
    std::vector<Texture> wall;   // indexed by (cell value - 1)
    Texture floor;
    Texture ceiling;
    Texture door;
    std::vector<Texture> sprites;
};

// ---------------------------------------------------------------------------
// Camera
// ---------------------------------------------------------------------------
struct Camera {
    Vec2 pos{2.5, 2.5};
    Vec2 dir{1.0, 0.0};    // unit
    Vec2 plane{0.0, 0.66}; // perpendicular to dir, length = tan(fov/2)
    double pitch = 0.0;    // screen-space offset in pixels (positive = look up)
    double jump = 0.0;     // camera height offset in world units (+ = up)

    double yaw() const { return std::atan2(dir.y, dir.x); }

    void setYaw(double radians) {
        dir = fromAngle(radians);
        plane = Vec2(-dir.y, dir.x) * 0.66;
    }
};

// ---------------------------------------------------------------------------
// Map + doors
// ---------------------------------------------------------------------------
struct Door {
    int x = 0, y = 0;
    bool horizontal = true; // panel spans x at y+0.5 (else spans y at x+0.5)
    double timer = 0.0;     // 0 = closed, 1 = fully open
    int state = 0;          // 0 closed, 1 opening, 2 open, 3 closing
};

class Map {
public:
    int w = 0, h = 0;
    std::vector<int> cells;    // 0 = empty, >0 = wall texture id (1-based)
    std::vector<Door> doors;
    std::vector<int> doorOf;   // cell -> door index or -1

    void resize(int W, int H) {
        w = W;
        h = H;
        cells.assign(size_t(W) * size_t(H), 0);
        doorOf.assign(size_t(W) * size_t(H), -1);
        doors.clear();
    }
    bool inside(int x, int y) const { return x >= 0 && y >= 0 && x < w && y < h; }
    int at(int x, int y) const { return inside(x, y) ? cells[size_t(y) * w + x] : -1; }
    void set(int x, int y, int v) {
        if (inside(x, y)) cells[size_t(y) * w + x] = v;
    }
    int doorAt(int x, int y) const { return inside(x, y) ? doorOf[size_t(y) * w + x] : -1; }
    void addDoor(const Door& d) {
        doors.push_back(d);
        if (inside(d.x, d.y)) doorOf[size_t(d.y) * w + d.x] = int(doors.size()) - 1;
    }
    // Solid for collision: a wall, or a door that is not (nearly) open.
    bool blocks(int x, int y) const {
        if (!inside(x, y)) return true;
        const int d = doorAt(x, y);
        if (d >= 0) return doors[size_t(d)].timer < 0.85;
        return at(x, y) > 0;
    }
};

// ---------------------------------------------------------------------------
// Ray casting
// ---------------------------------------------------------------------------
struct RayHit {
    bool hit = false;
    bool isDoor = false;
    int mapX = 0, mapY = 0;
    int side = 0;        // 0 = x-side hit, 1 = y-side hit
    double dist = 0.0;   // perpendicular distance (= ray parameter t)
    int texture = -1;    // wall texture id, -1 = nothing
    double u = 0.0;      // position along the wall face, [0,1)
};

// Casts the ray for screen column parameter cameraX ([-1,1]).
// texW is only used for nothing today but kept for API symmetry; distance/u are
// returned raw so callers decide how to map them.
inline RayHit castRay(const Map& map, const Camera& cam, double cameraX) {
    const Vec2 pos = cam.pos;
    const double rx = cam.dir.x + cam.plane.x * cameraX;
    const double ry = cam.dir.y + cam.plane.y * cameraX;

    int mapX = int(std::floor(pos.x));
    int mapY = int(std::floor(pos.y));

    const double ddx = (rx == 0.0) ? 1e30 : std::fabs(1.0 / rx);
    const double ddy = (ry == 0.0) ? 1e30 : std::fabs(1.0 / ry);

    int stepX = (rx < 0) ? -1 : 1;
    int stepY = (ry < 0) ? -1 : 1;
    double sdx = (rx < 0) ? (pos.x - mapX) * ddx : (mapX + 1.0 - pos.x) * ddx;
    double sdy = (ry < 0) ? (pos.y - mapY) * ddy : (mapY + 1.0 - pos.y) * ddy;

    RayHit out;
    for (int guard = 0; guard < 8192; ++guard) {
        int side;
        if (sdx < sdy) {
            sdx += ddx;
            mapX += stepX;
            side = 0;
        } else {
            sdy += ddy;
            mapY += stepY;
            side = 1;
        }

        if (!map.inside(mapX, mapY)) {
            out.hit = false;
            out.dist = 1e30;
            out.texture = -1;
            return out;
        }

        // Doors are thin, animated walls inside a cell: they may be missed.
        const int di = map.doorAt(mapX, mapY);
        if (di >= 0) {
            const Door& d = map.doors[size_t(di)];
            if (d.timer < 0.999) {
                double t = -1.0, u = 0.0;
                int dside = 0;
                if (d.horizontal) {
                    if (std::fabs(ry) > 1e-12) {
                        t = (mapY + 0.5 - pos.y) / ry;
                        if (t > 0.0) {
                            const double hx = pos.x + t * rx;
                            const double s = hx - mapX;               // 0..1
                            const double visible = 1.0 - d.timer;     // panel length
                            if (s >= 0.0 && s <= visible) {
                                u = std::fmod(s + d.timer, 1.0);
                                dside = 1;
                            } else {
                                t = -1.0;
                            }
                        }
                    }
                } else {
                    if (std::fabs(rx) > 1e-12) {
                        t = (mapX + 0.5 - pos.x) / rx;
                        if (t > 0.0) {
                            const double hy = pos.y + t * ry;
                            const double s = hy - mapY;
                            const double visible = 1.0 - d.timer;
                            if (s >= 0.0 && s <= visible) {
                                u = std::fmod(s + d.timer, 1.0);
                                dside = 0;
                            } else {
                                t = -1.0;
                            }
                        }
                    }
                }
                if (t > 0.0) {
                    out.hit = true;
                    out.isDoor = true;
                    out.mapX = mapX;
                    out.mapY = mapY;
                    out.side = dside;
                    out.dist = t;
                    out.texture = -1;
                    out.u = u;
                    return out;
                }
            }
            continue; // missed the panel: the ray flies through the doorway
        }

        const int cell = map.at(mapX, mapY);
        if (cell > 0) {
            out.hit = true;
            out.mapX = mapX;
            out.mapY = mapY;
            out.side = side;
            out.dist = (side == 0) ? (sdx - ddx) : (sdy - ddy);
            out.texture = cell - 1;
            if (side == 0)
                out.u = std::fmod(pos.y + out.dist * ry, 1.0);
            else
                out.u = std::fmod(pos.x + out.dist * rx, 1.0);
            if (out.u < 0) out.u += 1.0;
            return out;
        }
    }
    out.hit = false;
    out.dist = 1e30;
    out.texture = -1;
    return out;
}

// ---------------------------------------------------------------------------
// Projection helpers (shared by the renderer and the golden tests)
// ---------------------------------------------------------------------------
inline int wallHeightPixels(double dist, int h) {
    if (dist < 1e-6) dist = 1e-6;
    return int(double(h) / dist);
}

// Horizontal distance from the eye to the floor seen at screen row y.
// Returns <= 0 when the row is on/above the horizon.
inline double floorRowDistance(int y, int h, double pitch, double jump) {
    const double horizon = h * 0.5 + pitch;
    const double p = double(y) - horizon;
    if (p <= 1e-9) return -1.0;
    return (0.5 + jump) * double(h) / p;
}

inline double ceilRowDistance(int y, int h, double pitch, double jump) {
    const double horizon = h * 0.5 + pitch;
    const double p = horizon - double(y);
    if (p <= 1e-9) return -1.0;
    return (0.5 - jump) * double(h) / p;
}

// World position of the floor/ceiling point seen at pixel (x, y).
// For the floor pass d = floorRowDistance(y); for the ceiling pass d = ceilRowDistance(y).
inline Vec2 rowPoint(const Camera& cam, int x, int y, int w, double d) {
    (void)y; // the row is implied by d; kept in the signature for call-site clarity
    const double u = 2.0 * double(x) / double(w) - 1.0;
    const Vec2 r = cam.dir + cam.plane * u;
    return cam.pos + r * d;
}

struct SpriteProjection {
    bool visible = false;
    double b = 0.0;        // lateral offset in camera space
    double a = 0.0;        // depth
    double screenX = 0.0;  // center column
    double size = 0.0;     // on-screen size (square sprites)
};

inline SpriteProjection projectSprite(const Camera& cam, Vec2 p, int w, int h, double scale = 1.0) {
    SpriteProjection s;
    const double det = cam.plane.x * cam.dir.y - cam.dir.x * cam.plane.y;
    if (std::fabs(det) < 1e-12) return s;
    const double inv = 1.0 / det;
    const Vec2 d = p - cam.pos;

    s.b = inv * (cam.dir.y * d.x - cam.dir.x * d.y);
    s.a = inv * (-cam.plane.y * d.x + cam.plane.x * d.y);
    if (s.a <= 1e-6) return s;

    s.screenX = (double(w) * 0.5) * (1.0 + s.b / s.a);
    s.size = double(h) / s.a * scale;
    s.visible = true;
    return s;
}

// ---------------------------------------------------------------------------
// Sprites and scene
// ---------------------------------------------------------------------------
struct Sprite {
    Vec2 pos;
    int texture = 0;   // index into Textures::sprites
    double scale = 1.0;
    double vMove = 0.0; // world units up (+) / down (-) from "standing on the floor"
};

struct Scene {
    Map map;
    std::vector<Sprite> sprites;
    Textures tex;
};

struct RenderOptions {
    bool drawFloor = true;
    bool drawCeiling = true;
    bool useFog = true;
    double fogStart = 5.0;
    double fogEnd = 20.0;
    Color fogColor = rgb(8, 9, 14);
    bool minimap = false;
    int minimapCell = 7;
};

// ---------------------------------------------------------------------------
// Renderer
// ---------------------------------------------------------------------------
class Renderer {
public:
    int w = 0, h = 0;
    std::vector<Color> fb;
    std::vector<double> zbuf;
    std::vector<int> order;
    std::vector<double> dist2;

    Renderer(int W, int H) : w(W), h(H) { fb.assign(size_t(W) * size_t(H), 0); }

    void render(const Scene& scene, const Camera& cam, const RenderOptions& opt);

    void writePPM(const std::string& path) const;

private:
    void renderFloorCeiling(const Scene& s, const Camera& cam, const RenderOptions& opt);
    void renderWalls(const Scene& s, const Camera& cam, const RenderOptions& opt);
    void renderSprites(const Scene& s, const Camera& cam, const RenderOptions& opt);
    void drawMinimap(const Scene& s, const Camera& cam, const RenderOptions& opt);

    double fogFactor(double d, const RenderOptions& opt) const {
        if (!opt.useFog) return 0.0;
        if (d <= opt.fogStart) return 0.0;
        if (d >= opt.fogEnd) return 1.0;
        return (d - opt.fogStart) / (opt.fogEnd - opt.fogStart);
    }
};

inline void Renderer::render(const Scene& scene, const Camera& cam, const RenderOptions& opt) {
    std::fill(fb.begin(), fb.end(), opt.fogColor);
    std::fill(zbuf.begin(), zbuf.end(), 1e30);
    if (zbuf.size() != size_t(w)) zbuf.assign(size_t(w), 1e30);

    if (opt.drawFloor || opt.drawCeiling) renderFloorCeiling(scene, cam, opt);
    renderWalls(scene, cam, opt);
    renderSprites(scene, cam, opt);
    if (opt.minimap) drawMinimap(scene, cam, opt);
}

inline void Renderer::renderFloorCeiling(const Scene& s, const Camera& cam, const RenderOptions& opt) {
    const double horizon = h * 0.5 + cam.pitch;
    const Vec2 r0 = cam.dir - cam.plane; // left edge
    const Vec2 r1 = cam.dir + cam.plane; // right edge

    for (int y = 0; y < h; ++y) {
        const double pFloor = double(y) - horizon;
        const double pCeil = horizon - double(y);

        const bool isFloor = pFloor > 0.5;
        const bool isCeil = pCeil > 0.5;
        if (!(isFloor && opt.drawFloor) && !(isCeil && opt.drawCeiling)) continue;

        const double d = isFloor ? (0.5 + cam.jump) * h / pFloor
                                 : (0.5 - cam.jump) * h / pCeil;
        if (d <= 0.0) continue;

        const Texture& tex = isFloor ? s.tex.floor : s.tex.ceiling;
        if (tex.empty()) continue;

        const double stepX = d * (r1.x - r0.x) / double(w);
        const double stepY = d * (r1.y - r0.y) / double(w);
        double fx = cam.pos.x + d * r0.x;
        double fy = cam.pos.y + d * r0.y;
        const double fog = fogFactor(d, opt);
        const int tw = tex.w, th = tex.h;
        const int maskX = (tw & (tw - 1)) == 0 ? tw - 1 : -1;
        const int maskY = (th & (th - 1)) == 0 ? th - 1 : -1;

        Color* row = &fb[size_t(y) * size_t(w)];
        for (int x = 0; x < w; ++x) {
            const int cx = int(std::floor(fx));
            const int cy = int(std::floor(fy));
            int tx = int(tw * (fx - cx));
            int ty = int(th * (fy - cy));
            tx = maskX >= 0 ? (tx & maskX) : ((tx % tw) + tw) % tw;
            ty = maskY >= 0 ? (ty & maskY) : ((ty % th) + th) % th;

            Color c = tex.at(tx, ty);
            if (fog > 0.0) c = blend(c, opt.fogColor, fog);

            row[x] = c;
            fx += stepX;
            fy += stepY;
        }
    }
}

inline void Renderer::renderWalls(const Scene& s, const Camera& cam, const RenderOptions& opt) {
    const double horizon = h * 0.5 + cam.pitch;

    for (int x = 0; x < w; ++x) {
        const double cameraX = 2.0 * double(x) / double(w) - 1.0;
        const RayHit hit = castRay(s.map, cam, cameraX);

        zbuf[size_t(x)] = hit.hit ? hit.dist : 1e30;
        if (!hit.hit) continue;

        const Texture& tex = hit.isDoor ? s.tex.door
                                        : (hit.texture >= 0 && hit.texture < int(s.tex.wall.size())
                                               ? s.tex.wall[size_t(hit.texture)]
                                               : s.tex.wall.empty() ? s.tex.door : s.tex.wall[0]);
        if (tex.empty()) continue;

        const double dist = std::max(hit.dist, 1e-4);
        const int lineH = int(double(h) / dist);
        const double off = cam.jump * double(h) / dist;
        const double topf = horizon - lineH * 0.5 + off;

        int y0 = int(std::floor(topf));
        int y1 = int(std::floor(topf + lineH));
        if (y0 < 0) y0 = 0;
        if (y1 > h) y1 = h;
        if (y1 <= y0) continue;

        int texX = int(hit.u * tex.w);
        if (!hit.isDoor && ((hit.side == 0 && cam.dir.x + cam.plane.x * cameraX > 0) ||
                            (hit.side == 1 && cam.dir.y + cam.plane.y * cameraX < 0))) {
            texX = tex.w - texX - 1;
        }
        texX = ((texX % tex.w) + tex.w) % tex.w;

        const double step = double(tex.h) / double(lineH);
        double texPos = (double(y0) - topf) * step;
        const double fog = fogFactor(dist, opt);
        const bool shadow = (hit.side == 1);

        for (int y = y0; y < y1; ++y) {
            int ty = int(texPos);
            texPos += step;
            ty = ((ty % tex.h) + tex.h) % tex.h;

            Color c = tex.at(texX, ty);
            if (shadow) c = darken(c);
            if (fog > 0.0) c = blend(c, opt.fogColor, fog);
            fb[size_t(y) * size_t(w) + size_t(x)] = c;
        }
    }
}

inline void Renderer::renderSprites(const Scene& s, const Camera& cam, const RenderOptions& opt) {
    if (s.sprites.empty()) return;

    order.resize(s.sprites.size());
    dist2.resize(s.sprites.size());
    for (size_t i = 0; i < s.sprites.size(); ++i) {
        order[i] = int(i);
        const Vec2 d = s.sprites[i].pos - cam.pos;
        dist2[i] = dot(d, d);
    }
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return dist2[size_t(a)] > dist2[size_t(b)]; });

    const double horizon = h * 0.5 + cam.pitch;

    for (int idx : order) {
        const Sprite& sp = s.sprites[size_t(idx)];
        const SpriteProjection p = projectSprite(cam, sp.pos, w, h, sp.scale);
        if (!p.visible) continue;
        if (sp.texture < 0 || sp.texture >= int(s.tex.sprites.size())) continue;
        const Texture& tex = s.tex.sprites[size_t(sp.texture)];
        if (tex.empty()) continue;

        const double vOff = (0.5 - sp.scale * 0.5 + sp.vMove) * double(h) / p.a;
        const double top = horizon - p.size * 0.5 + vOff;
        const double left = p.screenX - p.size * 0.5;

        int x0 = int(std::floor(left));
        int x1 = int(std::floor(left + p.size));
        int y0 = int(std::floor(top));
        int y1 = int(std::floor(top + p.size));
        if (x0 < 0) x0 = 0;
        if (x1 > w) x1 = w;
        if (y0 < 0) y0 = 0;
        if (y1 > h) y1 = h;
        if (x1 <= x0 || y1 <= y0) continue;

        const double fog = fogFactor(p.a, opt);

        for (int x = x0; x < x1; ++x) {
            if (p.a >= zbuf[size_t(x)]) continue;
            const double u = (double(x) - left) / p.size;
            int tx = int(u * tex.w);
            tx = ((tx % tex.w) + tex.w) % tex.w;

            for (int y = y0; y < y1; ++y) {
                const double v = (double(y) - top) / p.size;
                int ty = int(v * tex.h);
                ty = ((ty % tex.h) + tex.h) % tex.h;

                Color c = tex.at(tx, ty);
                if ((c & 0x00FFFFFF) == 0) continue; // black = transparent
                if (fog > 0.0) c = blend(c, opt.fogColor, fog);
                fb[size_t(y) * size_t(w) + size_t(x)] = c;
            }
        }
    }
}

inline void Renderer::drawMinimap(const Scene& s, const Camera& cam, const RenderOptions& opt) {
    const int cell = std::max(2, opt.minimapCell);
    const int mh = s.map.h * cell;
    const int ox = 10;
    const int oy = h - mh - 10;
    if (oy < 0) return;

    for (int my = 0; my < s.map.h; ++my) {
        for (int mx = 0; mx < s.map.w; ++mx) {
            Color c = rgb(18, 20, 26);
            if (s.map.at(mx, my) > 0) c = rgb(92, 96, 108);
            if (s.map.doorAt(mx, my) >= 0) c = rgb(170, 120, 40);
            for (int py = 0; py < cell - 1; ++py)
                for (int px = 0; px < cell - 1; ++px) {
                    const int X = ox + mx * cell + px;
                    const int Y = oy + my * cell + py;
                    if (X >= 0 && X < w && Y >= 0 && Y < h) fb[size_t(Y) * size_t(w) + size_t(X)] = c;
                }
        }
    }
    // sprites as dots
    for (const Sprite& sp : s.sprites) {
        const int X = ox + int(sp.pos.x * cell);
        const int Y = oy + int(sp.pos.y * cell);
        for (int dy = -1; dy <= 1; ++dy)
            for (int dx = -1; dx <= 1; ++dx) {
                const int xx = X + dx, yy = Y + dy;
                if (xx >= 0 && xx < w && yy >= 0 && yy < h) fb[size_t(yy) * size_t(w) + size_t(xx)] = rgb(220, 70, 60);
            }
    }
    // player arrow
    const int px = ox + int(cam.pos.x * cell);
    const int py = oy + int(cam.pos.y * cell);
    for (int i = 0; i < 4; ++i) {
        const int X = px + int(cam.dir.x * i);
        const int Y = py + int(cam.dir.y * i);
        if (X >= 0 && X < w && Y >= 0 && Y < h) fb[size_t(Y) * size_t(w) + size_t(X)] = rgb(255, 255, 255);
    }
}

inline void Renderer::writePPM(const std::string& path) const {
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return;
    std::fprintf(f, "P6\n%d %d\n255\n", w, h);
    std::vector<unsigned char> row(size_t(w) * 3);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const Color c = fb[size_t(y) * size_t(w) + size_t(x)];
            row[size_t(x) * 3 + 0] = (unsigned char)rOf(c);
            row[size_t(x) * 3 + 1] = (unsigned char)gOf(c);
            row[size_t(x) * 3 + 2] = (unsigned char)bOf(c);
        }
        std::fwrite(row.data(), 1, row.size(), f);
    }
    std::fclose(f);
}

} // namespace rc
