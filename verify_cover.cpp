// Independent strict verifier for C(v,k,t) and C(v,k,t,m) covering designs.
// Zero shared code with solvers. Aligns with coveringrepository.com / WSV 2.0.8 1-based .txt format.
// Usage: verify_cover <file> <v> <k> <t> [m] [--expect-b B] [--zero-based]

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#if defined(__cplusplus) && __cplusplus >= 202002L
#include <bit>
static inline int popcnt64(uint64_t x) { return std::popcount(x); }
static inline int ctz64(uint64_t x) { return std::countr_zero(x); }
#else
static inline int popcnt64(uint64_t x) { return __builtin_popcountll(x); }
static inline int ctz64(uint64_t x) { return __builtin_ctzll(x); }
#endif

struct Mask128 {
    uint64_t lo = 0;
    uint64_t hi = 0;
    inline void set_bit(int p) {
        if (p < 64) lo |= (1ULL << p);
        else hi |= (1ULL << (p - 64));
    }
    inline int intersect_popcnt(const Mask128& o) const {
        return popcnt64(lo & o.lo) + popcnt64(hi & o.hi);
    }
};

static uint64_t comb_u64(int n, int r) {
    if (r < 0 || r > n) return 0;
    if (r == 0 || r == n) return 1;
    if (r > n - r) r = n - r;
    uint64_t res = 1;
    for (int i = 1; i <= r; ++i) {
        res = res * (uint64_t)(n - r + i) / (uint64_t)i;
    }
    return res;
}

static bool parse_file(
    const std::string& path,
    int v,
    int k,
    bool zero_based,
    std::vector<std::vector<int>>& blocks,
    std::string& err
) {
    std::ifstream in(path);
    if (!in) {
        err = "Cannot open file: " + path;
        return false;
    }
    std::set<std::vector<int>> seen;
    std::string line;
    int line_no = 0;
    while (std::getline(in, line)) {
        ++line_no;
        // Strip UTF-8 BOM on line 1
        if (line_no == 1 && line.size() >= 3 &&
            (unsigned char)line[0] == 0xEF &&
            (unsigned char)line[1] == 0xBB &&
            (unsigned char)line[2] == 0xBF) {
            line.erase(0, 3);
        }
        // Trim leading whitespace
        size_t pos = line.find_first_not_of(" \t\r\n");
        if (pos == std::string::npos) continue;
        if (line[pos] == '#' || (pos + 1 < line.size() && line[pos] == '/' && line[pos + 1] == '/')) {
            continue;
        }
        // Replace commas/tabs/semicolons with spaces
        for (char& ch : line) {
            if (ch == ',' || ch == ';' || ch == '\t') ch = ' ';
        }
        std::istringstream iss(line);
        std::vector<int> blk;
        std::string tok;
        while (iss >> tok) {
            char* endp = nullptr;
            long val = std::strtol(tok.c_str(), &endp, 10);
            if (endp == tok.c_str() || *endp != '\0') {
                std::ostringstream os;
                os << "Line " << line_no << ": invalid integer token '" << tok << "'";
                err = os.str();
                return false;
            }
            int x = zero_based ? (int)val : (int)(val - 1);
            if (x < 0 || x >= v) {
                std::ostringstream os;
                os << "Line " << line_no << ": element " << val << " out of range ["
                   << (zero_based ? 0 : 1) << ", " << (zero_based ? v - 1 : v) << "]";
                err = os.str();
                return false;
            }
            blk.push_back(x);
        }
        if ((int)blk.size() != k) {
            std::ostringstream os;
            os << "Line " << line_no << ": expected " << k << " elements, got " << blk.size();
            err = os.str();
            return false;
        }
        std::sort(blk.begin(), blk.end());
        for (int i = 1; i < k; ++i) {
            if (blk[i] == blk[i - 1]) {
                std::ostringstream os;
                os << "Line " << line_no << ": duplicate element " << (blk[i] + (zero_based ? 0 : 1));
                err = os.str();
                return false;
            }
        }
        if (!seen.insert(blk).second) {
            std::ostringstream os;
            os << "Line " << line_no << ": duplicate block detected";
            err = os.str();
            return false;
        }
        blocks.push_back(std::move(blk));
    }
    return true;
}

