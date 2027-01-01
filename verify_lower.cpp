// Separate check of the certificate for "6 guesses are not enough" in Mastermind with 5 holes and 8 colours.
// Shares no code with the search program. Certificate lines: g1 black white g2 black white size
// Meaning: after first guess g1 and answer (black,white), second guess g2 leaves, for the second answer,
// `size` codes that cannot all be named with 4 more guesses (the winning guess counts).
//   usage: verify_lower cert.txt [i n [log]]   (worker i of n; lines marked ok in log are skipped) ; build: g++ -O3 -march=native -std=c++17 verify_lower.cpp
#ifdef __AVX512BW__
#include <immintrin.h>
#endif
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>
using Code = int; using Set = std::vector<uint16_t>;
constexpr int HOLES = 5, COLOURS = 8, TOTAL = 32768, WIN = 30;   // answer = 6*black + white; all black = 30

static std::array<std::array<uint8_t, HOLES>, TOTAL> peg;
static uint8_t *table;                                            // table[guess*TOTAL + secret]
static inline const uint8_t *answers(Code g) { return table + (size_t)g * TOTAL; }
static void fail(const std::string &why) { fprintf(stderr, "CHECK FAILED: %s\n", why.c_str()); exit(1); }

static void build() {
    for (Code c = 0; c < TOTAL; c++) for (int i = 0; i < HOLES; i++) peg[c][i] = (c >> (3 * (HOLES - 1 - i))) & 7;
    std::vector<std::array<uint8_t, COLOURS>> cnt(TOTAL);
    for (Code c = 0; c < TOTAL; c++) { cnt[c].fill(0); for (int i = 0; i < HOLES; i++) cnt[c][peg[c][i]]++; }
    table = (uint8_t *)malloc((size_t)TOTAL * TOTAL); if (!table) fail("out of memory");
    for (Code g = 0; g < TOTAL; g++) for (Code s = 0; s < TOTAL; s++) {
        int black = 0, both = 0;
        for (int i = 0; i < HOLES; i++) black += peg[g][i] == peg[s][i];
        for (int k = 0; k < COLOURS; k++) both += std::min(cnt[g][k], cnt[s][k]);
        table[(size_t)g * TOTAL + s] = 6 * black + (both - black);
    }
}

// Symmetries (reorder holes, rename colours) that leave every guess in `fixed` unchanged, as tables on codes.
// A generating set is enough: orbits are computed by closure.
static std::vector<std::vector<uint16_t>> symmetries(const std::vector<Code> &fixed) {
    std::vector<std::vector<uint16_t>> out;
    std::set<int> used; for (Code g : fixed) for (int i = 0; i < HOLES; i++) used.insert(peg[g][i]);
    std::vector<int> spare; for (int k = 0; k < COLOURS; k++) if (!used.count(k)) spare.push_back(k);
    auto add = [&](const std::array<int, HOLES> &pos, const std::array<int, COLOURS> &col) {
        std::vector<uint16_t> t(TOTAL);
        for (Code c = 0; c < TOTAL; c++) { int v = 0; for (int i = 0; i < HOLES; i++) v = v * COLOURS + col[peg[c][pos[i]]]; t[c] = v; }
        for (Code g : fixed) if (t[g] != g) fail("internal: not a symmetry");
        out.push_back(std::move(t));
    };
    std::array<int, HOLES> pos = {0, 1, 2, 3, 4};
    do {
        std::array<int, COLOURS> col; col.fill(-1); bool target[COLOURS] = {false}; bool ok = true;
        for (Code g : fixed) for (int i = 0; i < HOLES && ok; i++) {
            int from = peg[g][pos[i]], to = peg[g][i];
            if (col[from] < 0 && !target[to]) { col[from] = to; target[to] = true; } else ok = col[from] == to;
        }
        if (!ok) continue;
        for (int k : spare) col[k] = k;
        add(pos, col);
    } while (std::next_permutation(pos.begin(), pos.end()));
    std::array<int, HOLES> id = {0, 1, 2, 3, 4};                  // swaps of two unused colours
    for (size_t j = 1; j < spare.size(); j++) {
        std::array<int, COLOURS> col; for (int k = 0; k < COLOURS; k++) col[k] = k;
        std::swap(col[spare[0]], col[spare[j]]); add(id, col);
    }
    return out;
}
static void markOrbit(Code g, const std::vector<std::vector<uint16_t>> &sym, std::vector<char> &seen) {
    std::vector<Code> todo = {g}; seen[g] = 1;
    while (!todo.empty()) { Code x = todo.back(); todo.pop_back(); for (auto &t : sym) if (!seen[t[x]]) { seen[t[x]] = 1; todo.push_back(t[x]); } }
}

