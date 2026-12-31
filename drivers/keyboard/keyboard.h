
#ifndef NYNOS_KEYBOARD_H
#define NYNOS_KEYBOARD_H

void keyboard_init(void);

/*
 *   0       No key available
 *   '\n'    Enter
 *   '\b'    Backspace
 *   other   ASCII character
 */
int keyboard_poll(void);

#endif