static int verify_plain_vkt(const std::vector<std::vector<int>>& blocks, int v, int k, int t, bool zero_based) {
    uint64_t nt = comb_u64(v, t);
    std::vector<std::vector<uint64_t>> C(v + 1, std::vector<uint64_t>(t + 1, 0));
    for (int n = 0; n <= v; ++n) {
        C[n][0] = 1;
        for (int r = 1; r <= t && r <= n; ++r) {
            C[n][r] = C[n - 1][r - 1] + C[n - 1][r];
        }
    }
    std::vector<uint8_t> covered((size_t)nt, 0);
    std::vector<int> idx(t);
    for (const auto& blk : blocks) {
        for (int i = 0; i < t; ++i) idx[i] = i;
        while (true) {
            uint64_t rank = 0;
            for (int i = 0; i < t; ++i) {
                rank += C[blk[idx[i]]][i + 1];
            }
            covered[(size_t)rank] = 1;
            int p = t - 1;
            while (p >= 0 && idx[p] == k - t + p) --p;
            if (p < 0) break;
            ++idx[p];
            for (int j = p + 1; j < t; ++j) idx[j] = idx[j - 1] + 1;
        }
    }

    uint64_t uncov = 0;
    std::vector<std::vector<int>> examples;
    // Enumerate all t-subsets in colex order to collect exact uncovered examples if any
    std::vector<int> sub(t);
    for (int i = 0; i < t; ++i) sub[i] = i;
    while (true) {
        uint64_t rank = 0;
        for (int i = 0; i < t; ++i) rank += C[sub[i]][i + 1];
        if (!covered[(size_t)rank]) {
            ++uncov;
            if (examples.size() < 5) examples.push_back(sub);
        }
        int p = t - 1;
        while (p >= 0 && sub[p] == v - t + p) --p;
        if (p < 0) break;
        ++sub[p];
        for (int j = p + 1; j < t; ++j) sub[j] = sub[j - 1] + 1;
    }

    if (uncov > 0) {
        std::cerr << "INVALID C(" << v << "," << k << "," << t << ") b=" << blocks.size()
                  << " uncovered=" << uncov << " / " << nt << "\n";
        for (const auto& ex : examples) {
            std::cerr << "  uncovered example:";
            for (int x : ex) std::cerr << " " << (x + (zero_based ? 0 : 1));
            std::cerr << "\n";
        }
        return 1;
    }
    std::cout << "VALID C(" << v << "," << k << "," << t << ") b=" << blocks.size()
              << " uncovered=0 / " << nt << " (100.000000%)";
    return 0;
}

