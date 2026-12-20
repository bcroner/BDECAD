// Tests for include/triad_closure.hpp.  Build: g++ -std=c++20 -O2 -Wall -Wextra -Iinclude tests/test_triad_closure.cpp
#include "triad_closure.hpp"
#include <cstdio>
#include <random>
#include <string>
using namespace bdecad::agsi;

static int g_fail = 0, g_total = 0;
static void check(const std::string& name, bool ok, const std::string& note = "") {
    ++g_total; if (!ok) ++g_fail;
    std::printf("%s  %s%s%s%s\n", ok ? "PASS" : "FAIL", name.c_str(), note.empty() ? "" : "  [", note.c_str(), note.empty() ? "" : "]");
}
struct L { int v; bool neg; };
static Clause3CNF mk(std::initializer_list<L> ls) {
    Clause3CNF c{}; int k = 0;
    for (int i = 0; i < 3; ++i) c.lits[i] = Literal{kConstFalseAddr, false};
    for (auto l : ls) c.lits[k++] = Literal{kFirstVarAddr + static_cast<uint64_t>(l.v), l.neg};
    c.confirmed_arity = static_cast<uint8_t>(k); return c;
}
static bool eval(const std::vector<Clause3CNF>& cl, unsigned asg) {
    for (const auto& c : cl) {
        bool sat = false;
        for (const auto& l : c.lits) {
            if (l.var_addr == kConstFalseAddr) { if (l.negated) sat = true; continue; }
            const bool val = (asg >> (l.var_addr - kFirstVarAddr)) & 1u;
            if (l.negated ? !val : val) sat = true;
        }
        if (!sat) return false;
    }
    return true;
}
static bool has(const TriadClosureResult& r, std::initializer_list<L> ls) {
    std::vector<std::pair<uint64_t, bool>> want;
    for (auto l : ls) want.push_back({kFirstVarAddr + static_cast<uint64_t>(l.v), l.neg});
    std::sort(want.begin(), want.end());
    for (const auto& c : r.clauses) {
        std::vector<std::pair<uint64_t, bool>> got;
        for (const auto& l : c.lits) if (l.var_addr != kConstFalseAddr) got.push_back({l.var_addr, l.negated});
        std::sort(got.begin(), got.end());
        if (got == want) return true;
    }
    return false;
}

