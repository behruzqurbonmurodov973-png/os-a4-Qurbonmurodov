/*
 * Interaktiv xotira ajratgich laboratoriyasi.
 * Buyruqlar: alloc, free, map, stats, strategy, reset, demo, help, quit
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mymalloc.h"

#define MAX_ALLOCS 32
#define NAME_LEN   16
#define DELIMS     " \t\r\n"

/* Foydalanuvchi bergan nom -> ajratilgan blok */
typedef struct {
    char   name[NAME_LEN];
    void  *ptr;
    size_t size;
} Alloc;

static Alloc table[MAX_ALLOCS];

static Alloc *find(const char *name)
{
    for (int i = 0; i < MAX_ALLOCS; i++)
        if (table[i].ptr != NULL && strcmp(table[i].name, name) == 0)
            return &table[i];
    return NULL;
}

static Alloc *empty_slot(void)
{
    for (int i = 0; i < MAX_ALLOCS; i++)
        if (table[i].ptr == NULL)
            return &table[i];
    return NULL;
}

static int parse_size(const char *s, size_t *out)
{
    char *end;
    unsigned long v;

    errno = 0;
    v = strtoul(s, &end, 10);
    if (errno != 0 || end == s || *end != '\0' || v == 0 || v > HEAP_SIZE)
        return 0;
    *out = (size_t)v;
    return 1;
}

static void print_help(void)
{
    printf("Buyruqlar:\n"
           "  alloc <nom> <bayt>     xotira ajratish (masalan: alloc A 200)\n"
           "  free <nom>             ajratilgan xotirani bo'shatish\n"
           "  map                    xotira xaritasi\n"
           "  stats                  statistika va fragmentatsiya\n"
           "  strategy first|best    qidirish strategiyasini tanlash\n"
           "  reset                  heap'ni boshidan boshlash\n"
           "  demo                   fragmentatsiya namoyishi\n"
           "  help                   shu yordam\n"
           "  quit                   chiqish\n");
}

static void cmd_alloc(const char *name, const char *size_str)
{
    size_t size;
    void *p;
    Alloc *slot;

    if (name == NULL || size_str == NULL) {
        printf("Ishlatilishi: alloc <nom> <bayt>\n");
        return;
    }
    if (strlen(name) >= NAME_LEN) {
        printf("Nom juda uzun (maks. %d belgi)\n", NAME_LEN - 1);
        return;
    }
    if (find(name) != NULL) {
        printf("'%s' nomi band, avval free %s qiling\n", name, name);
        return;
    }
    if (!parse_size(size_str, &size)) {
        printf("Bayt soni 1..%d oralig'ida butun son bo'lishi kerak\n", HEAP_SIZE);
        return;
    }
    slot = empty_slot();
    if (slot == NULL) {
        printf("Nomlar jadvali to'lgan (maks. %d ta)\n", MAX_ALLOCS);
        return;
    }

    p = mm_alloc(size);
    if (p == NULL) {
        MmStats s = mm_stats();
        printf("XATO: %lu bayt ajratib bo'lmadi. ", (unsigned long)size);
        if (s.total_free >= size)
            printf("Jami bo'sh joy %lu bayt, lekin eng katta uzluksiz blok atigi %lu bayt "
                   "-> TASHQI FRAGMENTATSIYA\n",
                   (unsigned long)s.total_free, (unsigned long)s.largest_free);
        else
            printf("Yetarli bo'sh joy yo'q (jami bo'sh: %lu bayt)\n",
                   (unsigned long)s.total_free);
        return;
    }

    memset(p, name[0], size);   /* blokka haqiqatan yozish mumkinligini ko'rsatadi */
    strcpy(slot->name, name);
    slot->ptr = p;
    slot->size = size;
    printf("'%s': %lu bayt ajratildi\n", name, (unsigned long)size);
}

static void cmd_free(const char *name)
{
    Alloc *a;
    int rc;

    if (name == NULL) {
        printf("Ishlatilishi: free <nom>\n");
        return;
    }
    a = find(name);
    if (a == NULL) {
        printf("'%s' nomli blok topilmadi\n", name);
        return;
    }
    rc = mm_free(a->ptr);
    if (rc != MM_OK) {
        printf("XATO: mm_free kod %d qaytardi\n", rc);
        return;
    }
    a->ptr = NULL;
    printf("'%s' bo'shatildi\n", name);
}

