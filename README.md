# BDECAD (restart)

Restarted 2026-12-30 from the author's own premises. No experimental data is used as an input.

## Premises
- A star or atom is only mass and age; mass number plus atomic age identifies it.
- Age ladder boundaries at the noble-gas masses (2, 10, 18, 36, 54, 86).
- Mathematics from a single NAND instruction (PID, L, R, WRITE_BACK, CONDITIONAL_BRANCH), no equals sign.

## Rules for this restart
- Predictions are registered (rules, statistic, pass/fail) in a file before they are computed.
- Failures and gaps are reported as such.
- Checks are internal consistency only until the author names data sources they trust.

## Archive
The previous work is kept, unchanged:
- git tag `archive-before-restart-2026-12-30` (the state of `main` before the restart)
- a local folder `BDECAD_archive_2026-12-30` beside this repository

## **A gift to society: no patents, no private enclosure**

**The author has disposed of all pending patent rights on this work. It is a gift to the public. No one may patent it, and no one may take it private. Anyone who uses, changes or runs it as a network service must share their source under the same license (AGPL-3.0-or-later), so it stays open and cannot be enclosed as a company's own.**

## License
GNU Affero General Public License, version 3 or later (AGPL-3.0-or-later). See `LICENSE`.

## Honest status (2026-12-30)
- Built: the age ladder and draft bond rules (`chem/`), a one-command test runner, a lessons log (`LESSONS.md`).
- Registered predictions tested against measured data: **passed 4 of 10.** Failed: P001 (hydrogen partners, rho -0.073, n 14), P002 (fill rule, 0.872 vs 0.9 needed, n 5), P003 (D6, 0.123, n 138), P004 (D7, 0.332, n 45), P006 (D8 on fifth-level pairs, 0.339, n 157), P008 (D9 on hydrogen pairs, 0.171, n 20). Passed: P005 (D8, both partners at ladder position 35 or below, rho 0.634, n 135) and P007 (D9, pairs reaching positions 55 to 86, rho 0.672, n 279, beating D7's 0.583).
- What that means: a moderate, repeatable signal for "complementary, well-filled pairs bind more strongly, tempered by level". D9 (complement x fill/level) is the best-supported rule so far, but it was chosen from data already seen and it has been tested on fresh rows only for positions 55 to 86; its rank correlation is moderate, not tight, and source disagreement sets a floor on error. Rules were chosen after seeing earlier data, so fresh-data tests are the ones that count.
- Not tested yet: the hydrogen level-penalty rule (D5, only fits data already seen); noble-gas pairs; nothing here has been tested in the physical world.
- Not established: the model's premises. They are the author's starting points, and the tests above are what will confirm or refute them.

## Run the tests
`python3 run_tests.py`
