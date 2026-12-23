# NAND shift arithmetic: rules and predictions, registered v1

Registered 2026-12-23, BEFORE any computation. Rules are the user's (bcroner), as settled in conversation; the signed-zero reading and the tie-break are stated under "Stated by me" and were accepted ("yes, it is acceptable") for the two-instruction-type design only.

## State and shifts
- Accumulator z is a complex number. Test arithmetic is exact (Gaussian rationals); no floats.
- A shift is a signed value. One's complement: +0 and -0 both exist and are different.
- A shift changes a VALUE (user answer), so shifts may be fractional and negative.
- Both operands start at 0 + 0i.

## Real-input instruction (l, r), both real
1. l and r identical signed values (same sign, same magnitude): z <- z + l.
2. Same sign, different value: z <- z * d, d = l - r (real).
3. Opposite sign: z <- z * (d i), d = l - r. So (3,-2) is x5i, (-3,2) is x(-5i), (1,-1) is x2i, and (+0,-0) is x0.
Equality in rule 1 is identity of signed values, so (+0,+0) and (-0,-0) add 0, while (+0,-0) is rule 3.

## Complex-input instruction (L, R), L = aL + bL i, R = aR + bR i
- L equal to R: z <- z + L.
- Otherwise: z <- z * (L - R), full complex difference. The sign trick is NOT used here (a real is a complex with b = 0, so the two instruction types stay separate).

## Stated by me (not by the user)
- Many-to-one is intended: instructions with the same operation (same d, same type) are the same operation.
- The earlier ratio-based reading (larger / smaller; sign patterns) is dropped. Under v1: (1,5) = x(-4), (2,6) = x(-4), (5,1) = x4. The user's earlier examples x5, x3, x5i are not reproduced. This is a disclosed change, not a result.

## Predictions (hand-derived before computing)
P1. Over nonzero integer shifts in {-6..-1, 1..6}: 144 instructions give exactly 44 distinct operations (12 adds, 10 real multipliers {+-1..+-5}, 22 imaginary multipliers {+-2i..+-12i}).
P2. x i is NOT reachable with nonzero integer shifts; it is reachable with (1/2, -1/2).
P3. Over shifts {+-0, +-1, +-2}, x0 is produced only by (+0,-0) and (-0,+0). (+0,+0) and (-0,-0) are add 0.
P4. Any sequence of 1 to 6 real-input instructions composes to an affine map z -> alpha z + beta. Pass: 100% of 10000 random sequences (exact check).
P5. z -> z^2 and z -> 1/z are not reachable by any sequence of constant-shift instructions (they are not affine). Consequence if true: these instructions alone do not give polynomials of degree 2 or more; operands must be read from variables for that.
P6. A sequence is non-injective (loses information) exactly when it contains an x0 instruction.

## Pass / fail rule
A prediction passes only if the computed value or count matches exactly. A failure is reported as a failure. No rule is changed after seeing results; a change is a new registered version (v2) before re-testing.

## Honest scope
P1 to P3 and P6 check my implementation against counts I derived by hand from the rules; they test the code, not the idea. P4 and P5 say something about what the design can and cannot express. Nothing here shows that the design represents "all of mathematics", or says how bits of NAND produce these shifts (open).
