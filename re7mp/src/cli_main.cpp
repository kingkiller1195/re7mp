// re7mp_cli: headless front end for the engine (handy for debugging and scripts).
//   re7mp_cli --data-dir <game>/reframework/data --loopback
//   re7mp_cli --data-dir <game>/reframework/data --peer <host:port> [--listen <port>]
//   --tcp-host (the default) or --tcp-join picks the side, Ethan's friend (the loopback bot) walks after you by default (10.5; Orbit is gone), --bot-stationary parks it, --bot-follow is the default (10.26: --bot-beside is gone; in the game the script's F5 key switches follow / stay), --bot-as <ethan|mia|clancy|pete|andre|chris|zoe|joe> sets what it looks like
#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>

#include "engine.hpp"

namespace {
std::atomic<bool> g_run{true};
void on_signal(int) { g_run = false; }
}  // namespace

int main(int argc, char** argv) {
    re7mp::Config cfg;
    cfg.mode = re7mp::Mode::Network;
    cfg.ip_lobby = true;  // (13.9996) the same link as the launcher's Host and Join
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        const bool has_next = i + 1 < argc;
        if (a == "--loopback") {
            cfg.mode = re7mp::Mode::Loopback;
        } else if (a == "--tcp-host") {
            cfg.transport = re7mp::Transport::TcpHost;
        } else if (a == "--tcp-join") {
            cfg.transport = re7mp::Transport::TcpJoin;
        } else if (a == "--share-saves") {
            cfg.save_sync = true;
        } else if (a == "--save-dir" && has_next) {
            cfg.save_dir = argv[++i];
            cfg.save_sync = true;
        } else if (a == "--bot-stationary") {
            cfg.bot_mode = re7mp::BotMode::Stationary;
        } else if (a == "--bot-follow") {  // 9.37
            cfg.bot_mode = re7mp::BotMode::Follow;
        } else if (a == "--bot-as" && has_next) {  // 10.5: what Ethan's friend looks like
            cfg.bot_character = argv[++i];
        } else if (a == "--name" && has_next) {
            cfg.name = argv[++i];
        } else if (a == "--data-dir" && has_next) {
            cfg.data_dir = argv[++i];
        } else if (a == "--listen" && has_next) {
            cfg.listen_port = static_cast<uint16_t>(std::atoi(argv[++i]));
        } else if (a == "--peer" && has_next) {
            const std::string v = argv[++i];
            const auto colon = v.rfind(':');
            cfg.peer_host = colon == std::string::npos ? v : v.substr(0, colon);
            if (colon != std::string::npos) cfg.peer_port = static_cast<uint16_t>(std::atoi(v.substr(colon + 1).c_str()));
        } else {
            std::fprintf(stderr, "usage: re7mp_cli --data-dir <dir> (--loopback | --peer <host:port>) [--listen <port>] [--name <name>] [--tcp-host | --tcp-join] [--bot-stationary | --bot-follow] [--save-dir <dir>]\n");
            return 2;
        }
    }
    if (cfg.transport == re7mp::Transport::TcpHost && !cfg.peer_host.empty()) cfg.ip_allow = {cfg.peer_host};  // (13.9996)
    if (cfg.data_dir.empty()) {
        std::fprintf(stderr, "--data-dir is required\n");
        return 2;
    }
    std::signal(SIGINT, on_signal);
    std::signal(SIGTERM, on_signal);

    re7mp::Engine engine;
    std::string err;
    if (!engine.start(cfg, err)) {
        std::fprintf(stderr, "error: %s\n", err.c_str());
        return 1;
    }
    while (g_run && engine.running()) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        for (const auto& line : engine.drain_log()) std::printf("%s\n", line.c_str());
        const auto s = engine.status();
        std::printf("hooked=%d peer=%d sent=%llu recv=%llu local=(%.2f,%.2f,%.2f) remote=(%.2f,%.2f,%.2f)\n", s.game_hooked,
                    s.peer_active, static_cast<unsigned long long>(s.sent), static_cast<unsigned long long>(s.received),
                    s.lx, s.ly, s.lz, s.rx, s.ry, s.rz);
        std::fflush(stdout);
    }
    engine.stop();
    for (const auto& line : engine.drain_log()) std::printf("%s\n", line.c_str());
    return 0;
}
