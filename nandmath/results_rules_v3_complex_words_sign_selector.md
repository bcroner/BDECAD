# Results for registered v3 (rules_registered_v3_complex_words_sign_selector.md)

Run 2026-12-23, exact Fraction arithmetic and bit-addressed NAND programs, seed 20261223, on the linked computer's compute VM (run_gqdqpfynjmvetr5jc37vmc9wqy). The rules were not changed after seeing results.

| Test | Registered | Result | Verdict |
|---|---|---|---|
| V1 | word round-trip exact; +0 and -0 differ in bits | 10006 words, 0 failures; patterns differ | PASS |
| V2 | grid of 1296: add 36, x0 6, recip-of-zero fail 6, mixed fail 648, (+,+) 300, (-,-) 300 | exactly those counts | PASS |
| V3 | x5i, x(-5i), x(i/5), x(-i/5), x(1/5), x(-5) reachable with integer parts 0..6 | all six reachable (196 words) | PASS |
| V4 | selector = 10 NANDs, truth table as stated | 10 instructions, truth table as stated | PASS |
| V5 | equality = 894 NANDs, correct on 2000 random pairs plus bit flips and +0/-0 cases | 894 instructions, 2130 pairs, 0 mismatches | PASS |
| V6 | dispatch class from NAND flags matches reference on 2000 random plus all 1296 grid pairs | 3296 pairs, 0 mismatches, 904 NAND instructions combined | PASS |

## What this shows and does not show
- With 128-bit complex words and the sign-bit selector, all four imaginary multipliers (x5i, x(-5i), x(i/5), x(-i/5)) and the real ones x(1/5) and x(-5) are reachable with integer parts. The earlier gap (x(-5i), x(i/5) needing fractional shifts) belonged to the real-input encoding and is gone.
- The control logic of +/* (equality check, multiply or reciprocal selection, undefined mixed patterns) runs as a 904-instruction NAND program on bit-addressed words.
- Mixed sign patterns were tested only as a placeholder (fail). The recip-of-zero fail (6 grid instructions) and x0 (6 grid instructions) come from the value of d and are checked in exact arithmetic, not yet in NAND.
- NOT shown: computing L - R, 1/d or the product z*d in bits; storing z in bits; representing fractions, infinity or infinitesimals in a word; division in NAND. The 64-bit parts are sign-magnitude integers, which is my assumption, not the user's.
