
#include <stdint.h>
#include <stddef.h>

#include "kernel/log.h"
#include "kernel/boot.h"

#include "framebuffer/framebuffer.h"
#include "graphics/text.h"
#include "../shell/shell.h"

#define COLOR_BG_R       12
#define COLOR_BG_G       16
#define COLOR_BG_B       28

#define COLOR_PANEL_R    22
#define COLOR_PANEL_G    29
#define COLOR_PANEL_B    45

#define COLOR_WHITE_R    240
#define COLOR_WHITE_G    244
#define COLOR_WHITE_B    255

#define COLOR_MUTED_R    145
#define COLOR_MUTED_G    165
#define COLOR_MUTED_B    190

#define COLOR_GREEN_R    60
#define COLOR_GREEN_G    220
#define COLOR_GREEN_B    140

#define COLOR_CYAN_R     70
#define COLOR_CYAN_G     190
#define COLOR_CYAN_B     245

#define COLOR_ORANGE_R   255
#define COLOR_ORANGE_G   180
#define COLOR_ORANGE_B   70

#define TEXT_SCALE       2

static void draw_text(
    uint64_t x,
    uint64_t y,
    const char *string,
    uint8_t r,
    uint8_t g,
    uint8_t b
)
{
    text_draw_string(
        x, y, string,
        r, g, b,
        COLOR_BG_R, COLOR_BG_G, COLOR_BG_B,
        TEXT_SCALE
    );
}

static void draw_number(
    uint64_t x,
    uint64_t y,
    uint64_t value,
    uint8_t r,
    uint8_t g,
    uint8_t b
)
{
    char buffer[21];
    char reversed[21];

    uint64_t count = 0;

    if (value == 0)
    {
        buffer[0] = '0';
        buffer[1] = '\0';
    }
    else
    {
        while (value > 0 && count < sizeof(reversed))
        {
            reversed[count++] = '0' + (value % 10);
            value /= 10;
        }

        for (uint64_t i = 0; i < count; i++)
            buffer[i] = reversed[count - 1 - i];

        buffer[count] = '\0';
    }

    draw_text(x, y, buffer, r, g, b);
}

static void draw_hex(
    uint64_t x,
    uint64_t y,
    uint64_t value,
    uint8_t r,
    uint8_t g,
    uint8_t b
)
{
    static const char digits[] = "0123456789ABCDEF";

    char buffer[19];

    buffer[0] = '0';
    buffer[1] = 'X';

    for (uint64_t i = 0; i < 16; i++)
    {
        uint64_t shift = (15 - i) * 4;
        buffer[i + 2] = digits[(value >> shift) & 0xF];
    }

    buffer[18] = '\0';

    draw_text(x, y, buffer, r, g, b);
}

static uint64_t get_usable_memory(void)
{
    struct limine_memmap_response *map = boot_get_memmap();

    if (map == 0 || map->entries == 0)
        return 0;

    uint64_t total = 0;

    for (uint64_t i = 0; i < map->entry_count; i++)
    {
        struct limine_memmap_entry *entry = map->entries[i];

        if (entry == 0)
            continue;

        if (entry->type != LIMINE_MEMMAP_USABLE)
            continue;

        if (UINT64_MAX - total < entry->length)
            return UINT64_MAX;

        total += entry->length;
    }

    return total;
}

static void draw_field(
    uint64_t x,
    uint64_t y,
    const char *label,
    const char *value
)
{
    draw_text(
        x, y,
        label,
        COLOR_MUTED_R,
        COLOR_MUTED_G,
        COLOR_MUTED_B
    );

    draw_text(
        x + 250, y,
        value,
        COLOR_WHITE_R,
        COLOR_WHITE_G,
        COLOR_WHITE_B
    );
}
__attribute__((noreturn))
void kernel_main(void)
{
    log_init();

    log_write("\n");
    log_write("================================\n");
    log_write("          KERNEL                \n");
    log_write("================================\n");
    log_write("Architecture: x86-64\n");
    log_write("Boot: SUCCESS\n");

    boot_info_init();

    struct limine_framebuffer *fb = boot_get_framebuffer();

    if (fb == 0 || !framebuffer_init(fb))
    {
        log_write("[FATAL] Framebuffer initialization failed.\n");

        for (;;)
            __asm__ volatile ("cli; hlt");
    }

    log_write("[GFX] Framebuffer driver initialized.\n");

    framebuffer_clear(12, 16, 28);

    /* Header */
    text_draw_string(
        40, 40,
        "!! WELCOME !!",
        255, 255, 255,
        12, 16, 28,
        3
    );

    /* System information */
    text_draw_string(
        40, 100,
        "KERNEL INITIALIZED",
        40, 220, 120,
        12, 16, 28,
        2
    );

    text_draw_string(
        40, 135,
        "X86-64 SYSTEM",
        180, 190, 220,
        12, 16, 28,
        2
    );

    text_draw_string(
        40, 170,
        "FRAMEBUFFER: ACTIVE",
        180, 190, 220,
        12, 16, 28,
        2
    );

    text_draw_string(
        40, 220,
        "GRAPHICS TEST V0.0.4",
        255, 170, 40,
        12, 16, 28,
        2
    );

    log_write("[FONT] Bitmap font renderer initialized.\n");
    log_write("[GFX] Text rendering test completed.\n");

    /* Start interactive kernel shell */
    log_write("[SHELL] Initializing keyboard driver.\n");
    log_write("[SHELL] Starting interactive kernel shell.\n");

    shell_run();
}
