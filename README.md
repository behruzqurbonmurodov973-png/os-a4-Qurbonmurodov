# mymalloc — o'z xotira ajratgichim (C tili)

**Fan:** Operatsion tizimlar
**Topshiriq:** 4-topshiriq:mymalloc — o'z xotira ajratgichim
**Talaba:** Qurbonmurodov Behruz 
**Guruh:** SRM003-2 

## Tavsif

Loyiha `malloc()` va `free()` ning soddalashtirilgan analogini noldan yozadi va
xotira boshqaruvining asosiy muammolarini ko'z bilan ko'rsatadi: bo'sh joyni
qidirish strategiyalari, bloklarni bo'lish, birlashtirish va **tashqi
fragmentatsiya**.

Xotira dastur ichidagi bitta statik massivdan (`HEAP_SIZE` = 1024 bayt) ajratiladi.
Tizim chaqiruvlari (`sbrk`, `mmap`) ishlatilmaydi, shuning uchun dastur faqat
standart C bilan ishlaydi va Windows, Linux, macOS'da bir xil natija beradi.

## Imkoniyatlar

| Imkoniyat | Tavsif |
|---|---|
| `mm_alloc` / `mm_free` | Xotira ajratish va bo'shatish |
| First-fit | Birinchi mos kelgan bo'sh blokni oladi |
| Best-fit | Eng kichik mos bo'sh blokni oladi |
| Split | Katta bo'sh blokni ikkiga bo'ladi |
| Coalescing | Yonma-yon bo'sh bloklarni birlashtiradi |
| Himoya | Noto'g'ri ko'rsatkich va ikki marta `free` aniqlanadi, o'lchamlar 16 baytga tekislanadi |
| Xarita va statistika | Xotira holati chizma ko'rinishida, fragmentatsiya foizi |

## Kompilyatsiya va ishga tushirish

Talab: `gcc` va `make` (Windows'da MinGW-w64 yoki MSYS2, Linux/macOS'da standart).

```bash
make          # dasturni yig'adi
./mymalloc    # laboratoriyani ishga tushiradi (Windows: mymalloc.exe)
make test     # avtomatik testlarni ishga tushiradi
make clean    # yig'ilgan fayllarni o'chiradi
```

`make` bo'lmasa:

```bash
gcc -Wall -Wextra -std=c11 -g -o mymalloc main.c mymalloc.c
```

## Buyruqlar

| Buyruq | Vazifasi |
|---|---|
| `alloc <nom> <bayt>` | Xotira ajratish, masalan `alloc A 200` |
| `free <nom>` | Blokni bo'shatish |
| `map` | Xotira xaritasi |
| `stats` | Statistika va fragmentatsiya |
| `strategy first\|best` | Strategiyani tanlash |
| `reset` | Heap'ni boshidan boshlash |
| `demo` | Fragmentatsiya namoyishi |
| `help`, `quit` | Yordam, chiqish |

## Xarita qanday o'qiladi

```
|#############|.......|###################|.......|#############
```

Har bir belgi 16 baytni bildiradi. `|` — blok sarlavhasi, `#` — band joy,
`.` — bo'sh joy. Jadvaldagi `Offset` blokning (sarlavhasining) heap boshidan
masofasi, `Hajm` esa foydali qism hajmi.

## Namuna: tashqi fragmentatsiya

`demo` buyrug'i shu stsenariyni bajaradi:

1. `A=200`, `B=100`, `C=300`, `D=100`, `E=200` bayt ajratiladi (heap to'ladi).
2. `B` va `D` bo'shatiladi: jami 224 bayt bo'sh, lekin ikkita alohida 112 baytlik teshik.
3. `alloc F 150` **xato beradi**: joy yetarli, ammo uzluksiz emas.
4. `C` bo'shatiladi, `B + C + D` bitta 560 baytlik blokka birlashadi.
5. `alloc F 150` endi muvaffaqiyatli bajariladi.

## Dastur qanday ishlaydi

- Heap bloklar ketma-ketligi: har bir blok `[sarlavha][foydali qism]`. Sarlavhada
  hajm va "bo'sh/band" belgisi bor. Keyingi blok manzili `hozirgi + sarlavha + hajm`
  formulasi bilan topiladi, shuning uchun bog'langan ro'yxat kerak emas.
- `mm_alloc`: hajm 16 ga yaxlitlanadi, strategiya bo'yicha bo'sh blok tanlanadi,
  ortiqcha qismi bo'linadi (qoldiq sarlavha va eng kichik blokka yetsagina).
- `mm_free`: ko'rsatkich haqiqatan blok boshi ekanini tekshiradi, blokni bo'sh deb
  belgilaydi va qo'shni bo'sh bloklarni birlashtiradi.
- Tashqi fragmentatsiya = `1 - eng katta bo'sh blok / jami bo'sh joy`.

## Cheklovlar

- Heap hajmi kompilyatsiya vaqtida belgilanadi (`mymalloc.h`), o'sib bormaydi.
- Qidirish chiziqli (O(n)), ko'p oqimli (thread) holat qo'llab-quvvatlanmaydi.
- Ichki fragmentatsiya bor: so'rov 16 baytga yaxlitlanadi.

## Fayllar

```
os-a4-mymalloc/
├── mymalloc.h   # ajratgich interfeysi
├── mymalloc.c   # ajratgich realizatsiyasi
├── main.c       # interaktiv laboratoriya
├── test.c       # avtomatik testlar
├── Makefile
└── README.md
```

## Reja (keyingi bosqichlar)

- [ ] Next-fit strategiyasi va uchala strategiyani solishtirish jadvali
- [ ] Buyruqlar faylidan ishga tushirish (`./mymalloc < senariy.txt`)
- [ ] Ichki fragmentatsiya statistikasi
      
| 10 | Qurbonmurodov Behruz | SRM003-2 | mymalloc (xotira ajratgich) | https://github.com/behruzqurbonmurodov973-png/os-a4-Qurbonmurodov |
