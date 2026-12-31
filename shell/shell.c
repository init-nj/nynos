#include <stdint.h>


#include "shell/shell.h"
#include "keyboard/keyboard.h"

#include "kernel/boot.h"
#include "framebuffer/framebuffer.h"
#include "graphics/text.h"

#define BG_R 12
#define BG_G 16
#define BG_B 28

#define WHITE_R 240
#define WHITE_G 244
#define WHITE_B 255

#define CYAN_R 70
#define CYAN_G 190
#define CYAN_B 245

#define GREEN_R 60
#define GREEN_G 220
#define GREEN_B 140

#define MUTED_R 145
#define MUTED_G 165
#define MUTED_B 190

#define SCALE 2
#define CHAR_WIDTH 12
#define CHAR_HEIGHT 16

#define INPUT_MAX 64

static uint64_t screen_width;
static uint64_t screen_height;

static uint64_t cursor_x;
static uint64_t cursor_y;

static uint64_t input_start_x;
static uint64_t input_start_y;

static char input_buffer[INPUT_MAX];
static uint64_t input_length;

static void draw_char_at(
uint64_t x,
uint64_t y,
char c,
uint8_t r,
uint8_t g,
uint8_t b
)
{
text_draw_char(
x, y, c,
r, g, b,
BG_R, BG_G, BG_B,
SCALE
);
}

static void shell_clear(void)
{
framebuffer_clear(BG_R, BG_G, BG_B);

framebuffer_draw_rect(
0, 0, screen_width, 4,
CYAN_R, CYAN_G, CYAN_B
);

text_draw_string(
32, 25,
"NYNOS KERNEL SHELL",
WHITE_R, WHITE_G, WHITE_B,
BG_R, BG_G, BG_B,
SCALE
);

text_draw_string(
32, 55,
"INTERACTIVE KERNEL INTERFACE V0.1.0",
CYAN_R, CYAN_G, CYAN_B,
BG_R, BG_G, BG_B,
SCALE
);

framebuffer_draw_rect(
32, 85,
screen_width - 64, 2,
22, 29, 45
);

cursor_x = 32;
cursor_y = 110;
}

static void shell_newline(void)
{
cursor_x = 32;
cursor_y += 22;

if (cursor_y + CHAR_HEIGHT >= screen_height - 20)
{
shell_clear();
}
}

static void shell_putc(char c)
{
if (c == '\n')
{
shell_newline();
return;
}

if (c == '\b')
{
if (cursor_x >= 32 + CHAR_WIDTH)
{
cursor_x -= CHAR_WIDTH;

draw_char_at(
cursor_x, cursor_y, ' ',
WHITE_R, WHITE_G, WHITE_B
);
}

return;
}

if (cursor_x + CHAR_WIDTH >= screen_width - 32)
shell_newline();

draw_char_at(
cursor_x, cursor_y, c,
WHITE_R, WHITE_G, WHITE_B
);

cursor_x += CHAR_WIDTH;
}

static void shell_print(const char *string)
{
if (string == 0)
return;

while (*string)
shell_putc(*string++);
}

static void shell_print_number(uint64_t value)
{
char buffer[21];
uint64_t count = 0;

if (value == 0)
{
shell_putc('0');
return;
}

while (value > 0 && count < sizeof(buffer))
{
buffer[count++] = '0' + (value % 10);
value /= 10;
}

while (count > 0)
shell_putc(buffer[--count]);
}

static void shell_print_hex(uint64_t value)
{
static const char digits[] = "0123456789ABCDEF";

shell_print("0X");

for (int i = 15; i >= 0; i--)
shell_putc(digits[(value >> (i * 4)) & 0xF]);
}

