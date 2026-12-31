
#include <stdint.h>

#include "keyboard/keyboard.h"

#define PS2_DATA_PORT   0x60
#define PS2_STATUS_PORT 0x64

static int left_shift = 0;
static int right_shift = 0;
static int extended = 0;

static inline uint8_t inb(uint16_t port)
{
    uint8_t value;

    __asm__ volatile (
        "inb %1, %0"
        : "=a"(value)
        : "Nd"(port)
    );

    return value;
}

static const char normal_map[128] = {
    [0x02] = '1',
    [0x03] = '2',
    [0x04] = '3',
    [0x05] = '4',
    [0x06] = '5',
    [0x07] = '6',
    [0x08] = '7',
    [0x09] = '8',
    [0x0A] = '9',
    [0x0B] = '0',
    [0x0C] = '-',
    [0x0D] = '=',
    [0x0E] = '\b',

    [0x10] = 'Q',
    [0x11] = 'W',
    [0x12] = 'E',
    [0x13] = 'R',
    [0x14] = 'T',
    [0x15] = 'Y',
    [0x16] = 'U',
    [0x17] = 'I',
    [0x18] = 'O',
    [0x19] = 'P',

    [0x1A] = '[',
    [0x1B] = ']',
    [0x1C] = '\n',

    [0x1E] = 'A',
    [0x1F] = 'S',
    [0x20] = 'D',
    [0x21] = 'F',
    [0x22] = 'G',
    [0x23] = 'H',
    [0x24] = 'J',
    [0x25] = 'K',
    [0x26] = 'L',

    [0x27] = ';',
    [0x28] = '\'',
    [0x29] = '`',
    [0x2B] = '\\',

    [0x2C] = 'Z',
    [0x2D] = 'X',
    [0x2E] = 'C',
    [0x2F] = 'V',
    [0x30] = 'B',
    [0x31] = 'N',
    [0x32] = 'M',

    [0x33] = ',',
    [0x34] = '.',
    [0x35] = '/',
    [0x39] = ' '
};

static const char shifted_map[128] = {
    [0x02] = '!',
    [0x03] = '@',
    [0x04] = '#',
    [0x05] = '$',
    [0x06] = '%',
    [0x07] = '^',
    [0x08] = '&',
    [0x09] = '*',
    [0x0A] = '(',
    [0x0B] = ')',
    [0x0C] = '_',
    [0x0D] = '+',

    [0x1A] = '{',
    [0x1B] = '}',

    [0x27] = ':',
    [0x28] = '"',
    [0x29] = '~',
    [0x2B] = '|',

    [0x33] = '<',
    [0x34] = '>',
    [0x35] = '?'
};

void keyboard_init(void)
{
    left_shift = 0;
    right_shift = 0;
    extended = 0;

    /*
     * Discard pending controller data.
     * This is a polling driver; interrupts remain disabled.
     */
    while (inb(PS2_STATUS_PORT) & 1)
        (void)inb(PS2_DATA_PORT);
}

int keyboard_poll(void)
{
    uint8_t status = inb(PS2_STATUS_PORT);

    /* Output buffer empty. */
    if (!(status & 1))
        return 0;

    /* Mouse data is not keyboard input. */
    if (status & 0x20)
        return 0;

    uint8_t code = inb(PS2_DATA_PORT);

    if (code == 0xE0)
    {
        extended = 1;
        return 0;
    }

    if (extended)
    {
        extended = 0;
        return 0;
    }

    /* Left and right shift make/break codes. */
    if (code == 0x2A)
    {
        left_shift = 1;
        return 0;
    }

    if (code == 0xAA)
    {
        left_shift = 0;
        return 0;
    }

    if (code == 0x36)
    {
        right_shift = 1;
        return 0;
    }

    if (code == 0xB6)
    {
        right_shift = 0;
        return 0;
    }

    /* Ignore all other key-release codes. */
    if (code & 0x80)
        return 0;

    if (code >= 128)
        return 0;

    int shift = left_shift || right_shift;

    char c = shift ? shifted_map[code] : 0;

    if (c == 0)
        c = normal_map[code];

    return (int)c;
}
