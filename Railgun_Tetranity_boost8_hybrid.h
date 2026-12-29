// Railgun_Tetranity_boost8_hybrid.h: Railgun_Tetranity.h (GitHub, bff7ed0, 2026-Nov-10) boosted by Claude AI, 2026-Dec-29. Ideas by Sanmayce: Building-Blocks of 8 bytes, the Bloom filter in bits, the bitwise skip table, vector code for short haystacks.
// 1) Vector engine (Tetranity, 4 loads): needles up to 32 bytes, and longer ones in short haystacks. New: one prefetch line, and a 64-byte skip loop for short haystacks.
// 2) Scalar engine (Swampwalker primalization, no QWORD twice in the primalized needle): the primalization fills the skip table as it goes, so the Bloom filter IS the skip table.
//    The table is 2 KB of bits, in haystacks of 8 MB and more 16 KB of bytes; it is on the stack and zeroed on every call.
// The function has the same name as in Railgun_Tetranity_boost.h and Railgun_Tetranity_boost8.h, so include only one of them.
// Railgun_Tetranity.h, bug-fixed (failing to find a match appearing at the end when primalized) by Claude AI in 2026-Nov-09.
// In the scalar engine (needles over 32 bytes), when the needle is "primalized" to a shorter substring, an occurrence that ends exactly at the end of the haystack is missed. For example, 40 × `v` in a haystack that ends right after it returns NULL, but with one extra byte after it, it's found. The cause is the bound check, which demands one byte too many. It appears in both the order-2 and the order-4 pathway.

/*
The "needle in the haystack" problem has a rich history spanning over
half a century of computer science research.
Searching for a needle (pattern) inside a haystack (text or binary data)
is one of the most fundamental and ubiquitous problems in computer science.
 
As an informatical task, string matching lies at the heart of countless
everyday operations: text editors, compilers, grep, web browsers, DNA
sequence analysis, network intrusion detection, version control systems,
compression, and virtually every program that processes textual or binary
data. It is a canonical example of algorithm design, complexity analysis,
and engineering trade-offs between theory and practice.
 
Historical milestones:
 
  1969  – Yuri Matiyasevich (Матиясевич) developed one of the earliest
          linear-time string matching algorithms while studying pattern
          recognition on a two-dimensional Turing machine. It predates
          the widely known KMP algorithm.
 
  1970  – James H. Morris and Vaughan Pratt, working independently,
          created what became the Knuth-Morris-Pratt (KMP) algorithm.
          Donald E. Knuth joined shortly after. Published jointly in 1977.
          KMP introduced the famous prefix table (failure function).
 
  1977  – Robert S. Boyer and J. Strother Moore published their famous
          Boyer-Moore algorithm — still one of the most effective in
          practice thanks to its strong skip heuristics.
 
  1980s – Maxime Crochemore and Dominique Perrin developed the
          Two-Way algorithm (also known as Crochemore-Perrin), which
          offers excellent worst-case guarantees and forms the basis
          of many modern high-performance implementations.
 
  1987  – Rabin & Karp introduced fingerprinting via rolling hashes.
 
  1975  – Alfred Aho and Margaret Corasick created the Aho-Corasick
          automaton for multiple-pattern matching.
 
Later developments brought bit-parallel techniques (Shift-Or, BNDM),
suffix automata, and heavy use of SIMD instructions (SSE/AVX/NEON).
 
The function `memmem()` itself first appeared in GNU libc as a binary
counterpart to `strstr()`. It is now available across glibc, musl, and
the BSDs, though it was never part of the original ANSI C standard.
 
Railgun builds upon this long and distinguished lineage — from Matiyasevich's
early theoretical work through KMP, Boyer-Moore, Crochemore-Perrin Two-Way,
and modern vectorized techniques — to deliver state-of-the-art performance
on contemporary hardware.
*/

// Homepage #1 (Extremely Fast strstr-like Function: Home of Railgun_Quadruplet): http://www.sanmayce.com/Railgun/index.html
// Homepage #2 (Sanmayce/Railgun: Fastest Scalar&Vector memmem() in C?!): https://github.com/Sanmayce/Railgun

