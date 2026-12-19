/* ============================================================================
 * memory.h — учёт памяти и быстрый временный аллокатор.
 *
 * ЧТО ТУТ:
 *   Обёртки над malloc/free со счётчиками, арена "scratch" на 256 КБ для
 *   временных буферов кадра (сбрасывается каждый кадр, без фрагментации).
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   memory_init() один раз при старте.
 *   memory_alloc/memory_free для долгоживущих данных.
 *   memory_scratch(size) + memory_scratch_reset() для временных буферов.
 * ==========================================================================*/

#ifndef CO_MEMORY_H
#define CO_MEMORY_H

#define MEM_SCRATCH_SIZE   (256 * 1024)
#define MEM_MAX_BLOCKS     64

void  memory_init(void);
void  memory_shutdown(void);

void *memory_alloc(unsigned int size);
void  memory_free(void *ptr);
void  memory_clear(void *ptr, unsigned int size);

void *memory_scratch(unsigned int size);
void  memory_scratch_reset(void);

unsigned int memory_used(void);
unsigned int memory_peak(void);
unsigned int memory_blocks(void);
unsigned int memory_scratch_used(void);
void  memory_report(char *out, unsigned int out_size);

#endif