static const size_t LIMIT[5] = {0, 1, 21, 421, 8421};             // most codes nameable with d guesses (20 non-winning answers)
static std::unordered_map<std::string, bool> memo2;
static bool solvable(const Set &s, int d, const std::vector<Code> &history);

static bool tryGuess(const Set &s, int d, Code g, const std::vector<Code> &history) {
    int count[31] = {0}; const uint8_t *a = answers(g); const size_t most = LIMIT[d - 1];
    for (uint16_t c : s) { int r = a[c]; if (r != WIN && (size_t)++count[r] > most) return false; }
    std::array<Set, 31> part; for (uint16_t c : s) if (a[c] != WIN) part[a[c]].push_back(c);
    std::vector<int> order; for (int r = 0; r < 31; r++) if (part[r].size() > 1 && d - 1 >= 2) { if (d - 1 > 2 || part[r].size() > 2) order.push_back(r); }
    std::sort(order.begin(), order.end(), [&](int x, int y) { return part[x].size() > part[y].size(); });
    std::vector<Code> next = history; next.push_back(g);
    for (int r : order) if (!solvable(part[r], d - 1, next)) return false;
    return true;
}
// Can every code of s be named with at most d guesses?  Exhaustive over all guesses.
static bool solvable(const Set &s, int d, const std::vector<Code> &history);

// For three guesses left: the guesses after which no non-winning answer keeps more than 21 codes, best first.
// Every other guess fails in tryGuess anyway. Works through 64 guesses at a time, reading the table row of
// each code in s (black/white answers are the same whichever of the two is called the guess).
#ifdef __AVX512BW__
static std::vector<Code> usable(const Set &s) {
    std::vector<std::pair<int, Code>> found;
    __m512i value[19]; int n = 0;
    for (int black = 0; black <= HOLES; black++) for (int white = 0; black + white <= HOLES; white++)
        if (6 * black + white != WIN && !(black == HOLES - 1 && white == 1)) value[n++] = _mm512_set1_epi8(6 * black + white);
    if (n != 19) fail("internal: answer list");
    const __m512i limit = _mm512_set1_epi8((char)LIMIT[2]), one = _mm512_set1_epi8(1);
    for (Code base = 0; base < TOTAL; base += 64) {
        __m512i count[19]; for (int a = 0; a < 19; a++) count[a] = _mm512_setzero_si512();
        __mmask64 over = 0;
        for (size_t i = 0; i < s.size() && ~over; ) {
            size_t end = std::min(s.size(), i + 32);
            for (; i < end; i++) {
                __m512i row = _mm512_loadu_si512(answers(s[i]) + base);
                for (int a = 0; a < 19; a++) count[a] = _mm512_mask_adds_epu8(count[a], _mm512_cmpeq_epi8_mask(row, value[a]), count[a], one);
            }
            for (int a = 0; a < 19; a++) over |= _mm512_cmpgt_epu8_mask(count[a], limit);
        }
        if (!~over) continue;
        __m512i most = count[0]; for (int a = 1; a < 19; a++) most = _mm512_max_epu8(most, count[a]);
        uint8_t m[64]; _mm512_storeu_si512(m, most);
        for (int j = 0; j < 64; j++) if (!(over >> j & 1)) found.push_back({m[j], base + j});
    }
    std::sort(found.begin(), found.end());
    std::vector<Code> out; for (auto &f : found) out.push_back(f.second);
    return out;
}
#else
static std::vector<Code> usable(const Set &s) {                 // portable version, about ten times slower
    std::vector<std::pair<int, Code>> found;
    for (Code base = 0; base < TOTAL; base += 64) {
        uint8_t count[64][32] = {{0}}; uint8_t most[64] = {0}; int alive = 64;
        for (size_t i = 0; i < s.size() && alive; i++) {
            const uint8_t *row = answers(s[i]) + base;
            for (int j = 0; j < 64; j++) {
                int r = row[j];
                if (r == WIN || most[j] > LIMIT[2]) continue;
                uint8_t c = ++count[j][r];
                if (c > most[j]) { most[j] = c; if (c > LIMIT[2]) alive--; }
            }
        }
        for (int j = 0; j < 64; j++) if (most[j] <= LIMIT[2]) found.push_back({most[j], base + j});
    }
    std::sort(found.begin(), found.end());
    std::vector<Code> out; for (auto &f : found) out.push_back(f.second);
    return out;
}
#endif

