# Shift rules v2 (sign-pattern reciprocal) and bit-addressed NAND words. Registered v2

Registered 2026-12-23, BEFORE any computation. User decisions: use a sign-pattern reciprocal; L_NAND_OPERAND and R_NAND_OPERAND are the addresses of the 0th bits of 64-bit words; the PID identifies an operation defined bit by bit by NAND instructions in the PID body; TRUE = fail, FALSE = pass. Supersedes the real-input rules of rules_registered_v1 (v1 files are kept).

## A. Shift rules v2, real-input (l, r), signed values, d = l - r
1. l and r identical signed values: add l.
2. (+,+) same sign positive: multiply by the real number d.
3. (-,-) same sign negative: multiply by the real number 1/d. (d is never 0 here.)
4. (+,-): multiply by d*i (d >= 0). So (+0,-0) is x0.
5. (-,+): multiply by i/d (d <= 0). If d = 0 (that is (-0,+0)) the instruction FAILS.
Complex-input instruction unchanged from v1 (L = R adds L; otherwise multiply by L - R).

## B. Bit-addressed words
Memory is an array of bits. Address 0 holds the constant 0 and address 1 the constant 1 (never written). A 64-bit word at address a is bits mem[a], mem[a+1], ..., mem[a+63], with the least significant bit at a ("the 0th bit").

## C. NAND instruction with branch (polarity (a), my default, user did not choose between (a) and (b))
Instruction (L, R, WB, CB), all bit addresses and an instruction index: v = 1 - (mem[L] AND mem[R]); mem[WB] = v; if v = 1 (TRUE = fail) then IP = CB else IP = IP + 1.

## D. PID bodies
- ADD64: straight-line NAND program using a 9-NAND full adder per bit, carry-in = address 0, CB = next instruction. Words L, R, WB at base addresses; scratch bits elsewhere.
- MUL64: shift-and-add; AND(x,y) = 2 NANDs; 64 additions of 64-bit words; CB = next instruction.

## Predictions
S1. Over nonzero integer shifts +-1..+-6 (144 instructions) rules v2 give exactly 52 distinct operations: 12 adds; 18 real multipliers (10 from (+,+): +-1..+-5; 10 from (-,-): +-1, +-1/2, ..., +-1/5; the two values +-1 are shared); 22 imaginary multipliers (coefficients 2..12 from (+,-) and -1/2..-1/12 from (-,+)).
S2. With nonzero integer shifts, x(-5i) and x(i/5) are NOT reachable; x5i is. With shifts in {+-k/10, k = 1..10}, all three are reachable.
S3. Over shifts {+0,-0,+1,-1,+2,-2}: x0 only from (+0,-0); fail only from (-0,+0); (+0,+0) and (-0,-0) add 0; no other instruction fails.
C1. Branch check: NAND(1,1) = 0 falls through; NAND(0,1) = 1 jumps to CB.
D1. ADD64 is exactly 576 NAND instructions, writes only WB and scratch (never addresses 0 or 1), runs 576 steps, and equals (a+b) mod 2^64 on 10005 pairs (random plus edge cases).
D2. MUL64 is exactly 41024 NAND instructions (2080 ANDs x 2 + 64 additions x 576), never writes addresses 0 or 1, and equals (a*b) mod 2^64 on 100 pairs.

## Pass / fail
Exact match passes. A failure is reported as a failure. Any change after seeing results is a new version.

## Scope
This does NOT yet implement the +/* shift rules as a NAND program: no signed words, fractions, infinity or infinitesimals in bits, and no complex arithmetic in bits. It tests the bit-address convention and NAND-with-branch on integer add and multiply, and the v2 rule table in exact arithmetic.
