#pragma once
// Triad closure: a sound preprocessing pass for 3-CNF instances.
//
// For every triad of distinct variables (a,b,c) there are 8 sign patterns, i.e. 8 possible
// 3-clauses (+-a v +-b v +-c); each forbids exactly one of the 8 assignments of the triple.
// Think of the 8 patterns as the corners of a cube.  A set of forced corners reduces by merging
// corners that differ in one coordinate (one resolution step):
//   1 corner            -> a 3-clause
//   an edge (2 corners)  -> the 2-clause on the other two variables
//   a face (4 corners)   -> a unit literal (that variable is constant)
//   all 8 corners        -> contradiction (instance unsatisfiable)
// A derived 2-clause (b v c) forces both patterns in EVERY triad containing b and c, and a unit
// forces four in every triad containing its variable; the closure applies these everywhere.
//
// Implementation: closure under resolution restricted to resolvents of width <= 3, with
// subsumption.  This contains the per-triad cube merging above and also resolves across
// triads (e.g. (a v b v c) with (~c v a v d) gives (a v b v d)).  Every derived clause is
// implied by the input, so the set of satisfying assignments is unchanged.  It is NOT a
// complete SAT procedure: bounded-width resolution cannot refute every unsatisfiable
// instance, so a search stage is still needed after it.
#include "asi_3sat_discovery.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <deque>
#include <stdexcept>
#include <unordered_map>
#include <vector>

namespace bdecad::agsi {

enum class TriadShape { None, Corner, Edge, Face, Contradiction, Union };

struct TriadClosureResult {
    bool unsat = false;                 // empty clause derived
    std::vector<Clause3CNF> clauses;    // subsumption-free closed clause set (width 1..3, FALSE-padded)
    std::vector<Literal> forced;        // unit literals (variables fixed by the instance)
    size_t input_clauses = 0;           // non-trivial input clauses after dropping constants
    size_t units = 0, binaries = 0, ternaries = 0;
    size_t derived = 0;                 // clauses added by resolution beyond the input
};

class TriadClosure {
public:
    static TriadClosureResult close(const std::vector<Clause3CNF>& in, size_t num_vars) {
        Store s(num_vars);
        TriadClosureResult r;
        for (const auto& c : in) {
            std::vector<int> lits;
            bool taut = false;
            for (const auto& l : c.lits) {
                if (l.var_addr == kConstFalseAddr) { if (l.negated) taut = true; continue; }
                if (l.var_addr == kConstTrueAddr)  { if (!l.negated) taut = true; continue; }
                if (l.var_addr - kFirstVarAddr >= num_vars)
                    throw std::invalid_argument("triad_closure: variable address out of range");
                lits.push_back(static_cast<int>(2 * (l.var_addr - kFirstVarAddr) + (l.negated ? 1 : 0)));
            }
            if (taut) continue;
            ++r.input_clauses;
            if (!s.add(lits)) { /* subsumed duplicate */ }
            if (s.unsat) break;
        }
        const size_t base = s.count_added;
        while (!s.unsat && !s.queue.empty()) {
            const size_t i = s.queue.front(); s.queue.pop_front();
            if (!s.cl[i].alive) continue;
            const Cl ci = s.cl[i];
            for (int a = 0; a < ci.w && !s.unsat; ++a) {
                const int l = ci.lit[a];
                for (size_t jj = 0; jj < s.by_lit[l ^ 1].size() && !s.unsat; ++jj) {
                    const size_t j = s.by_lit[l ^ 1][jj];
                    if (!s.cl[j].alive) continue;
                    const Cl cj = s.cl[j];
                    std::vector<int> res;
                    for (int x = 0; x < ci.w; ++x) if (ci.lit[x] != l) res.push_back(ci.lit[x]);
                    for (int x = 0; x < cj.w; ++x) if (cj.lit[x] != (l ^ 1)) res.push_back(cj.lit[x]);
                    s.add(res);
                }
            }
        }
        r.unsat = s.unsat;
        r.derived = s.count_added > base ? s.count_added - base : 0;
        if (r.unsat) return r;
        for (const auto& c : s.cl) {
            if (!c.alive) continue;
            Clause3CNF out{};
            for (int k = 0; k < 3; ++k) out.lits[k] = Literal{kConstFalseAddr, false};
            std::array<int, 3> v{c.lit[0], c.lit[1], c.lit[2]};
            std::sort(v.begin(), v.begin() + c.w);
            for (int k = 0; k < c.w; ++k) out.lits[k] = Literal{kFirstVarAddr + static_cast<uint64_t>(v[k] / 2), (v[k] & 1) != 0};
            out.confirmed_arity = static_cast<uint8_t>(c.w);
            r.clauses.push_back(out);
            if (c.w == 1) { ++r.units; r.forced.push_back(out.lits[0]); }
            else if (c.w == 2) ++r.binaries; else ++r.ternaries;
        }
        return r;
    }

