#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <cstdint>
#include <cmath>

struct Region { uint64_t start, end, off; };

int main() {
    FILE* rf = fopen("/data/data/com.termux/files/home/srhelper/regions.txt", "r");
    if (!rf) { printf("Нет regions.txt\n"); return 1; }
    std::vector<Region> regs;
    uint64_t s, e, o;
    while (fscanf(rf, "%lx %lx %lx", &s, &e, &o) == 3) regs.push_back({s, e, o});
    fclose(rf);

    FILE* f = fopen("/data/data/com.termux/files/home/srhelper/heap_dump.bin", "rb");
    if (!f) { printf("Нет heap_dump.bin\n"); return 1; }

    uint64_t ptrs[] = {0x7171fefc80ULL, 0x65986e3000ULL, 0x6598979000ULL};
    for (int p = 0; p < 3; p++) {
        uint64_t ptr = ptrs[p];
        Region* reg = nullptr;
        for (auto& x : regs) if (ptr >= x.start && ptr < x.end) { reg = &x; break; }
        if (!reg) { printf("PTR 0x%lx не в дампе\n", ptr); continue; }
        printf("\n=== PTR 0x%lx ===\n", ptr);
        size_t sz = reg->end - reg->start;
        std::vector<char> buf(sz);
        fseek(f, reg->off, SEEK_SET);
        if (fread(buf.data(), 1, sz, f) != sz) continue;
        size_t off = ptr - reg->start;
        for (int i = 0; i < 0x60; i += 16) {
            printf("+0x%02x: ", i);
            for (int j = 0; j < 16 && off + i + j < sz; j++)
                printf("%02x ", (unsigned char)buf[off + i + j]);
            printf("\n");
        }
        printf("float-тройки:\n");
        for (int i = 0; i + 12 <= 0x60; i += 4) {
            float x, y, z;
            memcpy(&x, &buf[off + i], 4);
            memcpy(&y, &buf[off + i + 4], 4);
            memcpy(&z, &buf[off + i + 8], 4);
            if (!(x != x) && !(y != y) && !(z != z) &&
                fabs(x) > 0.1 && fabs(x) < 500 &&
                fabs(y) > 0.1 && fabs(y) < 500 &&
                fabs(z) > 0.1 && fabs(z) < 500) {
                printf("  +0x%02x: (%.2f, %.2f, %.2f)\n", i, x, y, z);
            }
        }
    }
    fclose(f);
    return 0;
}