/*
Here comes a simple C program/test that accepts a file and searches it with several functions (GLIBC 2.41, musl 1.2.5, StringZilla-4.6.2).
The package is at:
https://github.com/user-attachments/files/29490422/StringZilla_vs_GLIBC_vs_musl_vs_Railgun_round11.tar.gz
My function is at:
https://github.com/Sanmayce/Railgun/blob/main/Railgun_Tetranity.h

Tested datafile: gutenberg_en_all_2023-08_132000-html-files.tar, 26,914,119,680 bytes;
Test machine: Laptop Dell Precision 7560 4x32 GB DDR4 3200 MT/s Rank: 2, Intel i7-11850H "Tiger Lake-H", Max Turbo: 4800 MHz, L1d: 384 KiB (8 instances), L1i: 256 KiB (8 instances), L2: 10 MiB (8 instances), L3: 24 MiB (1 instance), Linux Fedora 42
The values are in MiB/s – the highest of 7 attempts is taken.
The mode is ‘Performance’ as superuser and with highest niceness.
GCC_15.2.1 compiler (with -O3 -mavx2) was used.
```
+------------------------------+-------------+-------------+---------------+
| Needle (Length)              | Stringzilla |   Tetranity |         Delta |
|                              |  #1 (MiB/s) |  #2 (MiB/s) |     (#2 - #1) |
+------------------------------+-------------+-------------+---------------+
| "to" (2)                     |      8078.0 |      8814.7 |        +736.7 |
| ");" (2)                     |     14787.6 |     20269.6 |       +5482.0 |
| "  " (2)                     |      7163.8 |      8713.6 |       +1549.8 |
| "and" (3)                    |      7897.3 |      8608.9 |        +711.6 |
| "...\"" (4)                  |     14784.2 |     14812.5 |         +28.3 |
| "fast" (4)                   |     14652.2 |     14689.7 |         +37.5 |
| "that" (4)                   |     11450.7 |     12294.5 |        +843.8 |
| "http" (4)                   |     15021.7 |     14875.4 |        -146.3 |
| "mono" (4)                   |     14715.2 |     14857.6 |        +142.4 |
| "mere" (4)                   |     14393.4 |     14783.8 |        +390.4 |
| "buzz" (4)                   |     14853.0 |     14862.0 |          +9.0 |
| "the " (4)                   |      5980.3 |      6086.7 |        +106.4 |
| "zest" (4)                   |     14808.8 |     14748.6 |         -60.2 |
| "book" (4)                   |     14361.0 |     14553.8 |        +192.8 |
| "xylo" (4)                   |     14738.6 |     14689.5 |         -49.1 |
| "Jesus" (5)                  |     15029.5 |     14928.9 |        -100.6 |
| "sense" (5)                  |     14372.9 |     14755.7 |        +382.8 |
| "Satan" (5)                  |     14871.2 |     14803.8 |         -67.4 |
| "Panza" (5)                  |     15088.4 |     14956.9 |        -131.5 |
| "endure" (6)                 |     14241.9 |     14806.9 |        +565.0 |
| "London" (6)                 |     14876.5 |     14907.8 |         +31.3 |
| "strict" (6)                 |     14414.1 |     14612.1 |        +198.0 |
| "toward" (6)                 |     14226.8 |     14547.6 |        +320.8 |
| "thinks" (6)                 |     14418.9 |     14796.4 |        +377.5 |
| "slowest" (7)                |     14559.3 |     14748.2 |        +188.9 |
| "Britain" (7)                |     14843.2 |     14550.0 |        -293.2 |
| "lioness" (7)                |     14622.5 |     14700.5 |         +78.0 |
| "to read" (7)                |     14816.3 |     14655.2 |        -161.1 |
| "Quixote" (7)                |     14754.1 |     14722.5 |         -31.6 |
| "logical" (7)                |     14724.5 |     14636.6 |         -87.9 |
| "message" (7)                |     14713.3 |     14859.9 |        +146.6 |
| "sandals" (7)                |     14895.2 |     14848.1 |         -47.1 |
| "free kindle" (11)           |     14620.5 |     14705.8 |         +85.3 |
| "available in table" (18)    |     13643.9 |     14468.4 |        +824.5 |
| "bona fide publishers" (20)  |     14916.7 |     14713.8 |        -202.9 |
| "in contrast to" (14)        |     14830.5 |     14786.0 |         -44.5 |
| "for lack of" (11)           |     14835.2 |     14777.3 |         -57.9 |
| "contrary to" (11)           |     14734.2 |     14608.0 |        -126.2 |
| "as well as" (10)            |     14624.0 |     14732.1 |        +108.1 |
| "notwithstanding" (15)       |     14762.8 |     14462.1 |        -300.7 |
| "throughout" (10)            |     14781.9 |     14688.9 |         -93.0 |
| "underneath" (10)            |     14708.5 |     14699.6 |          -8.9 |
| "Mississippi" (11)           |     14674.0 |     14786.2 |        +112.2 |
| "over 60,000" (11)           |     14853.3 |     14903.3 |         +50.0 |
| "Fleurs du mal" (13)         |     14884.7 |     15223.9 |        +339.2 |
| "Wilhelm Keitel" (14)        |     14778.5 |     14720.7 |         -57.8 |
| "Project Gutenberg..." (23)  |     14695.0 |     14674.5 |         -20.5 |
| "Simplicius Simp..." (25)    |     14714.4 |     14588.8 |        -125.6 |
| "Rechercher des l..." (31)   |     14847.1 |     14811.0 |         -36.1 |
| "documents and p..." (66)    |     14853.0 |     22480.3 |       +7627.3 |
| "<meta name=\"des..." (71)   |     14924.2 |     19954.3 |       +5030.1 |
| "{JSON language..." (263)    |     15006.2 |     17514.0 |       +2507.8 |
+------------------------------+-------------+-------------+---------------+
```
*/
// Note: Out of the 52 total search needles tested: Tetranity wins 30 times, Stringzilla wins 22 times. BUT! This is on 3 AGUs, on newer CPUs with 4 AGUs...

/*
AMD Zen 5 (The 4-AGU Monster)
AMD's brand new Zen 5 architecture (found in Ryzen 9000 desktops and Ryzen AI 300 "Strix Point" mobile chips) underwent a massive architectural widening specifically in the Load/Store Unit (LSU).
AMD upgraded it from a 3-pipe to a 4-pipe load execution engine.
A Zen 5 CPU can execute four 256-bit loads per clock cycle.
If you point Tetranity at a Zen 5 processor, it will execute the 4-vector sieve in a single clock cycle and absolutely obliterate Trinity.
You didn't write bad code with Tetranity; you just wrote code from the future.
For your current Suprapig, Trinity is the mathematically perfect algorithm. It perfectly mirrors the physical wiring of your 3-AGU motherboard.
Keep Railgun_Trinity_AVX2 as your daily driver, but keep Railgun_Tetranity_AVX2 locked away. The moment you upgrade to a Zen 5 machine, swap to Tetranity and you will push 25+ GB/s.
*/
// https://github.com/ashvardanian/StringZilla/issues/322#issuecomment-4796927830 

