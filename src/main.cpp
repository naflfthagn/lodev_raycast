// main.cpp - CLI front-end: stills, animation frames, and a benchmark mode.
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "engine.hpp"
#include "scene_io.hpp"
#include "textures.hpp"

namespace {

constexpr double kPi = 3.14159265358979323846;

rc::Camera cameraAt(double t) {
    rc::Camera c;
    double y;
    if (t < 2.2) {
        y = 17.4 + (11.0 - 17.4) * (t / 2.2);
    } else {
        const double k = std::min(1.0, (t - 2.2) / 1.8);
        y = 11.0 + (7.8 - 11.0) * k;
    }
    double yaw = -kPi / 2.0;
    if (t > 2.6) {
        const double k = std::min(1.0, (t - 2.6) / 1.4);
        const double s = k * k * (3.0 - 2.0 * k); // smoothstep
        yaw = -kPi / 2.0 + 0.22 * s;
    }
    double pitch = 0.0;
    if (t > 2.8) {
        const double k = std::min(1.0, (t - 2.8) / 1.2);
        pitch = 12.0 * k * k * (3.0 - 2.0 * k);
    }
    c.pos = {9.5, y};
    c.setYaw(yaw);
    c.pitch = pitch;
    return c;
}

void advanceDoors(rc::Scene& scene, double t, double openTime) {
    const double dt = std::max(0.0, t - 0.6);
    const double timer = std::min(1.0, dt / std::max(0.01, openTime));
    for (auto& d : scene.map.doors) d.timer = timer;
}

void usage() {
    std::printf(
        "raycast - Wolfenstein-style renderer\n"
        "  --scene <file>        scene description (default scenes/demo.scene)\n"
        "  --out <file.ppm>      output image for still mode\n"
        "  --w <n> --h <n>       resolution (default 640x480)\n"
        "  --pos x,y             camera position\n"
        "  --yaw <deg>           camera yaw in degrees (0 = +x, 90 = +y)\n"
        "  --pitch <px>          look up/down screen offset\n"
        "  --jump <units>        camera height offset (+ = up)\n"
        "  --time <s>            door animation time\n"
        "  --fov <planeLen>      camera plane length (default 0.66)\n"
        "  --minimap             overlay a minimap\n"
        "  --bench <n>           benchmark n frames\n"
        "  --anim <dir>          write animation frames to dir\n"
        "  --frames <n> --fps <f>\n");
}

} // namespace

int main(int argc, char** argv) {
    std::string scenePath = "scenes/demo.scene";
    std::string outPath;
    std::string animDir;
    int W = 640, H = 480;
    int bench = 0, frames = 0;
    double fps = 24.0;
    double time = 0.0;
    double fov = 0.66;
    bool minimap = false;
    rc::Camera cam;
    cam.pos = {9.5, 16.5};
    cam.setYaw(-kPi / 2.0);
    bool havePos = false, haveYaw = false;

    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        auto next = [&](const char* what) -> std::string {
            if (i + 1 >= argc) {
                std::fprintf(stderr, "missing value for %s\n", what);
                std::exit(2);
            }
            return argv[++i];
        };
        if (a == "--scene") scenePath = next("--scene");
        else if (a == "--out") outPath = next("--out");
        else if (a == "--w") W = std::stoi(next("--w"));
        else if (a == "--h") H = std::stoi(next("--h"));
        else if (a == "--pitch") cam.pitch = std::stod(next("--pitch"));
        else if (a == "--jump") cam.jump = std::stod(next("--jump"));
        else if (a == "--time") time = std::stod(next("--time"));
        else if (a == "--fov") fov = std::stod(next("--fov"));
        else if (a == "--bench") bench = std::stoi(next("--bench"));
        else if (a == "--frames") frames = std::stoi(next("--frames"));
        else if (a == "--fps") fps = std::stod(next("--fps"));
        else if (a == "--anim") animDir = next("--anim");
        else if (a == "--minimap") minimap = true;
        else if (a == "--pos") {
            const std::string v = next("--pos");
            const auto comma = v.find(',');
            cam.pos.x = std::stod(v.substr(0, comma));
            cam.pos.y = std::stod(v.substr(comma + 1));
            havePos = true;
        } else if (a == "--yaw") {
            cam.setYaw(std::stod(next("--yaw")) * kPi / 180.0);
            haveYaw = true;
        } else if (a == "-h" || a == "--help") {
            usage();
            return 0;
        } else {
            std::fprintf(stderr, "unknown option: %s\n", a.c_str());
            usage();
            return 2;
        }
    }
    (void)havePos;
    (void)haveYaw;

    rc::Scene scene;
    rc::SceneConfig cfg;
    std::string err;
    if (!rc::loadScene(scenePath, scene, cfg, err)) {
        std::fprintf(stderr, "scene error: %s\n", err.c_str());
        return 1;
    }
    scene.tex = rc::makeTextures();

    // sanity: wall ids must map to existing textures
    for (int i = 0; i < scene.map.w * scene.map.h; ++i) {
        const int v = scene.map.cells[size_t(i)];
        if (v > int(scene.tex.wall.size())) {
            std::fprintf(stderr, "map uses wall id %d but only %d textures exist\n", v,
                         int(scene.tex.wall.size()));
            return 1;
        }
    }

    cam.plane = rc::Vec2(-cam.dir.y, cam.dir.x) * fov;
    advanceDoors(scene, time, cfg.openTime);

    rc::RenderOptions opt;
    opt.fogStart = cfg.fogStart;
    opt.fogEnd = cfg.fogEnd;
    opt.fogColor = cfg.fogColor;
    opt.minimap = minimap;

    if (bench > 0) {
        rc::Renderer r(W, H);
        rc::Camera c = cam;
        const auto t0 = std::chrono::high_resolution_clock::now();
        for (int i = 0; i < bench; ++i) {
            c.setYaw(-kPi / 2.0 + 2.0 * kPi * double(i) / double(bench));
            c.plane = rc::Vec2(-c.dir.y, c.dir.x) * fov;
            r.render(scene, c, opt);
        }
        const auto t1 = std::chrono::high_resolution_clock::now();
        const double sec = std::chrono::duration<double>(t1 - t0).count();
        std::printf("bench: %d frames in %.3f s  ->  %.2f ms/frame  (%.1f fps)\n", bench, sec,
                    1000.0 * sec / double(bench), double(bench) / sec);
        return 0;
    }

    if (!animDir.empty()) {
        if (frames <= 0) {
            std::fprintf(stderr, "--anim requires --frames\n");
            return 2;
        }
        rc::Renderer r(W, H);
        for (int i = 0; i < frames; ++i) {
            const double t = double(i) / fps;
            rc::Camera c = cameraAt(t);
            c.plane = rc::Vec2(-c.dir.y, c.dir.x) * fov;
            advanceDoors(scene, t, cfg.openTime);
            r.render(scene, c, opt);
            char name[512];
            std::snprintf(name, sizeof(name), "%s/frame_%04d.ppm", animDir.c_str(), i);
            r.writePPM(name);
        }
        std::printf("wrote %d frames to %s\n", frames, animDir.c_str());
        return 0;
    }

    if (outPath.empty()) outPath = "out/frame.ppm";
    rc::Renderer r(W, H);
    r.render(scene, cam, opt);
    r.writePPM(outPath);
    std::printf("wrote %s (%dx%d)\n", outPath.c_str(), W, H);
    return 0;
}


