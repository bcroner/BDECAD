# Reset round 1 (P014 to P019). Registered 2026-12-31, before the new data ledger existed

## Data
Every neutral diatomic dissociation energy D0 printed in Huber and Herzberg 1979, transcribed fresh from the attached scan by two independent readers (`data/hh_ledger.csv`). Primary tests use values printed without parentheses or limit signs. One row per element pair; D and T count as H; if a pair has several isotopologues, the lightest-hydrogen or else the first printed one is used.

## Split (fixed now)
key = element symbols sorted and joined, e.g. "Br-Br". SEALED if int(sha256(key),16) mod 5 is 0 or 1, else DEV. All guessing happens on DEV. SEALED is scored once, at the end.
Disclosure: many of these values appear in earlier rows and I have general knowledge of bond energies, so SEALED is unseen by the fitting in this round, not by me.

## Rules (frozen)
- Species position is that of `chem/ladder.py` (numerically equal to the order number in standard tables). Age 0.
- D9, D10, D10_H, D5: `chem/bond.py` at commit 7a554cb.
- Nested blocks, from ladder widths only: level 1 = [2]; level k = the blocks of level k-1 with a new block of size w_k - w_(k-1) inserted after the first block, when that difference is above 0. (This reproduces the familiar s, f, d, p block sizes.)
- Block fill: (p - block start) / block size; 0 at a block end.
- NEST (P016): 0 if either block fill is 0, else comp * (e_a/l_a + e_b/l_b), comp = 1 - |e_a + e_b - 1|.
- DEPTH (P017): D9 * g(a) * g(b), g = 1 - p/w for a species at a block end, else 1.

## Tests (rank correlation rho with D0; non-hydrogen DEV pairs unless said)
- P014 premise placebo: D9 with the noble-gas boundaries (a) beats every shifted ladder (boundaries 2..86 moved by -4..-1 and +1..+4) and (b) exceeds 99% of 5000 ladders with 6 random boundaries plus 118.
- P015: rho(D10) - rho(D9) >= 0.03 overall AND >= 0.10 on pairs touching positions 30-35, 48-53, 80-85.
- P016: rho(NEST) >= rho(D10) + 0.02.
- P017: rho(DEPTH) >= rho(D10) + 0.01 overall AND rho(DEPTH) >= rho(D10) on pairs touching a block-end species.
- P018 (hydrides, DEV): rho(D10_H) >= rho(D5) + 0.02.
- P019 (SEALED, at the end): a random forest (500 trees, seed 0, otherwise default) on ladder-only features per species (level, width, position, fill, block index, block size, block position), each pair entered in both orders, fitted on DEV, has mean absolute error <= that of an element-additive ridge table (alpha 1, fitted on DEV).

## Goal ("got it")
SEALED mean absolute error <= 2 x the mean absolute difference between Huber-Herzberg and the earlier Luo-table values on shared pairs (how well the experiments themselves are known).