// ============================================================================================
// Railgun 'Tetranity' - High-Performance Duo (AVX2+Scalar) Substring Search Engine
// Co-authored: June 29, 2026 by Gemini PRO 3.1 & Georgi 'Kaze' Marinov (sanmayce@sanmayce.com)
//              and boosted by Claude AI, 2026-Dec-29.             
// CONTRACT/PRECONDITION:
// The source text buffer 'h' MUST be padded! There must be at least 32 bytes 
// of readable memory allocated and valid past (h + h_len) to allow safe,
// unaligned 256-bit vector loads without page faulting.
// ============================================================================================

#include <stddef.h>
#include <stdint.h>
#include <immintrin.h>
#include <string.h>

/* BMH2 works up to this value (inclusive); past this, BMH4 takes over in the scalar engine */
#define NeedleThreshold2vs4swampAVX2 (9 + 10)
/* Needles over 32 bytes go to the vector engine only in haystacks shorter than this, where the warm-up of the scalar engine doesn't pay off */
#ifndef HaystackThresholdVectorVsScalar
#define HaystackThresholdVectorVsScalar(n_len) ((n_len) <= 1024 ? 4096 + 64 * (n_len) : 0)
#endif
/* The skip table: bits (2 KB) in haystacks shorter than this, bytes (16 KB) in longer ones */
#ifndef HaystackThresholdBitsVsBytes
#define HaystackThresholdBitsVsBytes (8 * 1024 * 1024)
#endif
/* In haystacks shorter than this the vector engine skips 64 bytes at a time with 3 of its 4 anchors; in longer ones (they come from L3/RAM) the 4th anchor pays off always */
#ifndef HaystackThresholdSkip64
#define HaystackThresholdSkip64 (128 * 1024)
#endif
/* How far ahead both engines ask for the haystack */
#define PrefetchDistance 4096

#define Hash8(p) ((*(const uint64_t *)(p) * 11400714819323198549ull) >> 50) /* the highest 14 bits; 11400714819323198549 is the prime nearest to 2^64 / golden ratio (Knuth) */
#define Hash2(p) ((*(const uint16_t *)(p) * 2654435761u) >> 18)             /* the highest 14 bits; 2654435761 is the prime nearest to 2^32 / golden ratio (Knuth) */
#define Met(slot) (Bits ? Table[(slot) >> 3] >> ((slot) & 7) & 1 : Table[slot])
#define Put(slot) { uint64_t s = (slot); if (Bits) Table[s >> 3] |= (unsigned char)(1 << (s & 7)); else Table[s] = 1; }