static bool solvable(const Set &s, int d, const std::vector<Code> &history) {
    if (s.size() <= 1) return d >= (int)s.size();
    if (d <= 1) return false;
    if (s.size() == 2) return true;
    if (s.size() > LIMIT[d]) return false;
    std::string key;
    if (d <= 3) { key.assign((const char *)s.data(), s.size() * 2); key.push_back(d); auto it = memo2.find(key); if (it != memo2.end()) return it->second; }
    bool found = false;
    if (d == 4) {   // one guess per class of symmetric guesses
        auto sym = symmetries(history); std::vector<char> seen(TOTAL, 0);
        for (Code g = 0; g < TOTAL && !found; g++) if (!seen[g]) { markOrbit(g, sym, seen); found = tryGuess(s, d, g, history); }
    } else if (d == 3) {
        for (Code g : usable(s)) if ((found = tryGuess(s, d, g, history))) break;
    } else {
        for (Code g = 0; g < TOTAL && !found; g++) found = tryGuess(s, d, g, history);
    }
    if (d <= 3) { if (memo2.size() > 200000) memo2.clear(); memo2[key] = found; }
    return found;
}

static Code parse(const std::string &s) { if (s.size() != HOLES) fail("bad code " + s); int v = 0; for (char ch : s) { if (ch < '0' || ch > '7') fail("bad code " + s); v = v * 8 + ch - '0'; } return v; }
struct Line { Code g1; int b1, w1; Code g2; int b2, w2; size_t size; };

static long number(const char *s) {                                // a plain non-negative integer or nothing
    if (!*s || strlen(s) > 9 || strspn(s, "0123456789") != strlen(s)) fail(std::string("not a number: ") + s);
    return atol(s);
}
// Names the certificate a log belongs to (FNV-1a over the parsed lines, so line endings do not matter).
static std::string header(const std::vector<Line> &lines) {
    uint64_t h = 1469598103934665603ULL;
    for (auto &x : lines) for (uint64_t v : {(uint64_t)x.g1, (uint64_t)x.b1, (uint64_t)x.w1, (uint64_t)x.g2, (uint64_t)x.b2, (uint64_t)x.w2, (uint64_t)x.size})
        h = (h ^ v) * 1099511628211ULL;
    char out[80]; snprintf(out, sizeof out, "certificate %016llx lines %llu", (unsigned long long)h, (unsigned long long)lines.size());
    return out;
}
// Lines an earlier run on the SAME certificate confirmed. They are taken on trust from the log and not rechecked.
static std::set<size_t> readLog(const char *name, const std::string &head, size_t total) {
    std::ifstream log(name); if (!log) fail("cannot open the log");
    std::set<size_t> old; bool named = false; std::string w;
    while (std::getline(log, w)) {
        if (log.eof()) break;                                      // last line has no newline: cut off, ignore it
        if (!w.empty() && w.back() == '\r') w.pop_back();
        unsigned long long n = 0; int end = 0;
        if (w.compare(0, 12, "certificate ") == 0) { if (w != head) fail("the log belongs to another certificate"); named = true; }
        else if (sscanf(w.c_str(), "ok %llu%n", &n, &end) == 1 && (size_t)end == w.size()) {
            if (!named) fail("the log does not say which certificate it belongs to");
            if (n < 1 || n > total) fail("the log names a line that does not exist");
            old.insert(n - 1);
        }
    }
    return old;
}

