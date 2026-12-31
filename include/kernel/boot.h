
#ifndef NYNOS_KERNEL_BOOT_H
#define NYNOS_KERNEL_BOOT_H

#include <stdint.h>
#include <limine.h>

void boot_info_init(void);

const char *boot_get_bootloader_name(void);
const char *boot_get_bootloader_version(void);

struct limine_framebuffer *boot_get_framebuffer(void);
struct limine_memmap_response *boot_get_memmap(void);

uint64_t boot_get_hhdm_offset(void);

#endif