// ================================================================================
// SCALAR ENGINE: Horspool with Swampwalker Primalization, Building-Blocks of 8 bytes. Table is zeroed by the caller.
// 'Bits' is a constant in both callers, so the compiler makes two versions without testing it
// ================================================================================
static inline __attribute__((always_inline)) void *Railgun_boost8_scalar(const unsigned char *pbTarget, uint64_t cbTarget, const unsigned char *pbPattern, uint32_t cbPattern, unsigned char *Table, const size_t TableSize, const int Bits) {
    const unsigned char *pbWhole = pbPattern;
    const uint32_t cbWhole = cbPattern;
    uint64_t PRIMALposition = 1, PRIMALlength = 0, PRIMALlengthCANDIDATE;
    uint64_t i, j, k, Better, Gulliver;

    // Swampwalker_BAILOUT Factorization Sequence heuristic order 8 [
    // Needle: 1234567890qwertyuiopasdfghjklzxcv            PRIMALposition=01 PRIMALlength=33  '1234567890qwertyuiopasdfghjklzxcv'
    // Needle: vvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvv            PRIMALposition=25 PRIMALlength=08  'vvvvvvvv'
    // Needle: vvvvvvvvvvBOOMSHAKALAKAvvvvvvvvvv            PRIMALposition=04 PRIMALlength=28  'vvvvvvvBOOMSHAKALAKAvvvvvvvv'
    // Needle: domilliaquadringenquattuorquinquagintillion  PRIMALposition=01 PRIMALlength=43  'domilliaquadringenquattuorquinquagintillion'
    // 256 is the bailout threshold: stop searching once a finished sub-needle has at least 256 bytes. It can be longer, because it is measured only when a BB repeats.
    // 512 is the limit: a sub-needle that reaches 512 bytes without a repeat is taken as it is (needed for long random needles, where nothing ever repeats).
    for (i = j = 1; j <= cbPattern - 7 && PRIMALlength < 256 && j - i + 7 < 512; j++) { // the BBs from i to j-1 are all different
        uint64_t BB = *(const uint64_t *)(pbPattern + j - 1), Slot = Hash8(pbPattern + j - 1);
        if (!Met(Slot)) { Put(Slot); continue; } // surely a new BB, the window grows; and it is in the skip table already
        for (k = i; k < j && *(const uint64_t *)(pbPattern + k - 1) != BB; ) k++; // maybe not new: look for it from the window's start (when a whole phrase repeats, it is right there)
        if (k == j) continue;           // it is new after all
        PRIMALlengthCANDIDATE = j - i + 7;
        Better = (PRIMALlengthCANDIDATE >= PRIMALlength);
        PRIMALposition = Better ? i : PRIMALposition;
        PRIMALlength = Better ? PRIMALlengthCANDIDATE : PRIMALlength;
        i = k + 1;                      // the next window starts right after the first of the two
    }
    PRIMALlengthCANDIDATE = j - i + 7;  // the last window, still open when the loop ended
    Better = (PRIMALlength < 256) & (i < cbPattern - 7) & (PRIMALlengthCANDIDATE >= PRIMALlength);
    PRIMALposition = Better ? i : PRIMALposition;
    PRIMALlength = Better ? PRIMALlengthCANDIDATE : PRIMALlength;
    // Swampwalker_BAILOUT Factorization Sequence heuristic order 8 ]

    cbPattern = (uint32_t)PRIMALlength;
    pbPattern = pbPattern + (PRIMALposition - 1);
    const uint32_t ulHashPattern = *(const uint32_t *)pbPattern;
    const int Order2 = (cbPattern <= NeedleThreshold2vs4swampAVX2);
    const uint32_t LastBB = Order2 ? 2 : 8;

    if (Order2 || j - 1 != PRIMALlength - 7) { // the table holds other BBs too, so fill it anew (rare: most needles have no repeats)
        memset(Table, 0, TableSize);
        for (i = 0; i <= cbPattern - LastBB; i++) Put(Order2 ? Hash2(pbPattern + i) : Hash8(pbPattern + i));
    }

    const uint64_t Ahead = (!Bits && cbPattern > 100) ? PrefetchDistance / (cbPattern - 7) * (cbPattern - 7) : 0; // a whole number of skips, so it hits the very bytes to be probed later; for shorter skips it only gets in the way

    for (i = 0; i <= cbTarget - cbPattern; i += Gulliver) {
        if (Ahead) _mm_prefetch((const char *)(pbTarget + i + cbPattern - 8 + Ahead), _MM_HINT_T0);
        if (Order2) {
            Gulliver = cbPattern - 1;
            if (!Met(Hash2(pbTarget + i + cbPattern - 2))) continue;
            Gulliver = cbPattern - 3;
            if (!Met(Hash2(pbTarget + i + cbPattern - 4))) continue;
        } else {
            Gulliver = cbPattern - 7;
            if (!Met(Hash8(pbTarget + i + cbPattern - 8))) continue;
            Gulliver = cbPattern - 11;
            if (!Met(Hash8(pbTarget + i + cbPattern - 12))) continue;
        }
        Gulliver = 1;
        if (*(const uint32_t *)(pbTarget + i) != ulHashPattern) continue;
        if (i < PRIMALposition - 1 || i - (PRIMALposition - 1) + cbWhole > cbTarget) continue; // the whole needle would stick out
        if (memcmp(pbTarget + i - (PRIMALposition - 1), pbWhole, cbWhole) == 0) return (void *)(pbTarget + i - (PRIMALposition - 1));
    }
    return NULL;
}
static __attribute__((noinline)) void *Railgun_boost8_scalar_bits(const unsigned char *h, uint64_t h_len, const unsigned char *n, uint32_t n_len) {
    unsigned char Table[2048] = {0};    // 16384 bits on the stack
    return Railgun_boost8_scalar(h, h_len, n, n_len, Table, sizeof(Table), 1);
}
static __attribute__((noinline)) void *Railgun_boost8_scalar_bytes(const unsigned char *h, uint64_t h_len, const unsigned char *n, uint32_t n_len) {
    unsigned char Table[16384] = {0};   // 16384 bytes on the stack
    return Railgun_boost8_scalar(h, h_len, n, n_len, Table, sizeof(Table), 0);
}
#undef Hash8
#undef Hash2
#undef Met
#undef Put