int main(int argc, char **argv) {
    if (argc != 2 && argc != 4 && argc != 5) fail("usage: verify_lower cert.txt [i n [log-of-confirmed-lines]]");
    long me = argc >= 4 ? number(argv[2]) : 0, of = argc >= 4 ? number(argv[3]) : 1;
    if (of < 1 || me >= of) fail("worker number i must be from 0 to n-1");
    std::ifstream in(argv[1]); if (!in) fail("cannot open certificate");
    std::vector<Line> lines; std::string row;
    while (std::getline(in, row)) {                                // every line must have exactly the seven fields
        char a[16], c[16]; Line l; int end = 0; unsigned long long size = 0;
        if (!row.empty() && row.back() == '\r') row.pop_back();
        if (row.empty()) continue;
        if (sscanf(row.c_str(), "%15s %d %d %15s %d %d %llu%n", a, &l.b1, &l.w1, c, &l.b2, &l.w2, &size, &end) != 7 || (size_t)end != row.size())
            fail("unreadable line in the certificate: " + row);
        auto answer = [](int k, int w) { return k >= 0 && w >= 0 && k <= HOLES && w <= HOLES - k && !(k == HOLES - 1 && w == 1) && k != HOLES; };
        if (!answer(l.b1, l.w1) || !answer(l.b2, l.w2)) fail("impossible or winning answer in the certificate: " + row);
        l.g1 = parse(a); l.g2 = parse(c); l.size = size; lines.push_back(l);
    }
    if (lines.empty() || (size_t)of > lines.size()) fail("empty certificate, or more workers than lines");
    build();
    // 1. every possible first guess is a renaming of one in the certificate, and one answer is fixed per first guess
    std::map<Code, std::pair<int, int>> firsts;
    for (auto &x : lines) { auto it = firsts.emplace(x.g1, std::make_pair(x.b1, x.w1)).first; if (it->second != std::make_pair(x.b1, x.w1)) fail("two answers for one first guess"); }
    std::vector<char> covered(TOTAL, 0); auto all = symmetries({});
    // whole group: all hole orders and all colour swaps generate it
    for (auto &f : firsts) markOrbit(f.first, all, covered);
    for (Code g = 0; g < TOTAL; g++) if (!covered[g]) fail("a first guess is not covered");
    // 2. for each first guess every second guess is covered
    for (auto &f : firsts) {
        auto sym = symmetries({f.first}); std::vector<char> seen(TOTAL, 0);
        for (auto &x : lines) if (x.g1 == f.first) markOrbit(x.g2, sym, seen);
        for (Code g = 0; g < TOTAL; g++) if (!seen[g]) fail("a second guess is not covered");
    }
    if (me == 0) printf("coverage of first and second guesses: ok (%zu first guesses, %zu lines)\n", firsts.size(), lines.size());
    // 3. each line: that part really needs more than 4 further guesses
    const std::string head = header(lines);
    std::set<size_t> old; if (argc == 5) old = readLog(argv[4], head, lines.size());
    printf("%s\n", head.c_str()); fflush(stdout);
    size_t done = 0, trusted = 0;
    for (size_t i = me; i < lines.size(); i += of) {
        if (old.count(i)) { done++; trusted++; continue; }
        const Line &x = lines[i]; Set part;
        for (Code s = 0; s < TOTAL; s++) if (answers(x.g1)[s] == 6 * x.b1 + x.w1 && answers(x.g2)[s] == 6 * x.b2 + x.w2) part.push_back(s);
        if (part.size() != x.size || 6 * x.b2 + x.w2 == WIN) fail("line " + std::to_string(i + 1) + ": wrong size");
        if (solvable(part, 4, {x.g1, x.g2})) fail("line " + std::to_string(i + 1) + ": this part CAN be solved in 4");
        done++; printf("ok %zu\n", i + 1); fflush(stdout);
    }
    printf("worker %ld: all %llu of its lines confirmed (%llu of them taken from the log, not rechecked)\n", me, (unsigned long long)done, (unsigned long long)trusted);
}