    // Bit (na<<2 | nb<<1 | nc) is set when the clause (+-a v +-b v +-c) with sign flags n* (1 = negated)
    // is implied by some clause of `cl` that is a subset of it (so a 2-clause or unit fills several corners).
    static uint8_t forced_corners(const std::vector<Clause3CNF>& cl, size_t a, size_t b, size_t c) {
        uint8_t mask = 0;
        const uint64_t va[3] = {kFirstVarAddr + a, kFirstVarAddr + b, kFirstVarAddr + c};
        for (int p = 0; p < 8; ++p) {
            const bool neg[3] = {((p >> 2) & 1) != 0, ((p >> 1) & 1) != 0, (p & 1) != 0};
            for (const auto& k : cl) {
                bool subset = true;
                for (const auto& l : k.lits) {
                    if (l.var_addr == kConstFalseAddr) continue;
                    bool found = false;
                    for (int t = 0; t < 3; ++t) if (l.var_addr == va[t] && l.negated == neg[t]) found = true;
                    if (!found) { subset = false; break; }
                }
                if (subset) { mask |= static_cast<uint8_t>(1u << p); break; }
            }
        }
        return mask;
    }

    static TriadShape classify(uint8_t mask) {
        const int n = __builtin_popcount(mask);
        if (n == 0) return TriadShape::None;
        if (n == 1) return TriadShape::Corner;
        if (n == 8) return TriadShape::Contradiction;
        if (n == 2) {
            int idx[2], t = 0;
            for (int p = 0; p < 8; ++p) if (mask & (1u << p)) idx[t++] = p;
            return __builtin_popcount(idx[0] ^ idx[1]) == 1 ? TriadShape::Edge : TriadShape::Union;
        }
        if (n == 4) {
            for (int bit = 0; bit < 3; ++bit)
                for (int val = 0; val < 2; ++val) {
                    uint8_t face = 0;
                    for (int p = 0; p < 8; ++p) if (((p >> bit) & 1) == val) face |= static_cast<uint8_t>(1u << p);
                    if (face == mask) return TriadShape::Face;
                }
        }
        return TriadShape::Union;
    }

private:
    struct Cl { int lit[3] = {-1, -1, -1}; int w = 0; bool alive = true; };
    struct Store {
        std::vector<Cl> cl;
        std::unordered_map<uint64_t, size_t> index;
        std::vector<std::vector<size_t>> by_lit;
        std::deque<size_t> queue;
        bool unsat = false;
        size_t count_added = 0;
        explicit Store(size_t nv) : by_lit(2 * nv) {}
        static uint64_t key(const std::vector<int>& v) {
            uint64_t k = 0;
            for (int x : v) k = (k << 21) | static_cast<uint64_t>(x + 1);
            return k;   // leading component is nonzero, so keys of different widths cannot collide
        }
        bool add(std::vector<int> v) {
            std::sort(v.begin(), v.end()); v.erase(std::unique(v.begin(), v.end()), v.end());
            for (size_t i = 0; i + 1 < v.size(); ++i) if (v[i] / 2 == v[i + 1] / 2) return false; // tautology
            if (v.size() > 3) return false;
            if (v.empty()) { unsat = true; return true; }
            const size_t n = v.size();
            for (unsigned m = 1; m < (1u << n); ++m) {            // any alive subset (including itself) subsumes
                std::vector<int> sub;
                for (size_t i = 0; i < n; ++i) if (m & (1u << i)) sub.push_back(v[i]);
                auto it = index.find(key(sub));
                if (it != index.end() && cl[it->second].alive) return false;
            }
            Cl c; c.w = static_cast<int>(n); for (size_t i = 0; i < n; ++i) c.lit[i] = v[i];
            const size_t id = cl.size(); cl.push_back(c); index[key(v)] = id; ++count_added;
            // kill proper supersets of the new clause
            size_t best = v[0]; for (int x : v) if (by_lit[x].size() < by_lit[best].size()) best = x;
            for (size_t j : by_lit[best]) {
                if (!cl[j].alive || cl[j].w <= c.w) continue;
                int hit = 0;
                for (int a = 0; a < c.w; ++a) for (int b = 0; b < cl[j].w; ++b) if (cl[j].lit[b] == c.lit[a]) ++hit;
                if (hit == c.w) cl[j].alive = false;
            }
            for (int x : v) by_lit[x].push_back(id);
            queue.push_back(id);
            return true;
        }
    };
};

} // namespace bdecad::agsi