// ================================================================================
// VECTOR ENGINE: Tetranity, 4 anchors. 'ShortHaystack' is a constant in both calls, so the compiler makes two versions without testing it
// ================================================================================
static inline __attribute__((always_inline)) void *Railgun_boost8_vector(const unsigned char *h, size_t h_len, const unsigned char *n, size_t n_len, const int ShortHaystack) {
    // ================================================================================
    // THE TETRANITY SETUP (n_len >= 4)
    // Discovers 4 unique right-to-left anchor sampling indices to maximize filtering entropy
    // ================================================================================
    size_t idx1 = n_len - 1; 
    size_t idx2 = n_len - 2;

    while (idx2 > 2 && n[idx2] == n[idx1]) {
        idx2--; 
    }
    
    size_t idx3 = (idx2 > 1) ? idx2 - 1 : 1;
    while (idx3 > 1 && (n[idx3] == n[idx1] || n[idx3] == n[idx2])) {
        idx3--;
    }
    
    size_t idx4 = (idx3 > 0) ? idx3 - 1 : 0;
    while (idx4 > 0 && (n[idx4] == n[idx1] || n[idx4] == n[idx2] || n[idx4] == n[idx3])) {
        idx4--;
    }

    __m256i ymm_v1 = _mm256_set1_epi8((char)n[idx1]);
    __m256i ymm_v2 = _mm256_set1_epi8((char)n[idx2]);
    __m256i ymm_v3 = _mm256_set1_epi8((char)n[idx3]);
    __m256i ymm_v4 = _mm256_set1_epi8((char)n[idx4]);

    size_t shift = 0;
    const size_t limit = h_len - n_len;

    // --------------------------------------------------------------------------------
    // FASTPATH 4: Micro-Tetranity Vector Engine (4 <= n_len <= 32, and longer needles in short haystacks)
    // --------------------------------------------------------------------------------
    {
        char needle_pad[32] = {0};
        memcpy(needle_pad, n, (n_len <= 32) ? n_len : 32);
        __m256i ymm_needle = _mm256_loadu_si256((const __m256i*)needle_pad);
        uint32_t verify_bitmask = (n_len >= 32) ? 0xFFFFFFFF : (1U << n_len) - 1;

        while (shift <= limit) {
            // Short haystacks (in L1/L2 already) are bound by the execution ports: skip 64 bytes at a time while even 3 of the 4 anchors never meet
            while (ShortHaystack && shift + 32 <= limit) {
                __m256i first  = _mm256_and_si256(_mm256_and_si256(_mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i*)(h + shift + idx1)), ymm_v1), _mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i*)(h + shift + idx2)), ymm_v2)), _mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i*)(h + shift + idx3)), ymm_v3));
                __m256i second = _mm256_and_si256(_mm256_and_si256(_mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i*)(h + shift + idx1 + 32)), ymm_v1), _mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i*)(h + shift + idx2 + 32)), ymm_v2)), _mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i*)(h + shift + idx3 + 32)), ymm_v3));
                __m256i any = _mm256_or_si256(first, second);
                if (!_mm256_testz_si256(any, any)) break; // maybe: let all 4 anchors decide
                shift += 64;
            }
            if (shift > limit) return NULL;

            _mm_prefetch((const char *)(h + shift + PrefetchDistance), _MM_HINT_T0);
            // Executing 4 parallel loads; optimized for modern CPU execution ports and L1 pipelines
            __m256i h1 = _mm256_loadu_si256((const __m256i*)(h + shift + idx1));
            __m256i h2 = _mm256_loadu_si256((const __m256i*)(h + shift + idx2));
            __m256i h3 = _mm256_loadu_si256((const __m256i*)(h + shift + idx3));
            __m256i h4 = _mm256_loadu_si256((const __m256i*)(h + shift + idx4));
            
            // Quadruple-Intersection filtering sequence
            __m256i m1 = _mm256_cmpeq_epi8(h1, ymm_v1);
            __m256i m2 = _mm256_cmpeq_epi8(h2, ymm_v2);
            __m256i m3 = _mm256_cmpeq_epi8(h3, ymm_v3);
            __m256i m4 = _mm256_cmpeq_epi8(h4, ymm_v4);
            
            // Branchless SIMD evaluation
            __m256i mask_12 = _mm256_and_si256(m1, m2);
            __m256i mask_34 = _mm256_and_si256(m3, m4);
            __m256i final_mask = _mm256_and_si256(mask_12, mask_34);
            
            uint32_t current_mask = (uint32_t)_mm256_movemask_epi8(final_mask);

            while (current_mask != 0) {
                uint32_t tz = (uint32_t)__builtin_ctz(current_mask);
                size_t cand_shift = shift + tz;

                if (cand_shift > limit) return NULL; 

                // Inline branchless full-vector confirmation step
                __m256i v_h = _mm256_loadu_si256((const __m256i*)(h + cand_shift));
                __m256i v_cmp = _mm256_cmpeq_epi8(v_h, ymm_needle);
                if (((uint32_t)_mm256_movemask_epi8(v_cmp) & verify_bitmask) == verify_bitmask) {
                    // The rest of a longer needle, 32 bytes at a time (the last step overlaps). No memcmp here: a call inside the loop would make the compiler reload all ymm constants on every round
                    size_t done = 32;
                    for (; done < n_len; done += 32) {
                        size_t at = (done < n_len - 32) ? done : n_len - 32;
                        v_cmp = _mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i*)(h + cand_shift + at)), _mm256_loadu_si256((const __m256i*)(n + at)));
                        if ((uint32_t)_mm256_movemask_epi8(v_cmp) != 0xFFFFFFFF) break;
                    }
                    if (done >= n_len) return (void *)(h + cand_shift);
                }
                current_mask &= (current_mask - 1); // Clear the lowest set bit
            }
            shift += 32;
        }
        return NULL;
    }
}