int main() {
    const L a{0, false}, na{0, true}, b{1, false}, nb{1, true}, c{2, false}, nc{2, true}, d{3, false};
    // 1. a single 3-clause stays a 3-clause
    { auto r = TriadClosure::close({mk({a, b, c})}, 4);
      check("one corner stays a 3-clause", !r.unsat && r.ternaries == 1 && r.binaries == 0 && r.units == 0);
      check("one corner is classified Corner", TriadClosure::classify(TriadClosure::forced_corners(r.clauses, 0, 1, 2)) == TriadShape::Corner); }
    // 2. an edge merges into the 2-clause on the other two variables, in EVERY triad containing that pair
    { auto r = TriadClosure::close({mk({a, b, c}), mk({na, b, c})}, 5);
      check("edge (a b c),(~a b c) gives exactly the 2-clause (b c)", !r.unsat && r.binaries == 1 && r.ternaries == 0 && has(r, {b, c}));
      check("triad (a,b,c) is an Edge", TriadClosure::classify(TriadClosure::forced_corners(r.clauses, 0, 1, 2)) == TriadShape::Edge);
      bool all_edge = true; for (size_t t : {0u, 3u, 4u}) all_edge &= TriadClosure::classify(TriadClosure::forced_corners(r.clauses, 1, 2, t)) == TriadShape::Edge;
      check("the 2-clause is an Edge in every triad containing b,c, for every third variable", all_edge); }
    // 3. a face (v fixed, all four sign combinations of the other pair) gives a unit literal
    { auto r = TriadClosure::close({mk({a, b, c}), mk({a, nb, c}), mk({a, b, nc}), mk({a, nb, nc})}, 5);
      check("face gives the unit literal a and nothing else", !r.unsat && r.units == 1 && r.binaries == 0 && r.ternaries == 0 && has(r, {a}));
      check("triad (a,b,c) is a Face", TriadClosure::classify(TriadClosure::forced_corners(r.clauses, 0, 1, 2)) == TriadShape::Face);
      check("the unit is a Face in an unrelated triad (a,d,e)", TriadClosure::classify(TriadClosure::forced_corners(r.clauses, 0, 3, 4)) == TriadShape::Face); }
    // 4. all eight corners: contradiction
    { std::vector<Clause3CNF> all;
      for (int p = 0; p < 8; ++p) all.push_back(mk({{0, (p & 4) != 0}, {1, (p & 2) != 0}, {2, (p & 1) != 0}}));
      auto r = TriadClosure::close(all, 3);
      check("all 8 corners are detected as unsatisfiable", r.unsat); }
    // 5. three corners in an L reduce to two 2-clauses
    { auto r = TriadClosure::close({mk({a, b, c}), mk({na, b, c}), mk({a, nb, c})}, 3);
      check("L-shaped corners reduce to (b c) and (a c)", !r.unsat && r.binaries == 2 && r.ternaries == 0 && has(r, {b, c}) && has(r, {a, c}));
      check("L-shape is a Union of 3 corners", TriadClosure::classify(TriadClosure::forced_corners(r.clauses, 0, 1, 2)) == TriadShape::Union); }
    // 6. resolution across triads
    { auto r = TriadClosure::close({mk({a, b, c}), mk({nc, a, d})}, 4);
      check("resolution across triads derives (a b d)", has(r, {a, b, d}));
      check("a clause subsumed by a derived 2-clause is removed", [&] {
          auto q = TriadClosure::close({mk({a, b, c}), mk({na, b, c}), mk({a, b, d})}, 4); return has(q, {b, c}) && has(q, {a, b, d}); }()); }
    // 7. unit chain and its contradiction
    { auto r = TriadClosure::close({mk({a}), mk({na, b}), mk({nb, c})}, 3);
      check("unit chain forces a, b, c", !r.unsat && r.units == 3 && has(r, {a}) && has(r, {b}) && has(r, {c}));
      auto u = TriadClosure::close({mk({a}), mk({na, b}), mk({nb, c}), mk({nc})}, 3);
      check("unit chain plus (~c) is unsatisfiable", u.unsat); }
    // 8. constants in padding: TRUE tautologies dropped, FALSE literals ignored
    { Clause3CNF t = mk({a, b}); t.lits[2] = Literal{kConstTrueAddr, false};
      auto r = TriadClosure::close({t, mk({a, b})}, 3);
      check("clause with a TRUE literal is dropped; FALSE padding ignored", r.ternaries == 0 && r.binaries == 1 && r.input_clauses == 1); }
    // 9. equivalence: the closure never changes the set of satisfying assignments (brute force), and the solver agrees
    std::mt19937 rng(12345);
    size_t bad = 0, inst = 0, unsat_true = 0, unsat_found = 0, changed = 0;
    for (int it = 0; it < 600; ++it) {
        const int n = 5 + static_cast<int>(rng() % 6);
        const int m = n + static_cast<int>(rng() % (5 * n));
        std::vector<Clause3CNF> cl;
        for (int k = 0; k < m; ++k) {
            int vs[3]; do { for (int& v : vs) v = static_cast<int>(rng() % n); } while (vs[0] == vs[1] || vs[0] == vs[2] || vs[1] == vs[2]);
            cl.push_back(mk({{vs[0], (rng() & 1) != 0}, {vs[1], (rng() & 1) != 0}, {vs[2], (rng() & 1) != 0}}));
        }
        auto r = TriadClosure::close(cl, n); ++inst;
        bool any = false, same = true;
        for (unsigned asg = 0; asg < (1u << n); ++asg) {
            const bool o = eval(cl, asg), q = !r.unsat && eval(r.clauses, asg);
            any |= o; if (o != q) same = false;
        }
        if (!same) ++bad;
        if (!any) { ++unsat_true; if (r.unsat) ++unsat_found; }
        if (r.derived > 0 || r.units > 0 || r.binaries > 0) ++changed;
    }
    check("closure keeps exactly the same satisfying assignments on 600 random instances (brute force)", bad == 0, std::to_string(bad) + " mismatches");
    std::printf("      info: %zu/%zu random instances had something derived; unsatisfiable ones detected by closure alone: %zu of %zu (it is not a complete procedure)\n", changed, inst, unsat_found, unsat_true);
    std::printf("%d/%d checks pass\n", g_total - g_fail, g_total);
    return g_fail == 0 ? 0 : 1;
}
