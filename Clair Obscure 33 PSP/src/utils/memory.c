/* ============================================================================
 * memory.c — реализация учёта памяти и scratch-арены.
 *
 * ЧТО ДЕЛАЕТ:
 *   Ведёт таблицу до 64 живых блоков, считает текущий и пиковый расход,
 *   выдаёт временные буферы из статической арены с выравниванием 16 байт
 *   (нужно для GU). Никаких внешних зависимостей, кроме libc PSPSDK.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/utils/. Собирается автоматически.
 * ==========================================================================*/

#include <pspkernel.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "memory.h"

typedef struct {
    void        *ptr;
    unsigned int size;
} MemBlock;

static MemBlock g_blocks[MEM_MAX_BLOCKS];
static unsigned int g_used = 0;
static unsigned int g_peak = 0;
static unsigned int g_scratch_top = 0;
static int g_ready = 0;

static unsigned char __attribute__((aligned(16)))
    g_scratch_area[MEM_SCRATCH_SIZE];

void memory_init(void)
{
    int i;
    if (g_ready) { return; }
    for (i = 0; i < MEM_MAX_BLOCKS; i++) {
        g_blocks[i].ptr = NULL;
        g_blocks[i].size = 0;
    }
    g_used = 0;
    g_peak = 0;
    g_scratch_top = 0;
    g_ready = 1;
}

void memory_shutdown(void)
{
    int i;
    for (i = 0; i < MEM_MAX_BLOCKS; i++) {
        if (g_blocks[i].ptr != NULL) {
            free(g_blocks[i].ptr);
            g_blocks[i].ptr = NULL;
            g_blocks[i].size = 0;
        }
    }
    g_used = 0;
    g_scratch_top = 0;
    g_ready = 0;
}

void *memory_alloc(unsigned int size)
{
    int i;
    int slot = -1;
    void *p;

    if (!g_ready) { memory_init(); }
    if (size == 0u) { return NULL; }

    for (i = 0; i < MEM_MAX_BLOCKS; i++) {
        if (g_blocks[i].ptr == NULL) { slot = i; break; }
    }
    if (slot < 0) { return NULL; }

    p = malloc(size);
    if (p == NULL) { return NULL; }

    g_blocks[slot].ptr = p;
    g_blocks[slot].size = size;
    g_used += size;
    if (g_used > g_peak) { g_peak = g_used; }
    return p;
}

void memory_free(void *ptr)
{
    int i;
    if (ptr == NULL) { return; }
    for (i = 0; i < MEM_MAX_BLOCKS; i++) {
        if (g_blocks[i].ptr == ptr) {
            if (g_used >= g_blocks[i].size) {
                g_used -= g_blocks[i].size;
            } else {
                g_used = 0;
            }
            free(ptr);
            g_blocks[i].ptr = NULL;
            g_blocks[i].size = 0;
            return;
        }
    }
    free(ptr);
}

void memory_clear(void *ptr, unsigned int size)
{
    if (ptr == NULL || size == 0u) { return; }
    memset(ptr, 0, size);
}

void *memory_scratch(unsigned int size)
{
    unsigned int aligned;
    unsigned int start;

    if (size == 0u) { return NULL; }
    aligned = (size + 15u) & ~15u;
    if (g_scratch_top + aligned > MEM_SCRATCH_SIZE) {
        return NULL;
    }
    start = g_scratch_top;
    g_scratch_top += aligned;
    return &g_scratch_area[start];
}

void memory_scratch_reset(void)
{
    g_scratch_top = 0;
}

unsigned int memory_used(void)
{
    return g_used;
}

unsigned int memory_peak(void)
{
    return g_peak;
}

unsigned int memory_blocks(void)
{
    unsigned int i;
    unsigned int n = 0;
    for (i = 0; i < MEM_MAX_BLOCKS; i++) {
        if (g_blocks[i].ptr != NULL) { n++; }
    }
    return n;
}

unsigned int memory_scratch_used(void)
{
    return g_scratch_top;
}

void memory_report(char *out, unsigned int out_size)
{
    if (out == NULL || out_size < 8u) { return; }
    snprintf(out, out_size, "HEAP %u KB  PEAK %u KB  SCRATCH %u KB",
             g_used / 1024u, g_peak / 1024u, g_scratch_top / 1024u);
}