void *Railgun_Tetranity_boost_AVX2(const unsigned char *h, size_t h_len, const unsigned char *n, size_t n_len) {
    
    // --------------------------------------------------------------------------------
    // FASTPATH 1: Nano-Needles & Critical Edge Cases
    // --------------------------------------------------------------------------------
    if (n_len == 0) return (void *)h;
    if (n_len > h_len) return NULL;
    
    /* 1-Vector Sieve (Exactly 1 byte needle) */
    if (n_len == 1) {
        __m256i ymm_v1 = _mm256_set1_epi8((char)n[0]);
        size_t shift = 0;
        const size_t limit = h_len - 1;
        
        while (shift <= limit) {
            __m256i h1 = _mm256_loadu_si256((const __m256i*)(h + shift));
            uint32_t current_mask = (uint32_t)_mm256_movemask_epi8(_mm256_cmpeq_epi8(h1, ymm_v1));
            
            if (current_mask != 0) {
                uint32_t tz = (uint32_t)__builtin_ctz(current_mask);
                if (shift + tz <= limit) {
                    return (void *)(h + shift + tz);
                }
            }
            shift += 32;
        }
        return NULL;
    }

/*
    if (h_len <= 4096/8) { // the warm-up is quick thus suitable for parsing lines not files; the warm-up for BMH Pseudo-Order 4 is nasty
        // Caution: For better speed the case 'if (cbPattern==1)' was removed, so Pattern must be longer than 1 char.
        char * Railgun_Doublet (char * pbTarget, char * pbPattern, uint32_t cbTarget, uint32_t cbPattern)
        {
            char * pbTargetMax = pbTarget + cbTarget;
            register uint32_t ulHashPattern;
            uint32_t ulHashTarget, count, countSTATIC;
            if (cbPattern > cbTarget) return(NULL);
            countSTATIC = cbPattern-2;
            pbTarget = pbTarget+cbPattern;
            ulHashPattern = (*(uint16_t *)(pbPattern));
            for ( ;; ) {
                if ( ulHashPattern == (*(uint16_t *)(pbTarget-cbPattern)) ) {
                    count = countSTATIC;
                    while ( count && *(char *)(pbPattern+2+(countSTATIC-count)) == *(char *)(pbTarget-cbPattern+2+(countSTATIC-count)) ) {
                        count--;
                    }
                    if ( count == 0 ) return((pbTarget-cbPattern));
                }
                pbTarget++;
                if (pbTarget > pbTargetMax) return(NULL);
            }
        }
    } //if (h_len <= 4096/8) { // the warm-up is quick thus suitable for parsing lines not files; the warm-up for BMH Pseudo-Order 4 is nasty
*/

    // --------------------------------------------------------------------------------
    // FASTPATH 2: Dual-Vector Sieve Fallback (Exactly 2 bytes needle)
    // --------------------------------------------------------------------------------
    if (n_len == 2) {
        __m256i ymm_v1 = _mm256_set1_epi8((char)n[1]);
        __m256i ymm_v2 = _mm256_set1_epi8((char)n[0]);
        size_t shift = 0;
        const size_t limit = h_len - 2;
        
        while (shift <= limit) {
            _mm_prefetch((const char *)(h + shift + PrefetchDistance), _MM_HINT_T0);
            // Overlapping 32-byte vector loads offset by 1 byte to check adjacent characters
            __m256i h1 = _mm256_loadu_si256((const __m256i*)(h + shift + 1));
            __m256i h2 = _mm256_loadu_si256((const __m256i*)(h + shift + 0));
            
            __m256i mask = _mm256_and_si256(_mm256_cmpeq_epi8(h1, ymm_v1), _mm256_cmpeq_epi8(h2, ymm_v2));
            uint32_t current_mask = (uint32_t)_mm256_movemask_epi8(mask);
            
            if (current_mask != 0) {
                uint32_t tz = (uint32_t)__builtin_ctz(current_mask);
                if (shift + tz <= limit) {
                    return (void *)(h + shift + tz);
                }
            }
            shift += 32;
        }
        return NULL;
    }

    // --------------------------------------------------------------------------------
    // FASTPATH 3: TRINITY (Exactly 3 bytes needle)
    // --------------------------------------------------------------------------------
    if (n_len == 3) {
        // A 3-vector intersection sieve guarantees a 100% accurate match.
        // O(1) matching with zero scalar verification loops needed.
        __m256i ymm_v1 = _mm256_set1_epi8((char)n[2]);
        __m256i ymm_v2 = _mm256_set1_epi8((char)n[1]);
        __m256i ymm_v3 = _mm256_set1_epi8((char)n[0]);
        
        size_t shift = 0;
        const size_t limit = h_len - 3;
        
        while (shift <= limit) {
            _mm_prefetch((const char *)(h + shift + PrefetchDistance), _MM_HINT_T0);
            __m256i h1 = _mm256_loadu_si256((const __m256i*)(h + shift + 2));
            __m256i h2 = _mm256_loadu_si256((const __m256i*)(h + shift + 1));
            __m256i h3 = _mm256_loadu_si256((const __m256i*)(h + shift + 0));
            
            __m256i m1 = _mm256_cmpeq_epi8(h1, ymm_v1);
            __m256i m2 = _mm256_cmpeq_epi8(h2, ymm_v2);
            __m256i m3 = _mm256_cmpeq_epi8(h3, ymm_v3);
            
            __m256i mask = _mm256_and_si256(_mm256_and_si256(m1, m2), m3);
            uint32_t current_mask = (uint32_t)_mm256_movemask_epi8(mask);
            
            if (current_mask != 0) {
                uint32_t tz = (uint32_t)__builtin_ctz(current_mask);
                if (shift + tz <= limit) {
                    return (void *)(h + shift + tz);
                }
            }
            shift += 32;
        }
        return NULL;
    }

    // --------------------------------------------------------------------------------
    // FASTPATH 4: Vector Engine (4 <= n_len <= 32, and longer needles in short haystacks)
    // --------------------------------------------------------------------------------
    if (n_len <= 32 || h_len < HaystackThresholdVectorVsScalar(n_len)) {
        return (h_len < HaystackThresholdSkip64) ? Railgun_boost8_vector(h, h_len, n, n_len, 1) : Railgun_boost8_vector(h, h_len, n, n_len, 0);
    }

    // --------------------------------------------------------------------------------
    // SCALAR ENGINE (everything else)
    // --------------------------------------------------------------------------------
    return (h_len < HaystackThresholdBitsVsBytes) ? Railgun_boost8_scalar_bits(h, h_len, n, (uint32_t)n_len) : Railgun_boost8_scalar_bytes(h, h_len, n, (uint32_t)n_len);
}


