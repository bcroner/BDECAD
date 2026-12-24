# Results for registered machine v1 (machine_registered_v1_call_stack.md)

Run 2026-12-23, exact Fraction arithmetic, on the linked computer's compute VM (run_d1f8wemxdbaznjd8kqjgh5664r). The rules were not changed after seeing results.

| Test | Registered | Result | Verdict |
|---|---|---|---|
| T1 | frame mem[100..105] = L, R, WB, CB, IP+1, 100; SP 106 and R0 105 inside | exactly that | PASS |
| T2 | after pop SP = 100 = mem[R0] | SP 100, mem[R0] 100 | PASS |
| T3 | success: WB 0, IP+1; forced fail: WB 1, IP = CB | success WB 0, IP 11; fail WB 1, IP 900 | PASS |
| T4 | with a nested call and single R0, the outer call resumes at the wrong address; recomputing R0 = SP+5 fixes it | as written resumes at 78 (correct 11); variant resumes at 11 | PASS (flaw confirmed) |
| T5 | recursion, 5 frames, variant: SP back to 100, all returns correct, 6 cells per frame | 5 frames, 30 cells, SP 100, 4 of 4 inner returns correct, outermost IP 301 (correct) | PASS |
| T6 | z from 1 with (6,1), (3,-2), (2,2) ends at 2 + 25i | 2 + 25i | PASS |

Exploratory, not registered: as written (single R0), recursion to 5 frames gets 3 of 4 inner returns wrong and the outermost return wrong (202, correct 301).

## What this shows and does not show
- The draft call sequence works for a single call and for nesting only if R0 is recomputed after the pop (R0 = SP + 5), or equivalently if the return and branch cells are read relative to SP. A single stored R0 is clobbered by any nested call.
- With that fix, nested and recursive calls restore SP and return correctly, so the machine can support calls inside calls. That is the mechanism squaring and 1/z would need.
- NOT tested: how z reaches WB next cycle (step 8 also writes a bit to WB); the +/* success and fail conditions (the stub always succeeds); and the NAND-to-arithmetic link. The stub +/* reads constant shifts from the frame, so it still computes only affine maps.
