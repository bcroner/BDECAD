// Integration check: triad closure -> getfactors solver.
// Needs a checkout of https://github.com/bcroner/getfactors (not part of this repo).  Build (g++ shown; MSVC needs no shim):
//   GF=/path/to/getfactors
//   g++ -std=c++20 -O2 -D__int64="long long" -Iinclude -I$GF tests/integration_getfactors.cpp $GF/3SATBaseConsole.cpp -o /tmp/gf_integration -pthread
// Compares, on random instances, brute force vs getfactors on the ORIGINAL clauses vs getfactors on the CLOSED clauses.
#include "triad_closure.hpp"
#include "getfactors_bridge.hpp"
#include "3SATBaseConsole.hpp"
#include <chrono>
#include <cstdio>
#include <random>
using namespace bdecad::agsi;

static Clause3CNF mk(int v0, bool n0, int v1, bool n1, int v2, bool n2) {
    Clause3CNF c{};
    c.lits[0] = Literal{kFirstVarAddr + (uint64_t)v0, n0}; c.lits[1] = Literal{kFirstVarAddr + (uint64_t)v1, n1}; c.lits[2] = Literal{kFirstVarAddr + (uint64_t)v2, n2};
    c.confirmed_arity = 3; return c;
}
static bool eval(const std::vector<Clause3CNF>& cl, const std::vector<uint8_t>& a) {
    for (const auto& c : cl) { bool s = false;
        for (const auto& l : c.lits) { if (l.var_addr == kConstFalseAddr) { if (l.negated) s = true; continue; }
            const bool v = a[l.var_addr - kFirstVarAddr]; if (l.negated ? !v : v) s = true; }
        if (!s) return false; }
    return true;
}
static bool run_getfactors(const std::vector<Clause3CNF>& cl, size_t nv, std::vector<uint8_t>& asg, bool expand) {
    auto g = to_getfactors(cl, nv, expand == 1);
    std::vector<std::array<long long, 3>> store;   // getfactors uses __int64 (long long)
    for (auto& t : g.clauses) store.push_back({t[0], t[1], t[2]});
    std::vector<long long*> rows;
    for (auto& t : store) rows.push_back(t.data());
    SATSolver s; bool* sln = new bool[g.n]; for (int64_t i = 0; i < g.n; ++i) sln[i] = false;
    SATSolver_create(&s, rows.data(), (long long)rows.size(), g.n, 0, 0, 0);
    const bool sat = SATSolver_isSat(&s, sln);
    SATSolver_destroy(&s);
    if (sat) asg = from_getfactors_solution(sln, nv);
    if (sat && expand == 2) apply_forced_units(g, asg);   // padded input: add the forced unit values
    delete[] sln; return sat;
}
int main() {
    for (int expand = 0; expand < 3; ++expand) {
    std::mt19937 rng(2024); int verdict_bad0 = 0, verdict_bad1 = 0, asg_bad0 = 0, asg_bad1 = 0, total = 0, sat_cnt = 0, closure_unsat = 0; double t0 = 0, t1 = 0;
    for (int it = 0; it < 400; ++it) {
        const int n = 5 + rng() % 8, m = n + rng() % (5 * n); std::vector<Clause3CNF> cl;
        for (int k = 0; k < m; ++k) { int v[3]; do { for (int& x : v) x = rng() % n; } while (v[0] == v[1] || v[0] == v[2] || v[1] == v[2]);
            cl.push_back(mk(v[0], rng() & 1, v[1], rng() & 1, v[2], rng() & 1)); }
        bool any = false; for (unsigned a = 0; a < (1u << n) && !any; ++a) { std::vector<uint8_t> asg(n); for (int i = 0; i < n; ++i) asg[i] = (a >> i) & 1; any = eval(cl, asg); }
        auto t_a = std::chrono::steady_clock::now(); std::vector<uint8_t> a0; const bool s0 = run_getfactors(cl, n, a0, expand);
        auto t_b = std::chrono::steady_clock::now();
        auto r = TriadClosure::close(cl, n); std::vector<uint8_t> a1; bool s1 = false;
        if (r.unsat) ++closure_unsat; else s1 = run_getfactors(r.clauses, n, a1, expand);
        auto t_c = std::chrono::steady_clock::now();
        t0 += std::chrono::duration<double>(t_b - t_a).count(); t1 += std::chrono::duration<double>(t_c - t_b).count();
        ++total; if (any) ++sat_cnt;
        if (s0 != any) ++verdict_bad0; if (s1 != any) ++verdict_bad1;
        if (s0 && !eval(cl, a0)) ++asg_bad0; if (s1 && !eval(cl, a1)) ++asg_bad1;
    }
    std::printf("[expand_short=%d] %d instances (%d sat; closure alone found %d unsat)\n  original clauses -> getfactors: wrong verdict %d, assignment fails original %d\n  closed clauses   -> getfactors: wrong verdict %d, assignment fails original %d\n  seconds: original %.3f, closure+solve %.3f (tiny instances: no speed claim)\n",
                expand, total, sat_cnt, closure_unsat, verdict_bad0, asg_bad0, verdict_bad1, asg_bad1, t0, t1);
    }
    return 0;
}