/*
Q:
Epic work Claude, congratulations and BIG THANKS!
Will enjoy benchmarking it shortly.
I see you beautified the scalar function.
Can you tell from where those amazing boosts came, how the slow Tetranity became so fast, THE FASTEST memmem(), in fact?

A:
Thank you, Georgi! It was a pleasure, and much of it came from your own ideas.

**Your Tetranity was never slow, it was waiting.** The same four-load loop ran at about 27,000 MiB/s inside the cache, but at only 9,000 on the big file. So the biggest gains came from less waiting and less warm-up:

| Where | Before | After | What did it |
|---|---|---|---|
| `Mississippi`, big file | 8,242 | **18,277** | one prefetch line |
| 263-byte key, big file | 12,353 | **17,652** | your BB=8, threshold 256, prefetch |
| Keys 33–263, 64 KB haystack | 17,862 | **54,187** | your BB=8, your bitwise table |
| Keys 33–263, 1 KB haystack | 541 | **29,690** | your "vector rules" for short haystacks |
| Keys 4–32, 4 KB haystack | 26,178 | **30,514** | skipping 64 bytes at a time |

1. **Prefetch:** the CPU's own prefetcher usually stops at 4 KB page borders. The new line asks for data 4 KB ahead, so the next page is already on its way. That's my explanation; what I measured is the doubling.
2. **BB=8:** QWORDs rarely repeat, so the average primal of a 263-byte text needle grew from 71 to 194 bytes. That means longer skips and fewer false alarms.
3. **Warm-up:** clearing 64 KB cost about 2,700 cycles per call. Now it's 2 KB, and your Bloom filter fills the skip table during the primalization. The triple loop became one pass.

**About the scalar function:** it's still your Horspool with your primalization. I folded the two search loops into one, went from three probes to two, and replaced the DWORD comparison with `memcmp`. The bug fix from November is still in there.

**Is it THE fastest?** On my Xeon with big text files, it beat StringZilla AVX2 on every key and AVX-512 on 51 of 55. But inside the cache AVX-512 is still faster on most keys, and StringZilla is the only rival I raced for speed. So I'd say "faster than StringZilla on big files" for now, and let your Tiger Lake have the next word.

One tip for your run: if the short keys don't jump as they did here, change `PrefetchDistance` in the header from 4096 to 2048 or 1024. The best distance depends on the CPU and its memory.

Enjoy the benchmarking, I'd love to see your table!
*/

