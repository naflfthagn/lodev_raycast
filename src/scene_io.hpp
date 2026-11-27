// scene_io.hpp - text scene format shared by the renderer CLI and the game.
#pragma once

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#include "engine.hpp"

namespace rc {

struct SceneConfig {
    double fogStart = 6.0;
    double fogEnd = 18.0;
    Color fogColor = rgb(10, 11, 16);
    double openTime = 1.2;
};

// Parses a .scene file. On failure returns false and fills `err`.
inline bool loadScene(const std::string& path, Scene& scene, SceneConfig& cfg, std::string& err) {
    std::ifstream f(path);
    if (!f) {
        err = "cannot open scene: " + path;
        return false;
    }
    std::stringstream ss;
    ss << f.rdbuf();
    std::string text = ss.str();
    if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF &&
        static_cast<unsigned char>(text[1]) == 0xBB && static_cast<unsigned char>(text[2]) == 0xBF) {
        text.erase(0, 3); // tolerate a UTF-8 BOM
    }

    std::string clean;
    clean.reserve(text.size());
    {
        std::istringstream lines(text);
        std::string line;
        while (std::getline(lines, line)) {
            const auto hash = line.find('#');
            if (hash != std::string::npos) line = line.substr(0, hash);
            clean += line;
            clean += '\n';
        }
    }

    std::istringstream in(clean);
    std::string tok;
    while (in >> tok) {
        if (tok == "size") {
            int w = 0, h = 0;
            in >> w >> h;
            if (w <= 0 || h <= 0 || w > 256 || h > 256) {
                err = "bad size";
                return false;
            }
            scene.map.resize(w, h);
        } else if (tok == "map") {
            if (scene.map.w == 0) {
                err = "map before size";
                return false;
            }
            for (int i = 0; i < scene.map.w * scene.map.h; ++i) {
                int v = 0;
                if (!(in >> v)) {
                    err = "map truncated";
                    return false;
                }
                scene.map.set(i % scene.map.w, i / scene.map.w, v);
            }
        } else if (tok == "door") {
            int x = 0, y = 0;
            std::string orient;
            in >> x >> y >> orient;
            Door d;
            d.x = x;
            d.y = y;
            d.horizontal = (orient == "h");
            scene.map.addDoor(d);
        } else if (tok == "sprite") {
            double x = 0, y = 0, sc = 1, vm = 0;
            int t = 0;
            in >> x >> y >> t >> sc >> vm;
            Sprite s;
            s.pos = {x, y};
            s.texture = t;
            s.scale = sc;
            s.vMove = vm;
            scene.sprites.push_back(s);
        } else if (tok == "fog") {
            int r = 0, g = 0, b = 0;
            in >> cfg.fogStart >> cfg.fogEnd >> r >> g >> b;
            cfg.fogColor = rgb(r, g, b);
        } else if (tok == "openTime") {
            in >> cfg.openTime;
        } else if (tok == "end") {
            // block terminator
        } else {
            err = "unknown token: " + tok;
            return false;
        }
    }
    if (scene.map.w == 0) {
        err = "scene has no map";
        return false;
    }
    return true;
}

} // namespace rc
