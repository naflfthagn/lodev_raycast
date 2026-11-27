// golden.cpp — numerical acceptance tests taken from the manual's test vectors.
//
//   P1 §12  wall casting   (4 cases)
//   P2 §9   floor casting  (row distance + 2 sample points)
//   P3 §10  sprite projection (3 cases)
//   plus camera invariants and a determinism check.
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "engine.hpp"
#include "textures.hpp"

namespace {

int gPass = 0, gFail = 0;

void check(bool ok, const std::string& name) {
    if (ok) {
        ++gPass;
    } else {
        ++gFail;
        std::printf("  FAIL  %s\n", name.c_str());
    }
}

void near(double got, double want, double eps, const std::string& name) {
    const bool ok = std::fabs(got - want) <= eps;
    if (!ok) std::printf("        %s: got %.9f want %.9f\n", name.c_str(), got, want);
    check(ok, name);
}

rc::Map ringMap() {
    rc::Map m;
    m.resize(5, 5);
    for (int y = 0; y < 5; ++y)
        for (int x = 0; x < 5; ++x)
            m.set(x, y, (x == 0 || y == 0 || x == 4 || y == 4) ? 1 : 0);
    return m;
}

struct WallCase {
    const char* name;
    double px, py, dx, dy, plx, ply;
    int side;
    double dist;
    int texX;
};

void testWalls() {
    std::printf("[P1 §12] wall casting\n");
    const rc::Map m = ringMap();
    const double k = 0.7071067811865476;
    const WallCase cases[] = {
        {"A +x", 2.5, 2.5, 1, 0, 0, 0.66, 0, 1.5, 31},
        {"B +y", 2.5, 2.5, 0, 1, 0.66, 0, 1, 1.5, 32},
        {"C -x", 2.5, 2.5, -1, 0, 0, -0.66, 0, 1.5, 32},
        {"D diag", 2.5, 2.25, k, k, k, -k, 0, 2.121320343559643, 15},
    };
    for (const auto& c : cases) {
        rc::Camera cam;
        cam.pos = {c.px, c.py};
        cam.dir = {c.dx, c.dy};
        cam.plane = {c.plx, c.ply};
        const rc::RayHit h = rc::castRay(m, cam, 0.0);
        check(h.hit, std::string(c.name) + ": hit");
        near(double(h.side), c.side, 0, std::string(c.name) + ": side");
        near(h.dist, c.dist, 1e-9, std::string(c.name) + ": dist");
        int texX = int(h.u * 64.0);
        const double rx = c.dx + c.plx * 0.0;
        const double ry = c.dy + c.ply * 0.0;
        if (h.side == 0 && rx > 0) texX = 64 - texX - 1;
        if (h.side == 1 && ry < 0) texX = 64 - texX - 1;
        near(texX, c.texX, 0, std::string(c.name) + ": texX");
        near(double(rc::wallHeightPixels(h.dist, 480)), std::floor(480.0 / c.dist), 0,
             std::string(c.name) + ": lineHeight");
    }
}

void testFloor() {
    std::printf("[P2 §9] floor casting\n");
    near(rc::floorRowDistance(360, 480, 0, 0), 2.0, 1e-12, "row 360 -> 2.0");
    near(rc::floorRowDistance(241, 480, 0, 0), 240.0, 1e-9, "row 241 -> 240");
    near(rc::floorRowDistance(479, 480, 0, 0), 240.0 / 239.0, 1e-12, "row 479 -> 240/239");
    check(rc::floorRowDistance(240, 480, 0, 0) < 0, "horizon row skipped");
    check(rc::floorRowDistance(239, 480, 0, 0) < 0, "above horizon skipped");

    // Case A: dir +x, row 360, x=160 -> world (4.5, 1.84)
    {
        rc::Camera cam;
        cam.pos = {2.5, 2.5};
        cam.dir = {1, 0};
        cam.plane = {0, 0.66};
        const double d = rc::floorRowDistance(360, 480, 0, 0);
        const rc::Vec2 p = rc::rowPoint(cam, 160, 360, 640, d);
        near(p.x, 4.5, 1e-12, "A floorX");
        near(p.y, 1.84, 1e-12, "A floorY");
        const int cellX = int(std::floor(p.x)), cellY = int(std::floor(p.y));
        near(cellX, 4, 0, "A cellX");
        near(cellY, 1, 0, "A cellY");
        near(int(64.0 * (p.x - cellX)), 32, 0, "A tx");
        near(int(64.0 * (p.y - cellY)), 53, 0, "A ty");
    }

    // Case B: 45 deg, row 360, x=320 -> (3.91421, 3.91421)
    {
        const double k = 0.7071067811865476;
        rc::Camera cam;
        cam.pos = {2.5, 2.5};
        cam.dir = {k, k};
        cam.plane = {k, -k};
        const double d = rc::floorRowDistance(360, 480, 0, 0);
        const rc::Vec2 p = rc::rowPoint(cam, 320, 360, 640, d);
        near(p.x, 3.914213562373095, 1e-9, "B floorX");
        near(p.y, 3.914213562373095, 1e-9, "B floorY");
        const int cellX = int(std::floor(p.x)), cellY = int(std::floor(p.y));
        near(cellX, 3, 0, "B cellX");
        near(cellY, 3, 0, "B cellY");
        near(int(64.0 * (p.x - cellX)), 58, 0, "B tx");
    }
}

void testSprites() {
    std::printf("[P3 §10] sprite projection\n");
    rc::Camera cam;
    cam.pos = {22.0, 11.5};
    cam.dir = {-1, 0};
    cam.plane = {0, 0.66};

    {
        const auto p = rc::projectSprite(cam, {20.5, 11.5}, 640, 480);
        check(p.visible, "A visible");
        near(p.b, 0.0, 1e-12, "A b");
        near(p.a, 1.5, 1e-12, "A a");
        near(p.screenX, 320.0, 1e-9, "A screenX");
        near(p.size, 320.0, 1e-9, "A size");
        const double left = p.screenX - p.size * 0.5;
        near((320.0 - left) / p.size * 64.0, 32.0, 1e-9, "A texX");
    }
    {
        const auto p = rc::projectSprite(cam, {21.0, 12.0}, 640, 480);
        check(p.visible, "B visible");
        near(p.b, 0.7575757575757576, 1e-9, "B b");
        near(p.a, 1.0, 1e-12, "B a");
        near(p.screenX, 562.4242424242424, 1e-9, "B screenX");
        near(p.size, 480.0, 1e-9, "B size");
    }
    {
        const auto p = rc::projectSprite(cam, {22.5, 11.5}, 640, 480);
        check(!p.visible, "C behind camera is rejected");
    }
}

void testCameraInvariants() {
    std::printf("[invariants] camera rotation\n");
    rc::Camera c;
    c.pos = {9.5, 12.0};
    c.setYaw(0.0);
    for (int i = 0; i < 360; ++i) {
        c.setYaw(double(i) * 3.14159265358979323846 / 180.0);
        near(rc::dot(c.dir, c.dir), 1.0, 1e-12, "|dir|=1");
        near(rc::dot(c.dir, c.plane), 0.0, 1e-12, "dir.plane=0");
        near(rc::length(c.plane), 0.66, 1e-12, "|plane|=0.66");
    }
}

void testDeterminism(const rc::Scene& base) {
    std::printf("[determinism] identical renders\n");
    rc::Scene s = base;
    rc::Camera cam;
    cam.pos = {9.5, 14.0};
    cam.setYaw(-3.14159265358979323846 / 2.0);
    rc::RenderOptions opt;
    opt.minimap = true;
    rc::Renderer a(160, 120), b(160, 120);
    a.render(s, cam, opt);
    b.render(s, cam, opt);
    bool same = a.fb == b.fb;
    check(same, "two renders match byte for byte");
}

} // namespace

int main() {
    testWalls();
    testFloor();
    testSprites();
    testCameraInvariants();

    rc::Scene scene;
    scene.map.resize(8, 8);
    for (int i = 0; i < 8; ++i) {
        scene.map.set(i, 0, 1);
        scene.map.set(i, 7, 1);
        scene.map.set(0, i, 1);
        scene.map.set(7, i, 1);
    }
    scene.map.addDoor({3, 3, true, 0.0, 0});
    scene.tex = rc::makeTextures();
    scene.sprites.push_back({{4.5, 4.5}, 0, 0.6, 0.4});
    testDeterminism(scene);

    std::printf("\n%d passed, %d failed\n", gPass, gFail);
    return gFail == 0 ? 0 : 1;
}
