#pragma once
// (13.103, 28 Dec, the owner: "make sure the report a bug features contains these logs in the future") A CRASH IN WORDS. reframework_crash.dmp is a piece of RE7's memory: names, accounts and folders can be in
// it and cannot be taken out, and reports are posted in public. So the report gets what a developer reads first: the error, the module it happened in, and the module addresses found on that thread's stack.
// Only file names of modules, never their folders. Reads any bytes without trusting them: every offset is checked.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace re7mp {

inline std::string crash_summary(const std::string& d) {
    const auto has = [&](uint64_t at, uint64_t n) { return at <= d.size() && n <= d.size() - at; };
    const auto u32 = [&](uint64_t at) { uint32_t v = 0; if (has(at, 4)) std::memcpy(&v, d.data() + at, 4); return v; };
    const auto u64 = [&](uint64_t at) { uint64_t v = 0; if (has(at, 8)) std::memcpy(&v, d.data() + at, 8); return v; };
    const auto hex = [](uint64_t v) { char b[24]; std::snprintf(b, sizeof(b), "0x%llX", static_cast<unsigned long long>(v)); return std::string(b); };
    if (!has(0, 32) || d.compare(0, 4, "MDMP") != 0) return "This is not a crash dump that can be read.\r\n";
    uint32_t exception = 0, modules = 0, threads = 0;
    const uint32_t streams = u32(8), dir = u32(12);
    for (uint32_t i = 0; i < streams && i < 200; ++i) {
        const uint64_t at = static_cast<uint64_t>(dir) + 12ull * i;
        const uint32_t type = u32(at), rva = u32(at + 8);
        if (type == 6) exception = rva;
        else if (type == 4) modules = rva;
        else if (type == 3) threads = rva;
    }
    struct Module { uint64_t base; uint32_t size; std::string name; };
    std::vector<Module> mods;
    if (modules) for (uint32_t i = 0, n = u32(modules); i < n && i < 2000; ++i) {
        const uint64_t at = static_cast<uint64_t>(modules) + 4 + 108ull * i;
        if (!has(at, 108)) break;
        Module m{u64(at), u32(at + 8), {}};
        const uint64_t name = u32(at + 20);
        for (uint64_t k = 0, len = u32(name); k + 1 < len && k < 1000 && has(name + 4 + k, 2); k += 2) {
            const unsigned c = static_cast<unsigned char>(d[static_cast<size_t>(name + 4 + k)]) | static_cast<unsigned char>(d[static_cast<size_t>(name + 5 + k)]) << 8;
            if (c == '\\' || c == '/') m.name.clear();  // the folder goes
            else m.name += c >= 0x20 && c < 0x7F ? static_cast<char>(c) : '?';
        }
        mods.push_back(std::move(m));
    }
    const auto where = [&](uint64_t a) {
        for (const auto& m : mods) if (a >= m.base && a - m.base < m.size) return m.name + "+" + hex(a - m.base);
        return std::string();
    };
    if (!exception || !has(exception, 168)) return "The crash dump names no error.\r\n";
    const uint32_t thread = u32(exception), code = u32(exception + 8), params = u32(exception + 32);
    const uint64_t addr = u64(exception + 24);
    const std::string at = where(addr);
    std::string out = "Error " + hex(code) + " at " + (at.empty() ? hex(addr) + " (in no module)" : at) + ", thread " + std::to_string(thread) + "\r\n";
    if (code == 0xC0000005u && params >= 2) {
        const uint64_t what = u64(exception + 40);
        out += std::string("It tried to ") + (what == 0 ? "read" : what == 1 ? "write" : "run") + " memory at " + hex(u64(exception + 48)) + "\r\n";
    }
    if (threads) for (uint32_t i = 0, n = u32(threads); i < n && i < 2000; ++i) {
        const uint64_t t = static_cast<uint64_t>(threads) + 4 + 48ull * i;
        if (!has(t, 48)) break;
        if (u32(t) != thread) continue;
        const uint64_t start = u64(t + 24), size = u32(t + 32), rva = u32(t + 36), context = u32(exception + 164);
        const uint64_t rsp = has(context, 0x100) ? u64(context + 0x98) : 0;  // x64 CONTEXT.Rsp
        uint64_t from = rsp > start && rsp - start < size ? rsp - start : 0;
        out += "\r\nModule addresses on its stack, newest first (some are leftovers, not calls):\r\n";
        int shown = 0;
        for (uint64_t k = from & ~7ull; k + 8 <= size && has(rva + k, 8) && shown < 60; k += 8) {
            const std::string w = where(u64(rva + k));
            if (!w.empty()) { out += "  " + w + "\r\n"; ++shown; }
        }
        break;
    }
    return out;
}

}  // namespace re7mp
