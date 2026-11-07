/* fonts.S - embed Liberation fonts into the binary (works with gcc & clang)
 *
 * Portable across ELF (PS5 payload, Linux host), Mach-O (macOS sim) and
 * PE/COFF (Windows mingw builds):
 *  - .S is preprocessed, so we can key off __MACH__ / _WIN32 / __ELF__.
 *  - Mach-O needs segment-style sections (__TEXT,__const) and prefixes every
 *    C-visible symbol with an underscore; ELF does not.
 *  - PE/COFF uses .rdata with "dr" attributes; the .note.GNU-stack marker
 *    is ELF-only (the @progbits syntax is a hard error on mingw as).
 *  - The ELF branch stays byte-identical to the pre-port file, so the PS5
 *    payload hash is unaffected by this change.
 */

#if defined(__MACH__)
#define SYM(name) _##name
#elif defined(_WIN32) && defined(__i386__)
/* 32-bit PE/COFF decorates C symbols with a leading underscore */
#define SYM(name) _##name
#else
#define SYM(name) name
#endif

#if defined(__MACH__)
.section __TEXT,__const
#elif defined(_WIN32)
.section .rdata,"dr"
#else
.section .rodata
#endif

.balign 16
.global SYM(font_sans_reg_start)
SYM(font_sans_reg_start):
    .incbin "assets/fonts/LiberationSans-Regular.ttf"
.global SYM(font_sans_reg_end)
SYM(font_sans_reg_end):

.balign 16
.global SYM(font_sans_bold_start)
SYM(font_sans_bold_start):
    .incbin "assets/fonts/LiberationSans-Bold.ttf"
.global SYM(font_sans_bold_end)
SYM(font_sans_bold_end):

.balign 16
.global SYM(font_mono_start)
SYM(font_mono_start):
    .incbin "assets/fonts/LiberationMono-Regular.ttf"
.global SYM(font_mono_end)
SYM(font_mono_end):

/* ELF-only: mark the stack as non-executable (no-op on Mach-O / PE) */
#if !defined(__MACH__) && !defined(_WIN32)
.section .note.GNU-stack,"",@progbits
#endif