static void cmd_stats(void)
{
    MmStats s = mm_stats();

    printf("Heap hajmi:           %d bayt\n", HEAP_SIZE);
    printf("Band (foydali):       %lu bayt\n", (unsigned long)s.total_used);
    printf("Bo'sh (foydali):      %lu bayt (%lu blok)\n",
           (unsigned long)s.total_free, (unsigned long)s.free_blocks);
    printf("Sarlavhalar:          %lu bayt (%lu blok)\n",
           (unsigned long)s.header_bytes, (unsigned long)s.blocks);
    printf("Eng katta bo'sh blok: %lu bayt\n", (unsigned long)s.largest_free);
    if (s.total_free > 0)
        printf("Tashqi fragmentatsiya: %.0f%%  (1 - eng katta blok / jami bo'sh)\n",
               100.0 * (1.0 - (double)s.largest_free / (double)s.total_free));
    else
        printf("Tashqi fragmentatsiya: 0%% (bo'sh joy yo'q)\n");
}

static void cmd_reset(void)
{
    memset(table, 0, sizeof table);
    mm_init();
}

static void cmd_strategy(const char *arg)
{
    if (arg != NULL && strcmp(arg, "first") == 0) {
        mm_set_strategy(FIRST_FIT);
        printf("Strategiya: first-fit\n");
    } else if (arg != NULL && strcmp(arg, "best") == 0) {
        mm_set_strategy(BEST_FIT);
        printf("Strategiya: best-fit\n");
    } else {
        printf("Ishlatilishi: strategy first|best\n");
    }
}

/* Qatorni bajaradi. Qaytaradi: 1 - chiqish, 0 - davom etish */
static int execute(char *line);

static void cmd_demo(void)
{
    static const char *steps[] = {
        "alloc A 200", "alloc B 100", "alloc C 300", "alloc D 100", "alloc E 200",
        "map",
        "free B", "free D",
        "map",
        "alloc F 150",      /* jami bo'sh yetarli, lekin bo'lak-bo'lak -> xato */
        "free C",           /* B + C + D birlashadi (coalescing) */
        "map",
        "alloc F 150",
        "map",
    };
    char buf[64];

    cmd_reset();
    mm_set_strategy(FIRST_FIT);
    printf("--- DEMO: fragmentatsiya va birlashtirish ---\n");
    for (size_t i = 0; i < sizeof steps / sizeof steps[0]; i++) {
        printf("\nmm> %s\n", steps[i]);
        strcpy(buf, steps[i]);
        execute(buf);
    }
    printf("\n--- DEMO tugadi ---\n");
}

static int execute(char *line)
{
    char *cmd = strtok(line, DELIMS);
    char *a1, *a2;

    if (cmd == NULL)
        return 0;
    a1 = strtok(NULL, DELIMS);
    a2 = strtok(NULL, DELIMS);

    if (strcmp(cmd, "alloc") == 0)         cmd_alloc(a1, a2);
    else if (strcmp(cmd, "free") == 0)     cmd_free(a1);
    else if (strcmp(cmd, "map") == 0)      mm_print_map();
    else if (strcmp(cmd, "stats") == 0)    cmd_stats();
    else if (strcmp(cmd, "strategy") == 0) cmd_strategy(a1);
    else if (strcmp(cmd, "reset") == 0)  { cmd_reset(); printf("Heap tozalandi\n"); }
    else if (strcmp(cmd, "demo") == 0)     cmd_demo();
    else if (strcmp(cmd, "help") == 0)     print_help();
    else if (strcmp(cmd, "quit") == 0 || strcmp(cmd, "exit") == 0)
        return 1;
    else
        printf("Noma'lum buyruq: %s (yordam: help)\n", cmd);
    return 0;
}

int main(void)
{
    char line[256];

    mm_init();
    printf("mymalloc laboratoriyasi. Yordam uchun: help\n");
    for (;;) {
        printf("mm> ");
        fflush(stdout);
        if (fgets(line, sizeof line, stdin) == NULL)
            break;
        if (strchr(line, '\n') == NULL && !feof(stdin)) {
            int c;
            printf("Qator juda uzun\n");
            while ((c = getchar()) != '\n' && c != EOF)
                ;
            continue;
        }
        if (execute(line))
            break;
    }
    return 0;
}