static int string_equal(const char *a, const char *b)
{
while (*a && *b)
{
if (*a != *b)
return 0;

a++;
b++;
}

return *a == *b;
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

static void command_help(void)
{
shell_print("AVAILABLE COMMANDS:\n\n");

shell_print("  HELP       LIST COMMANDS\n");
shell_print("  ABOUT      OS INFORMATION\n");
shell_print("  MEM        MEMORY INFORMATION\n");
shell_print("  HHDM       DIRECT MAP OFFSET\n");
shell_print("  CLEAR      CLEAR TERMINAL\n");
shell_print("  VERSION    KERNEL VERSION\n");
}

static void command_about(void)
{
shell_print("NYNOS - OPERATING SYSTEM\n\n");

shell_print("ARCHITECTURE : X86-64\n");
shell_print("LANGUAGE     : C / ASSEMBLY\n");
shell_print("BOOTLOADER   : ");
shell_print(boot_get_bootloader_name());
shell_print("\n");

shell_print("BOOT VERSION : ");
shell_print(boot_get_bootloader_version());
shell_print("\n");

shell_print("KERNEL       : NYNOS KINIT V0.1.0\n");
}

static void command_mem(void)
{
struct limine_memmap_response *map = boot_get_memmap();

if (map == 0)
{
shell_print("MEMORY MAP UNAVAILABLE.\n");
return;
}

shell_print("PHYSICAL MEMORY INFORMATION\n\n");

shell_print("USABLE MEMORY : ");

shell_print_number(
get_usable_memory() / (1024 * 1024)
);

shell_print(" MIB\n");

shell_print("MEMORY REGIONS: ");
shell_print_number(map->entry_count);
shell_print("\n");

shell_print("PAGE SIZE     : 4096 BYTES\n");
}

static void command_hhdm(void)
{
shell_print("HIGHER HALF DIRECT MAP\n\n");
shell_print("OFFSET: ");

shell_print_hex(boot_get_hhdm_offset());

shell_print("\n");
}

static void command_version(void)
{
shell_print("NYNOS KERNEL KINIT V0.1.0\n");
}

static void execute_command(void)
{
if (input_length == 0)
return;

input_buffer[input_length] = '\0';

if (string_equal(input_buffer, "HELP"))
{
command_help();
}
else if (string_equal(input_buffer, "ABOUT"))
{
command_about();
}
else if (string_equal(input_buffer, "MEM"))
{
command_mem();
}
else if (string_equal(input_buffer, "HHDM"))
{
command_hhdm();
}
else if (string_equal(input_buffer, "VERSION"))
{
command_version();
}
else if (string_equal(input_buffer, "CLEAR"))
{
shell_clear();
}
else
{
shell_print("UNKNOWN COMMAND: ");
shell_print(input_buffer);
shell_print("\nTYPE HELP FOR COMMANDS.\n");
}
}

static void shell_prompt(void)
{
shell_print("\n");
shell_print("NYNOS:/> ");

input_start_x = cursor_x;
input_start_y = cursor_y;
}

attribute((noreturn))
void shell_run(void)
{
struct limine_framebuffer *fb = boot_get_framebuffer();

if (fb == 0)
{
for (;;)
asm volatile ("cli; hlt");
}

screen_width = fb->width;
screen_height = fb->height;

keyboard_init();

input_length = 0;

shell_clear();

shell_print("NYNOS KERNEL SHELL READY.\n");
shell_print("TYPE HELP TO VIEW AVAILABLE COMMANDS.\n");

shell_prompt();

for (;;)
{
int c = keyboard_poll();

if (c == 0)
continue;

if (c == '\n')
{
shell_putc('\n');

execute_command();

input_length = 0;

shell_prompt();

continue;
}

if (c == '\b')
{
if (input_length > 0 &&
cursor_y == input_start_y &&
cursor_x > input_start_x)
{
input_length--;
shell_putc('\b');
}

continue;
}

if (c >= 32 && c <= 126)
{
if (input_length < INPUT_MAX - 1)
{
input_buffer[input_length++] = (char)c;
shell_putc((char)c);
}
}
}
}
