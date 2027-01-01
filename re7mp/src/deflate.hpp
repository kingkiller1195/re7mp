#pragma once
// (13.197) DEFLATE, the writing half (zip_extract has the reading half): bug reports grow, and a log shrinks to about a tenth. One file without a library, like the reader. Blocks with their own Huffman codes over
// matches found by a hash of 4 bytes; made for text logs, quick rather than smallest. Portable, tested against our own reader.
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <functional>
#include <queue>
#include <string>
#include <utility>
#include <vector>

namespace re7mp {
namespace deflate_detail {

struct BitOut {
    std::string& out;
    uint64_t buf = 0;
    int cnt = 0;
    void put(uint32_t v, int n) {
        buf |= static_cast<uint64_t>(v) << cnt;
        cnt += n;
        while (cnt >= 8) { out.push_back(static_cast<char>(buf & 0xFF)); buf >>= 8; cnt -= 8; }
    }
    void end() { if (cnt > 0) out.push_back(static_cast<char>(buf & 0xFF)); buf = 0; cnt = 0; }
};

// Code lengths of at most `limit` bits for these counts. At least two symbols get a code: a reader may refuse a code with a hole in it.
inline std::vector<uint8_t> code_lengths(std::vector<uint32_t> freq, int limit) {
    const int n = static_cast<int>(freq.size());
    int used = 0;
    for (uint32_t f : freq) used += f != 0;
    for (int i = 0; i < n && used < 2; ++i) if (!freq[i]) { freq[i] = 1; ++used; }
    for (;;) {
        std::vector<int> parent(static_cast<size_t>(n) * 2, -1);
        using Node = std::pair<uint64_t, int>;
        std::priority_queue<Node, std::vector<Node>, std::greater<Node>> q;
        for (int i = 0; i < n; ++i) if (freq[i]) q.push({freq[i], i});
        int next = n;
        while (q.size() > 1) {
            const Node a = q.top(); q.pop();
            const Node b = q.top(); q.pop();
            parent[a.second] = parent[b.second] = next;
            q.push({a.first + b.first, next++});
        }
        std::vector<uint8_t> len(n, 0);
        int most = 0;
        for (int i = 0; i < n; ++i) {
            if (!freq[i]) continue;
            int d = 0;
            for (int p = parent[i]; p >= 0; p = parent[p]) ++d;
            len[i] = static_cast<uint8_t>(std::min(d, 255));
            most = std::max(most, d);
        }
        if (most <= limit) return len;
        for (auto& f : freq) if (f) f = (f >> 2) + 1;  // (flatter, and again)
    }
}

inline std::vector<uint16_t> codes_for(const std::vector<uint8_t>& len) {  // (the bits turned round: they are written from the low end)
    uint32_t count[16] = {}, next[16] = {};
    for (uint8_t l : len) if (l) ++count[l];
    uint32_t code = 0;
    for (int b = 1; b < 16; ++b) { code = (code + count[b - 1]) << 1; next[b] = code; }
    std::vector<uint16_t> out(len.size(), 0);
    for (size_t i = 0; i < len.size(); ++i) {
        uint32_t c = len[i] ? next[len[i]]++ : 0, r = 0;
        for (int b = 0; b < len[i]; ++b) { r = (r << 1) | (c & 1); c >>= 1; }
        out[i] = static_cast<uint16_t>(r);
    }
    return out;
}

constexpr uint16_t kLenBase[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
constexpr uint8_t kLenBits[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
constexpr uint16_t kDistBase[30] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
constexpr uint8_t kDistBits[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
inline int slot_of(const uint16_t* base, int n, int v) { return static_cast<int>(std::upper_bound(base, base + n, static_cast<uint16_t>(v)) - base) - 1; }

struct Token { uint16_t len, v; };  // len 0: v is a byte; else a match of len, v back (1 to 32768, so 32768 fits)

inline void write_block(BitOut& o, const std::vector<Token>& t, bool last) {
    std::vector<uint32_t> lf(286, 0), df(30, 0);
    for (const Token& k : t) {
        if (!k.len) ++lf[k.v];
        else { ++lf[257 + slot_of(kLenBase, 29, k.len)]; ++df[slot_of(kDistBase, 30, k.v)]; }
    }
    lf[256] = 1;
    const auto ll = code_lengths(lf, 15), dl = code_lengths(df, 15);
    const auto lc = codes_for(ll), dc = codes_for(dl);
    int nl = 286, nd = 30;
    while (nl > 257 && !ll[nl - 1]) --nl;
    while (nd > 1 && !dl[nd - 1]) --nd;
    std::vector<uint8_t> all(ll.begin(), ll.begin() + nl);
    all.insert(all.end(), dl.begin(), dl.begin() + nd);
    std::vector<std::pair<uint8_t, uint8_t>> runs;  // code, extra
    for (size_t i = 0; i < all.size();) {
        size_t r = 1;
        while (i + r < all.size() && all[i + r] == all[i]) ++r;
        i += r;
        const uint8_t v = all[i - 1];
        if (v) { runs.push_back({v, 0}); --r; }
        while (r >= 3) {
            const size_t most = v ? 6 : 138, k = std::min(r, most);
            if (v) runs.push_back({uint8_t(16), static_cast<uint8_t>(k - 3)});
            else if (k <= 10) runs.push_back({uint8_t(17), static_cast<uint8_t>(k - 3)});
            else runs.push_back({uint8_t(18), static_cast<uint8_t>(k - 11)});
            r -= k;
        }
        while (r--) runs.push_back({v, 0});
    }
    std::vector<uint32_t> cf(19, 0);
    for (const auto& r : runs) ++cf[r.first];
    const auto cl = code_lengths(cf, 7);
    const auto cc = codes_for(cl);
    static const uint8_t order[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
    int nc = 19;
    while (nc > 4 && !cl[order[nc - 1]]) --nc;
    o.put(last ? 1 : 0, 1);
    o.put(2, 2);
    o.put(static_cast<uint32_t>(nl - 257), 5);
    o.put(static_cast<uint32_t>(nd - 1), 5);
    o.put(static_cast<uint32_t>(nc - 4), 4);
    for (int i = 0; i < nc; ++i) o.put(cl[order[i]], 3);
    for (const auto& r : runs) {
        o.put(cc[r.first], cl[r.first]);
        if (r.first >= 16) o.put(r.second, r.first == 16 ? 2 : r.first == 17 ? 3 : 7);
    }
    for (const Token& k : t) {
        if (!k.len) { o.put(lc[k.v], ll[k.v]); continue; }
        const int a = slot_of(kLenBase, 29, k.len), b = slot_of(kDistBase, 30, k.v);
        o.put(lc[257 + a], ll[257 + a]);
        o.put(static_cast<uint32_t>(k.len - kLenBase[a]), kLenBits[a]);
        o.put(dc[b], dl[b]);
        o.put(static_cast<uint32_t>(k.v - kDistBase[b]), kDistBits[b]);
    }
    o.put(lc[256], ll[256]);
}

}  // namespace deflate_detail

inline std::string deflate_raw(const std::string& in) {
    using namespace deflate_detail;
    constexpr int kTries = 16;
    const auto* p = reinterpret_cast<const uint8_t*>(in.data());
    const size_t n = in.size();
    std::string out;
    out.reserve(n / 6 + 64);
    BitOut o{out};
    std::vector<int64_t> head(1u << 15, -1), prev(1u << 15, -1);
    const auto hash = [&](size_t i) { uint32_t v; std::memcpy(&v, p + i, 4); return (v * 2654435761u) >> 17; };
    const auto add = [&](size_t i) { if (i + 4 <= n) { const uint32_t h = hash(i); prev[i & 32767] = head[h]; head[h] = static_cast<int64_t>(i); } };
    std::vector<Token> t;
    t.reserve(32768);
    for (size_t i = 0; i < n;) {
        size_t best = 0, back = 0;
        if (i + 4 <= n) {
            const size_t room = std::min<size_t>(258, n - i);
            int64_t c = head[hash(i)];
            for (int k = 0; k < kTries && c >= 0 && i - static_cast<size_t>(c) <= 32768; ++k) {
                const uint8_t* q = p + c;
                if (!best || q[best] == p[i + best]) {
                    size_t l = 0;
                    while (l < room && q[l] == p[i + l]) ++l;
                    if (l > best) { best = l; back = i - static_cast<size_t>(c); if (l == room) break; }
                }
                const int64_t before = prev[c & 32767];
                if (before >= c) break;  // (an entry written over since)
                c = before;
            }
        }
        if (best >= 4) {
            t.push_back({static_cast<uint16_t>(best), static_cast<uint16_t>(back)});
            for (size_t e = i + best; i < e; ++i) add(i);
        } else {
            t.push_back({0, p[i]});
            add(i++);
        }
        if (t.size() >= 32768) { write_block(o, t, false); t.clear(); }
    }
    write_block(o, t, true);
    o.end();
    return out;
}

}  // namespace re7mp
