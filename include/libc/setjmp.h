#ifndef LIBC_SETJMP_H
#define LIBC_SETJMP_H

#ifdef __cplusplus
extern "C" {
#endif

/* Every field is a word: the game's libpng shows that this struct is only 4-aligned.
 * Each floating-point slot holds a double followed by a paired single.
 */
typedef struct __jmp_buf {
    unsigned long pc;
    unsigned long cr;
    unsigned long sp;
    unsigned long rtoc;
    unsigned long reserved;
    unsigned long gprs[19]; /* r13-r31 */
    unsigned long fprs[18][4]; /* f14-f31 */
    unsigned long fpscr[4];
} jmp_buf[1];
int __setjmp(jmp_buf env);
void longjmp(jmp_buf env, int val);

#define setjmp(env) __setjmp(env)

#ifdef __cplusplus
}
#endif

#endif