static int verify_lottery_vktm(const std::vector<std::vector<int>>& blocks, int v, int k, int t, int m, bool zero_based) {
    uint64_t nm = comb_u64(v, m);
    uint64_t uncov = 0;
    std::vector<std::vector<int>> examples;

    if (v <= 64) {
        std::vector<uint64_t> bmasks;
        bmasks.reserve(blocks.size());
        for (const auto& blk : blocks) {
            uint64_t bm = 0;
            for (int x : blk) bm |= (1ULL << x);
            bmasks.push_back(bm);
        }
        const uint64_t* bm_ptr = bmasks.data();
        const size_t nb = bmasks.size();

        // Gosper's hack over all m-subsets of {0..v-1}
        uint64_t limit = (v == 64) ? ~0ULL : ((1ULL << v) - 1ULL);
        uint64_t cur = (m == 64) ? ~0ULL : ((1ULL << m) - 1ULL);
        uint64_t checked = 0;
        while (checked < nm) {
            bool ok = false;
            for (size_t i = 0; i < nb; ++i) {
                if (popcnt64(bm_ptr[i] & cur) >= t) {
                    ok = true;
                    break;
                }
            }
            if (!ok) {
                ++uncov;
                if (examples.size() < 5) {
                    std::vector<int> ex;
                    uint64_t tmp = cur;
                    while (tmp) {
                        int b = ctz64(tmp);
                        ex.push_back(b);
                        tmp &= tmp - 1;
                    }
                    examples.push_back(std::move(ex));
                }
            }
            ++checked;
            if (checked == nm) break;
            uint64_t c = cur & (~cur + 1ULL);
            uint64_t r = cur + c;
            cur = (((r ^ cur) >> 2) / c) | r;
            if (cur > limit) break;
        }
        if (checked != nm) {
            std::cerr << "INTERNAL ERROR: checked=" << checked << " != C(v,m)=" << nm << "\n";
            return 2;
        }
    } else if (v <= 128) {
        std::vector<Mask128> bmasks(blocks.size());
        for (size_t i = 0; i < blocks.size(); ++i) {
            for (int x : blocks[i]) bmasks[i].set_bit(x);
        }
        std::vector<int> sub(m);
        for (int i = 0; i < m; ++i) sub[i] = i;
        while (true) {
            Mask128 mm;
            for (int x : sub) mm.set_bit(x);
            bool ok = false;
            for (const auto& bm : bmasks) {
                if (bm.intersect_popcnt(mm) >= t) {
                    ok = true;
                    break;
                }
            }
            if (!ok) {
                ++uncov;
                if (examples.size() < 5) examples.push_back(sub);
            }
            int p = m - 1;
            while (p >= 0 && sub[p] == v - m + p) --p;
            if (p < 0) break;
            ++sub[p];
            for (int j = p + 1; j < m; ++j) sub[j] = sub[j - 1] + 1;
        }
    } else {
        std::cerr << "Error: v > 128 not supported.\n";
        return 2;
    }

    if (uncov > 0) {
        std::cerr << "INVALID C(" << v << "," << k << "," << t << "," << m << ") b=" << blocks.size()
                  << " uncovered=" << uncov << " / " << nm << "\n";
        for (const auto& ex : examples) {
            std::cerr << "  uncovered example:";
            for (int x : ex) std::cerr << " " << (x + (zero_based ? 0 : 1));
            std::cerr << "\n";
        }
        return 1;
    }
    std::cout << "VALID C(" << v << "," << k << "," << t << "," << m << ") b=" << blocks.size()
              << " uncovered=0 / " << nm << " (100.000000%)";
    return 0;
}

int main(int argc, char** argv) {
    if (argc < 5) {
        std::cerr << "Usage: verify_cover <file> <v> <k> <t> [m] [--expect-b B] [--zero-based]\n";
        return 2;
    }
    std::string path = argv[1];
    int v = std::atoi(argv[2]);
    int k = std::atoi(argv[3]);
    int t = std::atoi(argv[4]);
    int m = t;
    int expect_b = -1;
    bool zero_based = false;

    int argi = 5;
    if (argi < argc && argv[argi][0] != '-') {
        m = std::atoi(argv[argi]);
        ++argi;
    }
    while (argi < argc) {
        std::string a = argv[argi++];
        if (a == "--expect-b" && argi < argc) {
            expect_b = std::atoi(argv[argi++]);
        } else if (a == "--zero-based") {
            zero_based = true;
        } else {
            std::cerr << "Unknown argument: " << a << "\n";
            return 2;
        }
    }

    if (v <= 0 || k <= 0 || t <= 0 || m <= 0 || k > v || m > v || t > k || t > m) {
        std::cerr << "Invalid parameters: v=" << v << " k=" << k << " t=" << t << " m=" << m << "\n";
        return 2;
    }

    auto t0 = std::chrono::steady_clock::now();
    std::vector<std::vector<int>> blocks;
    std::string err;
    if (!parse_file(path, v, k, zero_based, blocks, err)) {
        std::cerr << "FORMAT ERROR: " << err << "\n";
        return 1;
    }
    if (expect_b >= 0 && (int)blocks.size() != expect_b) {
        std::cerr << "BLOCK COUNT MISMATCH: expected " << expect_b << ", got " << blocks.size() << "\n";
        return 1;
    }
    if (blocks.empty()) {
        std::cerr << "FORMAT ERROR: empty block list\n";
        return 1;
    }

    int rc = (m == t)
        ? verify_plain_vkt(blocks, v, k, t, zero_based)
        : verify_lottery_vktm(blocks, v, k, t, m, zero_based);

    auto t1 = std::chrono::steady_clock::now();
    double sec = std::chrono::duration<double>(t1 - t0).count();
    if (rc == 0) {
        std::printf(" time=%.3fs\n", sec);
    }
    return rc;
}
