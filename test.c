/* Allocator uchun avtomatik testlar: make test */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "mymalloc.h"

static void test_init(void)
{
    MmStats s;
    mm_init();
    s = mm_stats();
    assert(s.blocks == 1 && s.free_blocks == 1);
    assert(s.total_free + s.header_bytes == HEAP_SIZE);
    printf("OK  boshlang'ich holat: bitta katta bo'sh blok\n");
}

static void test_alloc_basic(void)
{
    void *p;
    mm_init();
    p = mm_alloc(10);
    assert(p != NULL);
    assert((uintptr_t)p % 16 == 0);         /* 16 baytga tekislangan */
    memset(p, 0xAB, 10);                    /* yozish xavfsiz */
    assert(mm_alloc(0) == NULL);
    assert(mm_alloc(HEAP_SIZE + 1) == NULL);
    assert(mm_alloc((size_t)-1) == NULL);   /* overflow himoyasi */
    printf("OK  alloc: tekislash va noto'g'ri o'lchamlar\n");
}

static void test_free_errors(void)
{
    int local = 0;
    void *p;
    mm_init();
    p = mm_alloc(32);
    assert(mm_free(NULL) == MM_BAD_PTR);
    assert(mm_free(&local) == MM_BAD_PTR);
    assert(mm_free((char *)p + 1) == MM_BAD_PTR);   /* blok boshi emas */
    assert(mm_free(p) == MM_OK);
    assert(mm_free(p) == MM_DOUBLE_FREE);
    printf("OK  free: noto'g'ri ko'rsatkich va ikki marta free\n");
}

static void test_coalesce(void)
{
    void *a, *b, *c;
    mm_init();
    a = mm_alloc(100); b = mm_alloc(100); c = mm_alloc(100);
    assert(a && b && c);
    assert(mm_free(a) == MM_OK);
    assert(mm_free(c) == MM_OK);
    assert(mm_free(b) == MM_OK);            /* a+b+c va qolgan joy birlashadi */
    assert(mm_stats().blocks == 1);
    printf("OK  coalescing: hamma bloklar bittaga birlashdi\n");
}

static void test_fragmentation(void)
{
    void *a, *b, *c, *d, *e;
    mm_init();
    mm_set_strategy(FIRST_FIT);
    a = mm_alloc(200); b = mm_alloc(100); c = mm_alloc(300);
    d = mm_alloc(100); e = mm_alloc(200);
    assert(a && b && c && d && e);
    assert(mm_free(b) == MM_OK && mm_free(d) == MM_OK);
    assert(mm_stats().total_free >= 150);   /* jami joy yetarli ... */
    assert(mm_alloc(150) == NULL);          /* ... lekin uzluksiz emas */
    assert(mm_free(c) == MM_OK);
    assert(mm_alloc(150) != NULL);          /* birlashgandan keyin sig'adi */
    printf("OK  tashqi fragmentatsiya va uni birlashtirish bilan hal qilish\n");
}

static void test_strategies(void)
{
    void *a, *s1, *b, *s2, *p;

    /* teshiklar: a (208 bayt) va b (112 bayt), orasida band s1 */
    mm_init();
    a = mm_alloc(200); s1 = mm_alloc(16); b = mm_alloc(100); s2 = mm_alloc(16);
    assert(a && s1 && b && s2);
    assert(mm_free(a) == MM_OK && mm_free(b) == MM_OK);

    mm_set_strategy(FIRST_FIT);
    p = mm_alloc(100);
    assert(p == a);                         /* birinchi mos teshik */
    assert(mm_free(p) == MM_OK);

    mm_set_strategy(BEST_FIT);
    p = mm_alloc(100);
    assert(p == b);                         /* eng zich mos teshik */
    mm_set_strategy(FIRST_FIT);
    printf("OK  first-fit va best-fit turlicha tanlaydi\n");
}

int main(void)
{
    test_init();
    test_alloc_basic();
    test_free_errors();
    test_coalesce();
    test_fragmentation();
    test_strategies();
    printf("\nBarcha testlar o'tdi.\n");
    return 0;
}