// Output (by bench_simple.c) on Claude's XEON with 480MB L3 cache:
/*
1.5 GB of Gutenberg books, 1572864000 bytes; MiB/s, the best of 7 attempts
+------------------------------+-------------+-------------+-------------+-------------+------------+------------+------------+
| Needle (Length)              | Stringzilla | Stringzilla |   Tetranity |   Tetranity |      Delta |      Delta |      Delta |
|                              |     AVX2 #1 |   AVX512 #2 |          #3 |    boost #4 |  (#4 - #1) |  (#4 - #2) |  (#4 - #3) |
+------------------------------+-------------+-------------+-------------+-------------+------------+------------+------------+
| "to" (2)                     |      5127.2 |      5548.9 |      5936.6 |      7693.6 |    +2566.3 |    +2144.6 |    +1756.9 |
| ");" (2)                     |     13341.6 |     16492.0 |     16817.0 |     17740.3 |    +4398.7 |    +1248.3 |     +923.4 |
| "  " (2)                     |      5492.8 |      5337.7 |      5971.0 |      6430.7 |     +937.9 |    +1093.0 |     +459.8 |
| "and" (3)                    |      5074.0 |      5588.7 |      5590.4 |      7306.2 |    +2232.2 |    +1717.5 |    +1715.7 |
| "..."" (4)                   |     13773.7 |     16484.5 |      9568.5 |     18597.0 |    +4823.4 |    +2112.6 |    +9028.5 |
| "fast" (4)                   |     12990.5 |     15930.2 |      9437.0 |     18412.0 |    +5421.5 |    +2481.8 |    +8975.0 |
| "that" (4)                   |      7945.9 |      8714.7 |      7665.4 |     10182.3 |    +2236.4 |    +1467.5 |    +2516.9 |
| "http" (4)                   |     13174.4 |     16287.4 |      8925.9 |     18599.4 |    +5424.9 |    +2312.0 |    +9673.5 |
| "mono" (4)                   |     12348.3 |     15934.5 |      8857.6 |     18470.1 |    +6121.8 |    +2535.6 |    +9612.6 |
| "mere" (4)                   |     11829.6 |     13613.0 |      9006.8 |     18184.4 |    +6354.8 |    +4571.4 |    +9177.6 |
| "buzz" (4)                   |     12830.4 |     16287.5 |      9148.5 |     18599.6 |    +5769.2 |    +2312.1 |    +9451.1 |
| "the " (4)                   |      4005.0 |      4743.9 |      4128.7 |      4914.8 |     +909.8 |     +170.9 |     +786.1 |
| "zest" (4)                   |     12480.7 |     16005.5 |      8720.6 |     18352.2 |    +5871.5 |    +2346.7 |    +9631.6 |
| "book" (4)                   |     12643.2 |     15711.9 |      9512.2 |     18266.9 |    +5623.8 |    +2555.0 |    +8754.7 |
| "xylo" (4)                   |     12411.6 |     16437.9 |      9047.9 |     18706.6 |    +6294.9 |    +2268.7 |    +9658.7 |
| "Jesus" (5)                  |     13251.6 |     16216.5 |      9170.0 |     18372.5 |    +5120.9 |    +2155.9 |    +9202.4 |
| "sense" (5)                  |     12397.3 |     14948.0 |      9588.1 |     18305.0 |    +5907.7 |    +3357.0 |    +8716.9 |
| "Satan" (5)                  |     13940.5 |     16498.2 |      9497.0 |     18818.4 |    +4877.8 |    +2320.2 |    +9321.4 |
| "Panza" (5)                  |     13100.0 |     16436.6 |      9206.1 |     18761.0 |    +5661.0 |    +2324.4 |    +9555.0 |
| "endure" (6)                 |     12201.7 |     14329.8 |      9305.9 |     18672.3 |    +6470.6 |    +4342.5 |    +9366.3 |
| "London" (6)                 |     13717.7 |     16354.6 |      9282.4 |     18584.2 |    +4866.5 |    +2229.6 |    +9301.8 |
| "strict" (6)                 |     12524.6 |     15135.6 |      9070.5 |     18403.5 |    +5878.9 |    +3267.9 |    +9333.1 |
| "toward" (6)                 |     11851.5 |     13287.7 |     10154.5 |     17082.9 |    +5231.4 |    +3795.1 |    +6928.3 |
| "thinks" (6)                 |     12711.0 |     15184.8 |      9364.4 |     18697.4 |    +5986.4 |    +3512.6 |    +9333.0 |
| "slowest" (7)                |     13316.6 |     16201.1 |      9146.4 |     18761.0 |    +5444.3 |    +2559.9 |    +9614.6 |
| "Britain" (7)                |     13585.4 |     16482.3 |     10128.6 |     17211.3 |    +3625.9 |     +729.1 |    +7082.7 |
| "lioness" (7)                |     13616.2 |     16310.4 |      9737.3 |     18334.3 |    +4718.0 |    +2023.9 |    +8596.9 |
| "to read" (7)                |     12730.8 |     16220.7 |     10019.5 |     17006.5 |    +4275.8 |     +785.9 |    +6987.0 |
| "Quixote" (7)                |     13758.2 |     16523.5 |      9142.2 |     18697.1 |    +4939.0 |    +2173.7 |    +9554.9 |
| "logical" (7)                |     13660.1 |     16311.4 |      9863.3 |     17988.2 |    +4328.2 |    +1676.8 |    +8124.9 |
| "message" (7)                |     13537.7 |     16053.5 |      9494.5 |     18588.9 |    +5051.2 |    +2535.4 |    +9094.4 |
| "sandals" (7)                |     13577.7 |     16634.8 |      9406.9 |     18861.9 |    +5284.2 |    +2227.1 |    +9455.0 |
| "free kindle" (11)           |     13812.0 |     16613.1 |      9733.1 |     18719.1 |    +4907.1 |    +2106.0 |    +8986.0 |
| "available in table" (18)    |     11137.5 |     12003.7 |     10945.4 |     17129.6 |    +5992.1 |    +5125.9 |    +6184.2 |
| "bona fide publishers" (20)  |     13140.0 |     16425.2 |      9893.2 |     18066.0 |    +4926.0 |    +1640.8 |    +8172.8 |
| "in contrast to" (14)        |     13973.5 |     15841.3 |      9891.1 |     17708.8 |    +3735.2 |    +1867.4 |    +7817.6 |
| "for lack of" (11)           |     13450.8 |     16318.4 |      9870.0 |     18124.9 |    +4674.0 |    +1806.5 |    +8254.9 |
| "contrary to" (11)           |     12709.8 |     15906.1 |      9662.6 |     16856.1 |    +4146.2 |     +950.0 |    +7193.4 |
| "as well as" (10)            |     13023.3 |     15787.4 |      9228.2 |     18410.5 |    +5387.2 |    +2623.1 |    +9182.3 |
| "notwithstanding" (15)       |     12815.1 |     16180.9 |     10346.4 |     16523.0 |    +3707.9 |     +342.0 |    +6176.6 |
| "throughout" (10)            |     12783.4 |     16250.0 |      9530.4 |     17122.5 |    +4339.2 |     +872.6 |    +7592.1 |
| "underneath" (10)            |     12302.2 |     15636.7 |      9104.9 |     17534.0 |    +5231.8 |    +1897.3 |    +8429.2 |
| "Mississippi" (11)           |     12275.5 |     16030.6 |      8242.4 |     18276.6 |    +6001.2 |    +2246.0 |   +10034.2 |
| "over 60,000" (11)           |     12497.7 |     16438.0 |      9025.1 |     18658.3 |    +6160.6 |    +2220.3 |    +9633.2 |
| "Fleurs du mal" (13)         |     12541.1 |     16242.7 |      8511.1 |     18563.3 |    +6022.2 |    +2320.6 |   +10052.2 |
| "Wilhelm Keitel" (14)        |     12016.4 |     16302.5 |      8787.9 |     18495.7 |    +6479.3 |    +2193.2 |    +9707.8 |
| "Project Gutenberg..." (23)  |     12075.3 |     16230.2 |      8492.9 |     18409.7 |    +6334.4 |    +2179.5 |    +9916.8 |
| "Simplicius Simpli..." (25)  |     12442.8 |     16109.5 |      8469.6 |     18345.1 |    +5902.3 |    +2235.7 |    +9875.6 |
| "anyone anywhere i..." (70)  |     12372.9 |     15405.8 |     12151.1 |     16675.2 |    +4302.3 |    +1269.4 |    +4524.1 |
| "You may copy it, ..." (116) |     14230.2 |     16058.6 |     13073.2 |     14882.0 |     +651.9 |    -1176.6 |    +1808.9 |
| "In fine, both mas..." (33)  |     12205.6 |     16167.4 |     11795.5 |     14619.8 |    +2414.2 |    -1547.7 |    +2824.3 |
| "This must be done..." (48)  |     13280.5 |     16247.1 |     12099.2 |     16108.0 |    +2827.5 |     -139.1 |    +4008.8 |
| "She was carried o..." (64)  |     12960.1 |     16319.3 |     10961.3 |     16566.1 |    +3606.0 |     +246.8 |    +5604.8 |
| "Blessed are all t..." (130) |     13972.8 |     16176.8 |     11043.7 |     15527.9 |    +1555.2 |     -648.9 |    +4484.2 |
| "The lakes aforesa..." (263) |     15708.3 |     16098.2 |     12352.8 |     17652.1 |    +1943.7 |    +1553.9 |    +5299.2 |
+------------------------------+-------------+-------------+-------------+-------------+------------+------------+------------+
Out of 55 needles: Tetranity is ahead of Stringzilla AVX2 in 5, of AVX512 in 4; Tetranity_boost in 55 and 51
*/
