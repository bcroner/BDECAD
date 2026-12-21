#pragma once
// Bridge from BDECAD clauses (Clause3CNF) to the clause format of the getfactors 3SAT solver
// (https://github.com/bcroner/getfactors, 3SATBaseConsole.cpp: SATSolver_create / SATSolver_isSat).
//
// getfactors format: each clause is three signed 64-bit integers.  Variable ids start at 2; a negative
// id is the negated variable; +1 is TRUE and -1 is FALSE (TRUE_3SAT / FALSE_3SAT).  A clause padded
// with FALSE (-1) is a 2-clause, and two -1 pads make a unit.  The solver is told n = (number of
// variables + 2): ids 0 and 1 are reserved.  Its solution array is indexed by variable id.
// BDECAD already uses addresses 0 = FALSE, 1 = TRUE, >= 2 = variables, so ids equal var_addr.
#include "asi_3sat_discovery.hpp"
#include <array>
#include <cstdint>
#include <vector>

namespace bdecad::agsi {

struct GetfactorsInstance {
    std::vector<std::array<int64_t, 3>> clauses;
    int64_t n = 0;                       // pass as n_parm to SATSolver_create (variables + 2)
};

inline int64_t to_getfactors_literal(const Literal& l) {
    if (l.var_addr == kConstFalseAddr) return l.negated ? 1 : -1;
    if (l.var_addr == kConstTrueAddr)  return l.negated ? -1 : 1;
    return l.negated ? -static_cast<int64_t>(l.var_addr) : static_cast<int64_t>(l.var_addr);
}

// Clauses that are always true (contain a TRUE literal, or both x and ~x) are dropped, as getfactors'
// own input reader does.
// Default (expand_short = false): every clause has exactly three entries, short clauses padded with FALSE (-1).
// The solver's verdict is correct on this form, but the assignment it returns omits variables that are forced by
// unit clauses: pass the solver's array through apply_forced_units() before using it.
// expand_short = true rewrites each unit / 2-clause as the equivalent set of full 3-clauses over extra
// variables (a unit becomes the 4 corners of a face, a 2-clause becomes its 2 corners of an edge), because
// the getfactors solver returns a non-satisfying assignment when given FALSE-padded short clauses (see
// tests/integration_getfactors.cpp).  Needs num_vars >= 3.
inline GetfactorsInstance to_getfactors(const std::vector<Clause3CNF>& cl_in, size_t num_vars, bool expand_short = false) {
    GetfactorsInstance g;
    g.n = static_cast<int64_t>(num_vars) + 2;
    std::vector<Clause3CNF> cl;
    for (const auto& c : cl_in) {
        int real = 0; bool taut = false;
        for (const auto& l : c.lits) {
            if (l.var_addr == kConstFalseAddr) { if (l.negated) taut = true; }
            else if (l.var_addr == kConstTrueAddr) { if (!l.negated) taut = true; }
            else ++real;
        }
        if (!expand_short || taut || real == 3 || real == 0 || num_vars < 3) { cl.push_back(c); continue; }
        Clause3CNF base{}; int k = 0;
        for (const auto& l : c.lits) if (l.var_addr >= kFirstVarAddr) base.lits[k++] = l;
        std::vector<uint64_t> extra;
        for (uint64_t v = kFirstVarAddr; v < kFirstVarAddr + num_vars && static_cast<int>(extra.size()) < 3 - real; ++v) {
            bool used = false; for (int t = 0; t < k; ++t) used |= base.lits[t].var_addr == v;
            if (!used) extra.push_back(v);
        }
        for (unsigned m = 0; m < (1u << extra.size()); ++m) {
            Clause3CNF e = base;
            for (size_t t = 0; t < extra.size(); ++t) e.lits[k + t] = Literal{extra[t], ((m >> t) & 1u) != 0};
            e.confirmed_arity = 3; cl.push_back(e);
        }
    }
    for (const auto& c : cl) {
        std::array<int64_t, 3> t{to_getfactors_literal(c.lits[0]), to_getfactors_literal(c.lits[1]), to_getfactors_literal(c.lits[2])};
        if (t[0] == 1 || t[1] == 1 || t[2] == 1) continue;
        auto comp = [](int64_t x, int64_t y) { return x == -y && (x >= 2 || x <= -2); };
        if (comp(t[0], t[1]) || comp(t[0], t[2]) || comp(t[1], t[2])) continue;
        g.clauses.push_back(t);
    }
    return g;
}

// sln is the bool array that SATSolver_isSat fills (indexed by variable id); returns 0/1 per variable index.
inline std::vector<uint8_t> from_getfactors_solution(const bool* sln, size_t num_vars) {
    std::vector<uint8_t> out(num_vars, 0);
    for (size_t i = 0; i < num_vars; ++i) out[i] = sln[kFirstVarAddr + i] ? 1 : 0;
    return out;
}

// getfactors fills sln from its search bits Z, which do not carry the values forced by unit clauses (a clause with two
// FALSE entries). Overwrite those variables with the forced value; asg is indexed by variable (id - 2).
inline void apply_forced_units(const GetfactorsInstance& g, std::vector<uint8_t>& asg) {
    for (const auto& t : g.clauses) {
        const int fl = (t[0] == -1) + (t[1] == -1) + (t[2] == -1);
        if (fl < 2) continue;
        const int64_t v = t[0] != -1 ? t[0] : t[1] != -1 ? t[1] : t[2];
        const int64_t a = v < 0 ? -v : v;
        if (a >= 2 && static_cast<size_t>(a - 2) < asg.size()) asg[a - 2] = v > 0 ? 1 : 0;
    }
}

} // namespace bdecad::agsi
