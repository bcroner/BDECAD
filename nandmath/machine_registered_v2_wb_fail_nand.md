# Machine v2: SP-relative reads, z-to-WB timing, +/* fail rule, NAND link. Registered v2

Registered 2026-12-23, BEFORE any simulation. Builds on machine_registered_v1_call_stack.md. User instructions: read the return and branch cells relative to SP; continue with the three untested items.

## Change from v1 (the user's instruction)
After the pop (SP back to the frame base f), read WB = mem[SP+2], fail IP = mem[SP+3], success IP = mem[SP+4]. R0 is not read.

## Assumptions of mine (not the user's words), to be confirmed or changed
- A1. Cycle = one instruction call. A pending z-to-WB write is flushed at the START of the next cycle, before operands are read; a final idle cycle flushes the last one.
- A2. For the +/* process the success path does NOT write the bit 0 to WB. WB receives z one cycle later (user: "accumulator z and next cycle into WB"). On fail the bit 1 is written to WB at once and IP = CB.
- A3. An operand may name a memory cell instead of a literal; the shift is the value stored there, read after the flush. (The user said shifts change a value and L and R are the operand fields; reading the value of a variable is my interpretation.)
- A4. +/* fails when either resolved operand is undefined (an unwritten cell). It never fails otherwise for finite values. On fail z is unchanged.
- A5. Two +/* types: real-input (v1 shift tuples) and complex-input (L, R complex: L equal R adds L, otherwise multiplies by L - R), as registered in v1 rules.
- A6. A cell written by a z-to-WB flush holds the complex number z.

## Predictions
R1. SP-relative regression. With R0 set to garbage (9999) and never read: the nested call resumes at the correct address (11), recursion to 5 frames has every return correct (4 of 4 inner plus the outermost 301), SP ends at 100.
T7. z to WB. For +/* calls (6,1), (3,-2), (2,2) from z = 1 with WB 700, 701, 702: mem[700] is unset right after call 1 and equals 5 after call 2 starts; mem[701] equals 25i after call 3 starts; mem[702] is unset after call 3 and equals 2 + 25i after one idle cycle. The immediately next instruction can read the previous WB as an operand (no stale read).
T8. +/* fail. With an undefined L cell or an undefined R cell: z unchanged, mem[WB] = 1 (bit), IP = CB. With both defined: success, z updated, IP = IP+1.
T9. NAND link. A 9-NAND full adder equals a + b + cin on all 8 inputs. A 64-bit ripple adder of 576 NAND gates equals (a+b) mod 2^64 on 10000 random pairs plus edge cases (0, 2^64-1, overflow), with carry-out = overflow. A shift-and-add multiplier built from that adder and NAND-made ANDs equals (a*b) mod 2^64 on 100 random pairs.
T10. Operand from a cell. Save z (idle add-0 with WB = cell A), then multiply by the cell: z -> z^2. Also z^3 (two multiplies by A), and z^2 + z + 1, all exactly right on 20 test points including complex ones. 1/z: none of 20000 random programs (up to 4 instructions from the pool: multiply by A, add A, multiply by a small literal, add a small literal) equals 1/z on 5 test points.

## Pass / fail
Exact match passes. A failure is reported as a failure. Any rule change after seeing results is a new version (v3).

## Scope
These show the machine can compute polynomials in z with exact arithmetic once operands can come from cells, and that a 64-bit adder and multiplier can be built from NANDs. They do NOT show that +/* is built from NAND bits (the adder is separate from the shift rules), nor "all of mathematics". 1/z and other division are the expected limit.
