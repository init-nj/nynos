
#include <stdint.h>
#include <stddef.h>

#include "kernel/log.h"
#include "kernel/boot.h"

#include "framebuffer/framebuffer.h"
#include "graphics/text.h"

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

    log_write("\n[NYNOS] KERNEL STARTED\n");

    boot_info_init();

    struct limine_framebuffer *fb = boot_get_framebuffer();

    if (fb == 0 || !framebuffer_init(fb))
    {
        log_write("[FATAL] Framebuffer initialization failed.\n");

        for (;;)
            __asm__ volatile ("cli; hlt");
    }

    log_write("[GFX] Framebuffer initialized.\n");

    framebuffer_clear(
        COLOR_BG_R,
        COLOR_BG_G,
        COLOR_BG_B
    );

    uint64_t usable_bytes = get_usable_memory();
    uint64_t usable_mib = usable_bytes / (1024 * 1024);

    struct limine_memmap_response *map = boot_get_memmap();

    uint64_t region_count = map ? map->entry_count : 0;

    /* Header */

    framebuffer_draw_rect(
        0, 0,
        fb->width, 5,
        COLOR_CYAN_R,
        COLOR_CYAN_G,
        COLOR_CYAN_B
    );

    draw_text(
        40, 30,
        "NYNOS",
        COLOR_WHITE_R,
        COLOR_WHITE_G,
        COLOR_WHITE_B
    );

    draw_text(
        40, 75,
        "KERNEL PROTOTYPE V0.1.0",
        COLOR_CYAN_R,
        COLOR_CYAN_G,
        COLOR_CYAN_B
    );

    draw_text(
        fb->width - 260, 40,
        "SYSTEM ONLINE",
        COLOR_GREEN_R,
        COLOR_GREEN_G,
        COLOR_GREEN_B
    );

    framebuffer_draw_rect(
        40, 120,
        fb->width - 80, 2,
        COLOR_PANEL_R,
        COLOR_PANEL_G,
        COLOR_PANEL_B
    );

    /* System section */

    draw_text(
        40, 150,
        "SYSTEM INFORMATION",
        COLOR_CYAN_R,
        COLOR_CYAN_G,
        COLOR_CYAN_B
    );

    draw_field(40, 195, "ARCHITECTURE", "X86-64");
    draw_field(40, 230, "KERNEL", "NYNOS KINIT V0.1.0");

    draw_field(
        40, 265,
        "BOOTLOADER",
        boot_get_bootloader_name()
    );

    draw_field(
        40, 300,
        "BOOT VERSION",
        boot_get_bootloader_version()
    );

    /* Memory section */

    framebuffer_draw_rect(
        40, 350,
        fb->width - 80, 2,
        COLOR_PANEL_R,
        COLOR_PANEL_G,
        COLOR_PANEL_B
    );

    draw_text(
        40, 380,
        "MEMORY INFORMATION",
        COLOR_CYAN_R,
        COLOR_CYAN_G,
        COLOR_CYAN_B
    );

    draw_text(
        40, 425,
        "USABLE MEMORY",
        COLOR_MUTED_R,
        COLOR_MUTED_G,
        COLOR_MUTED_B
    );

    draw_number(
        290, 425,
        usable_mib,
        COLOR_WHITE_R,
        COLOR_WHITE_G,
        COLOR_WHITE_B
    );

    draw_text(
        390, 425,
        "MIB",
        COLOR_WHITE_R,
        COLOR_WHITE_G,
        COLOR_WHITE_B
    );

    draw_text(
        40, 460,
        "MEMORY REGIONS",
        COLOR_MUTED_R,
        COLOR_MUTED_G,
        COLOR_MUTED_B
    );

    draw_number(
        290, 460,
        region_count,
        COLOR_WHITE_R,
        COLOR_WHITE_G,
        COLOR_WHITE_B
    );

    draw_text(
        40, 495,
        "HHDM OFFSET",
        COLOR_MUTED_R,
        COLOR_MUTED_G,
        COLOR_MUTED_B
    );

    draw_hex(
        290, 495,
        boot_get_hhdm_offset(),
        COLOR_WHITE_R,
        COLOR_WHITE_G,
        COLOR_WHITE_B
    );

    draw_text(
        40, 530,
        "PAGE SIZE",
        COLOR_MUTED_R,
        COLOR_MUTED_G,
        COLOR_MUTED_B
    );

    draw_text(
        290, 530,
        "4096 BYTES",
        COLOR_WHITE_R,
        COLOR_WHITE_G,
        COLOR_WHITE_B
    );

    /* Display section */

    framebuffer_draw_rect(
        40, 580,
        fb->width - 80, 2,
        COLOR_PANEL_R,
        COLOR_PANEL_G,
        COLOR_PANEL_B
    );

    draw_text(
        40, 610,
        "DISPLAY INFORMATION",
        COLOR_CYAN_R,
        COLOR_CYAN_G,
        COLOR_CYAN_B
    );

    draw_text(
        40, 655,
        "RESOLUTION",
        COLOR_MUTED_R,
        COLOR_MUTED_G,
        COLOR_MUTED_B
    );

    draw_number(
        290, 655,
        fb->width,
        COLOR_WHITE_R,
        COLOR_WHITE_G,
        COLOR_WHITE_B
    );

    draw_text(
        390, 655,
        "X",
        COLOR_WHITE_R,
        COLOR_WHITE_G,
        COLOR_WHITE_B
    );

    draw_number(
        420, 655,
        fb->height,
        COLOR_WHITE_R,
        COLOR_WHITE_G,
        COLOR_WHITE_B
    );

    draw_text(
        40, 690,
        "BITS PER PIXEL",
        COLOR_MUTED_R,
        COLOR_MUTED_G,
        COLOR_MUTED_B
    );

    draw_number(
        290, 690,
        fb->bpp,
        COLOR_WHITE_R,
        COLOR_WHITE_G,
        COLOR_WHITE_B
    );

    draw_text(
        390, 690,
        "BPP",
        COLOR_WHITE_R,
        COLOR_WHITE_G,
        COLOR_WHITE_B
    );

    /* Footer */

    framebuffer_draw_rect(
        0, fb->height - 45,
        fb->width, 2,
        COLOR_PANEL_R,
        COLOR_PANEL_G,
        COLOR_PANEL_B
    );

    draw_text(
        40, fb->height - 30,
        "NYNOS KERNEL INITIALIZED SUCCESSFULLY",
        COLOR_GREEN_R,
        COLOR_GREEN_G,
        COLOR_GREEN_B
    );

    log_write("[GFX] System dashboard rendered.\n");

    for (;;)
        __asm__ volatile ("hlt");
}
