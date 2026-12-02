// headless host: <exe> <game folder> [--instance N], run from the folder that gets logs, hdd and cap
// the game folder may come from GAME_DIR instead
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <thread>
#include <vector>

#include "app/app.h"
#include "core/log.h"
#include "harness.h"
#include "image_symbols.h"
#include "kernel/kernel.h"
#include "xex/package.h"

int main(int argc, char** argv) {
    std::string game;
    for (int i = 1; i < argc; i++) {
        if (!std::strcmp(argv[i], "--instance") && i + 1 < argc) setenv("INSTANCE", argv[++i], 1);
        else game = argv[i];
    }
    // a relaunch into another image comes back without arguments
    if (game.empty() && std::getenv("GAME_DIR")) game = std::getenv("GAME_DIR");
    setenv("GAME_DIR", game.c_str(), 1);
    if (game.empty()) {
        std::fprintf(stderr, "usage: %s <game folder> [--instance N]\n", argv[0]);
        return 2;
    }
    logx::Init((app::ExeDir() / "logs").string(), app::kGame.log);
    app::Load();
    if (app::kGame.init) app::kGame.init();
    if (app::kGame.window) app::kGame.window(nullptr);
    std::string hdd = app::Instance() > 1 ? "hdd" + std::to_string(app::Instance()) : "hdd";
    std::ifstream f(game + "/" + IMAGE_XEX, std::ios::binary);
    std::vector<uint8_t> xex((std::istreambuf_iterator<char>(f)), {});
    // the first title update package in the game folder, which Boot rejects when it has no patch for the xex
    std::vector<uint8_t> update;
    std::vector<std::filesystem::path> packages = xex::PackagesIn(game);
    if (!packages.empty()) {
        std::ifstream p(packages[0], std::ios::binary);
        update.assign(std::istreambuf_iterator<char>(p), {});
    }
    if (!kernel::Boot(xex, update, IMAGE_XEX, game, (app::ExeDir() / hdd).string())) return 1;
    // with HARNESS_STATS set, a line every that many seconds: frames presented so far and the draws, clears and
    // resolves since the last line
    int every = std::getenv("HARNESS_STATS") ? std::max(std::atoi(std::getenv("HARNESS_STATS")), 1) : 0;
    uint64_t draws = 0;
    for (int second = 1;; second++) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        if (every && second % every == 0) {
            uint64_t now = harness::g_draws;
            LOGR("harness: frame %llu, %llu draws since", static_cast<unsigned long long>(harness::g_frames.load()),
                 static_cast<unsigned long long>(now - draws));
            draws = now;
        }
        logx::Flush();
    }
}
