#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <cstdint>
#include <cmath>

struct Region { uint64_t start, end, off; };

int main() {
    FILE* rf = fopen("/data/data/com.termux/files/home/srhelper/regions.txt", "r");
    if (!rf) { printf("Не открыть regions.txt\n"); return 1; }
    std::vector<Region> regs;
    uint64_t s, e, o;
    while (fscanf(rf, "%lx %lx %lx", &s, &e, &o) == 3) regs.push_back({s, e, o});
    fclose(rf);

    FILE* f = fopen("/data/data/com.termux/files/home/srhelper/heap_dump.bin", "rb");
    if (!f) { printf("Не открыть heap_dump.bin\n"); return 1; }

    uint64_t refs[] = {
        0x6598918fd0ULL,
        0x6c11b63768ULL,
        0x6c12d76dd0ULL,
        0x6eb2fda200ULL,
        0x6eb2ff04f0ULL
    };

    for (int r = 0; r < 5; r++) {
        uint64_t ref = refs[r];
        // Найти регион, в котором лежит ref
        Region* reg = nullptr;
        for (auto& x : regs) {
            if (ref >= x.start && ref < x.end) { reg = &x; break; }
        }
        if (!reg) { printf("Ссылка 0x%lx вне регионов\n", ref); continue; }

        printf("\n=== Ссылка @ 0x%lx ===\n", ref);
        size_t sz = reg->end - reg->start;
        std::vector<char> buf(sz);
        fseek(f, reg->off, SEEK_SET);
        if (fread(buf.data(), 1, sz, f) != sz) continue;

        size_t off = ref - reg->start;
        size_t start = (off >= 0x40) ? off - 0x40 : 0;
        size_t end = (off + 0x40 < sz) ? off + 0x40 : sz;

        for (size_t i = start; i < end; i += 16) {
            printf("+0x%04lx: ", i);
            for (size_t j = i; j < i + 16 && j < end; j++) {
                printf("%02x ", (unsigned char)buf[j]);
            }
            printf("\n");
        }

        printf("Поиск float-троек рядом:\n");
        for (size_t i = start; i + 12 < end; i += 4) {
            float x, y, z;
            memcpy(&x, &buf[i], 4);
            memcpy(&y, &buf[i+4], 4);
            memcpy(&z, &buf[i+8], 4);
            if (!(x != x) && !(y != y) && !(z != z) &&
                fabs(x) > 0.1 && fabs(x) < 500 &&
                fabs(y) > 0.1 && fabs(y) < 500 &&
                fabs(z) > 0.1 && fabs(z) < 500) {
                printf("  @ +0x%04lx: (%.2f, %.2f, %.2f)\n", i - start, x, y, z);
            }
        }
    }

    fclose(f);
    return 0;
}
