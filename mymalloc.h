/*
 * mymalloc - o'z xotira ajratgichimiz (malloc/free o'rnini bosuvchi).
 * Xotira dasturning ichidagi bitta statik massivdan (heap) ajratiladi,
 * shuning uchun faqat standart C kerak: Windows, Linux va macOS'da ishlaydi.
 */
#ifndef MYMALLOC_H
#define MYMALLOC_H

#include <stddef.h>

#define HEAP_SIZE 1024      /* "heap" hajmi (bayt). 16 ga karrali bo'lishi kerak */

typedef enum { FIRST_FIT, BEST_FIT } Strategy;

typedef struct {
    size_t total_used;      /* band bloklar hajmi (foydali qism, bayt) */
    size_t total_free;      /* bo'sh bloklar hajmi (foydali qism, bayt) */
    size_t largest_free;    /* eng katta bo'sh blok (bayt) */
    size_t blocks;          /* bloklar soni */
    size_t free_blocks;     /* bo'sh bloklar soni */
    size_t header_bytes;    /* sarlavhalar egallagan joy (bayt) */
} MmStats;

/* mm_free natijalari */
enum { MM_OK = 0, MM_BAD_PTR = -1, MM_DOUBLE_FREE = -2 };

void     mm_init(void);                   /* heap'ni boshlang'ich holatga qaytaradi */
void    *mm_alloc(size_t size);           /* size bayt ajratadi, joy yo'q bo'lsa NULL */
int      mm_free(void *ptr);              /* MM_OK, MM_BAD_PTR yoki MM_DOUBLE_FREE */
void     mm_set_strategy(Strategy s);
Strategy mm_get_strategy(void);
MmStats  mm_stats(void);
void     mm_print_map(void);              /* xotira xaritasini chiqaradi */

#endif
