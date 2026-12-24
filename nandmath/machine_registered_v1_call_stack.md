# Call-stack machine, registered v1

Registered 2026-12-23, BEFORE any simulation. Source: the user's call-stack draft plus their answers (SP notation made consistent; pop 6; the +/* logic is not encoded in the draft; accumulator z; L and R are the L_NAND_OPERAND and R_NAND_OPERAND fields; brackets removed). mem[a] below is my notation for "the cell at address a".

## Registers and instruction
Registers: SP (data stack pointer), R0 (aux), IP, z (accumulator, a Gaussian rational). LOOKUP[PID] = entry point of a process. Instruction: PID, L, R, WB, CB.

## Call sequence (as I read the draft)
1. f = SP.
2. mem[f+0] = L, mem[f+1] = R, mem[f+2] = WB, mem[f+3] = CB, mem[f+4] = IP+1, mem[f+5] = SP (old SP, = f).
3. SP = SP + 6.
4. IP = LOOKUP[PID].
5. R0 = SP - 1 (= f+5).
6. Run the process (it returns success or fail).
7. SP = SP - 6 (pop six, per the user).
8. Fail: mem[WB] = 1 and IP = mem[R0-2] (= CB). Success: mem[WB] = 0 and IP = mem[R0-1] (= return address).

## The +/* process (stub; the draft does not encode its logic)
Reads L and R from the frame, applies the registered v1 shift rules (nandmath/rules_registered_v1_shift_arithmetic.md, real-input rules) to z, and returns success. Fail cases are reserved (none for finite shifts). Open and NOT tested: how z reaches WB "next cycle", since step 8 also writes a bit to WB.

## Assumptions of mine
- R0 is a single register (the draft has one R0). Step 8 uses R0 after step 6, as written.
- The saved-SP cell is mem[f+5] and equals SP after step 7.

## Predictions
T1. At SP=100 the frame is mem[100..105] = L, R, WB, CB, IP+1, 100; inside the process SP = 106 and R0 = 105.
T2. After step 7, SP = 100 and equals mem[R0] when no nested call occurred.
T3. Success path gives mem[WB] = 0 and IP = IP+1; fail path (forced) gives mem[WB] = 1 and IP = CB.
T4. With a nested call inside the process and a single R0 as written, the OUTER call resumes at the wrong address (it reads the inner frame's cells). A variant that recomputes R0 = SP+5 after the pop (R0 not stored across calls) resumes correctly.
T5. In the variant, recursion to depth 5 returns SP to 100 and every return address is correct; depth d uses 6d cells.
T6. z starting at 1 with +/* calls (6,1), (3,-2), (2,2) ends at 2 + 25i.

## Pass / fail
Exact match passes. T4 is a prediction of a FLAW in the draft as written; "pass" means the flaw appears. A failed prediction is reported as failed. Any change to the rules is a new version (v2) registered before re-testing.

## Scope
This tests the call mechanics as drafted, with a stub for +/*. It does not test the NAND-to-arithmetic link, the z-to-WB step, or any claim about all of mathematics.
