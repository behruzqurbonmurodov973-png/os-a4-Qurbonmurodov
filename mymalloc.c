/*
 * mymalloc.c - xotira ajratgich realizatsiyasi.
 *
 * Heap bloklar ketma-ketligidan iborat. Har bir blok:
 *
 *     [ sarlavha (Block) ][ foydali qism (size bayt) ]
 *
 * Keyingi blokning manzili o'zi hisoblab topiladi:
 *     keyingi = hozirgi + sarlavha + size
 * Shuning uchun bog'langan ro'yxat (next/prev ko'rsatkichlari) kerak emas.
 *
 * Asosiy g'oyalar:
 *   - First-fit / Best-fit: mos bo'sh blokni qidirish strategiyalari
 *   - Split: katta bo'sh blokni ikkiga bo'lish (ortig'i bo'sh qoladi)
 *   - Coalesce: yonma-yon bo'sh bloklarni birlashtirish (fragmentatsiyaga qarshi)
 */
#include "mymalloc.h"

#include <stdio.h>

#define ALIGN 16            /* barcha o'lchamlar va manzillar 16 ga karrali */

typedef struct {
    _Alignas(ALIGN) size_t size;    /* foydali qism hajmi (ALIGN ga karrali) */
    size_t is_free;                 /* 1 - bo'sh, 0 - band */
} Block;

#define HDR sizeof(Block)

/* ALIGN ga tekislangan statik massiv: "xotira" shu yerdan ajratiladi */
static _Alignas(ALIGN) unsigned char heap[HEAP_SIZE];
static Strategy strategy = FIRST_FIT;

static size_t align_up(size_t n)
{
    return (n + ALIGN - 1) / ALIGN * ALIGN;
}

static Block *first_block(void)
{
    return (Block *)heap;
}

/* Keyingi blok; heap tugagan bo'lsa NULL */
static Block *next_block(Block *b)
{
    unsigned char *n = (unsigned char *)b + HDR + b->size;
    return n < heap + HEAP_SIZE ? (Block *)n : NULL;
}

void mm_init(void)
{
    Block *b = first_block();
    b->size = HEAP_SIZE - HDR;      /* butun heap - bitta katta bo'sh blok */
    b->is_free = 1;
}

void mm_set_strategy(Strategy s) { strategy = s; }
Strategy mm_get_strategy(void)   { return strategy; }

/* Bo'sh blokni ikkiga bo'ladi: boshi (size bayt) band bo'ladi, qolgani
 * yangi bo'sh blok bo'lib qoladi. Qoldiq sarlavha + eng kichik blokka
 * yetmasa, bo'linmaydi (blok biroz kattaroq bo'lib qoladi). */
static void split(Block *b, size_t size)
{
    if (b->size >= size + HDR + ALIGN) {
        Block *rest = (Block *)((unsigned char *)b + HDR + size);
        rest->size = b->size - size - HDR;
        rest->is_free = 1;
        b->size = size;
    }
}

void *mm_alloc(size_t size)
{
    Block *chosen = NULL;

    if (size == 0 || size > HEAP_SIZE)      /* o'ta katta so'rov (overflow ham) */
        return NULL;
    size = align_up(size);

    for (Block *b = first_block(); b != NULL; b = next_block(b)) {
        if (!b->is_free || b->size < size)
            continue;
        if (strategy == FIRST_FIT) {        /* birinchi mos kelgan */
            chosen = b;
            break;
        }
        if (chosen == NULL || b->size < chosen->size)   /* BEST_FIT: eng kichik mos */
            chosen = b;
    }
    if (chosen == NULL)
        return NULL;

    split(chosen, size);
    chosen->is_free = 0;
    return (unsigned char *)chosen + HDR;
}

/* Yonma-yon bo'sh bloklarni bittaga birlashtiradi */
static void coalesce(void)
{
    Block *b = first_block();

    while (b != NULL) {
        Block *n = next_block(b);
        if (b->is_free && n != NULL && n->is_free)
            b->size += HDR + n->size;       /* n ni yutib yuboramiz, b'da qolamiz */
        else
            b = n;
    }
}

int mm_free(void *ptr)
{
    unsigned char *p = ptr;
    Block *target = NULL;

    if (p == NULL || p < heap + HDR || p >= heap + HEAP_SIZE)
        return MM_BAD_PTR;

    /* ptr haqiqatan biror blokning boshi ekanini tekshiramiz */
    for (Block *b = first_block(); b != NULL; b = next_block(b)) {
        if ((unsigned char *)b + HDR == p) {
            target = b;
            break;
        }
    }
    if (target == NULL)
        return MM_BAD_PTR;
    if (target->is_free)
        return MM_DOUBLE_FREE;

    target->is_free = 1;
    coalesce();
    return MM_OK;
}

MmStats mm_stats(void)
{
    MmStats s = {0, 0, 0, 0, 0, 0};

    for (Block *b = first_block(); b != NULL; b = next_block(b)) {
        s.blocks++;
        s.header_bytes += HDR;
        if (b->is_free) {
            s.free_blocks++;
            s.total_free += b->size;
            if (b->size > s.largest_free)
                s.largest_free = b->size;
        } else {
            s.total_used += b->size;
        }
    }
    return s;
}

void mm_print_map(void)
{
    printf("Xotira xaritasi (%d bayt, strategiya: %s)\n", HEAP_SIZE,
           strategy == FIRST_FIT ? "first-fit" : "best-fit");

    /* 1) Chiziqli ko'rinish: har 16 bayt = 1 belgi.
     *    '|' - blok sarlavhasi, '#' - band, '.' - bo'sh */
    for (Block *b = first_block(); b != NULL; b = next_block(b)) {
        size_t cells = (HDR + b->size) / ALIGN;
        putchar('|');
        for (size_t i = 1; i < cells; i++)
            putchar(b->is_free ? '.' : '#');
    }
    printf("\n\n");

    /* 2) Jadval */
    printf("%-8s %-8s %s\n", "Offset", "Hajm", "Holat");
    for (Block *b = first_block(); b != NULL; b = next_block(b)) {
        printf("%-8lu %-8lu %s\n",
               (unsigned long)((unsigned char *)b - heap),
               (unsigned long)b->size,
               b->is_free ? "BO'SH" : "BAND");
    }
}
