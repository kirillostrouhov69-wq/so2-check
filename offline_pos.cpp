#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <cstdint>
#include <cmath>

struct Region { uint64_t start, end, off; };

int main() {
    FILE* f = fopen("/data/data/com.termux/files/home/srhelper/heap_dump.bin", "rb");
    if (!f) { printf("Не открыть heap_dump.bin\n"); return 1; }

    uint32_t nreg = 0;
    fread(&nreg, 4, 1, f);
    std::vector<Region> regs(nreg);
    for (uint32_t i = 0; i < nreg; i++) {
        fread(&regs[i].start, 8, 1, f);
        fread(&regs[i].end, 8, 1, f);
        fread(&regs[i].off, 8, 1, f);
    }

    int found = 0;
    for (auto& r : regs) {
        size_t sz = r.end - r.start;
        if (sz < 0x1000 || sz > 0x20000000) continue;
        std::vector<char> buf(sz);
        fseek(f, r.off, SEEK_SET);
        if (fread(buf.data(), 1, sz, f) != sz) continue;

        for (size_t i = 0; i + 12 < sz; i += 4) {
            float x, y, z;
            memcpy(&x, &buf[i], 4);
            memcpy(&y, &buf[i+4], 4);
            memcpy(&z, &buf[i+8], 4);
            if (!(x != x) && !(y != y) && !(z != z) &&
                fabs(x) > 0.5 && fabs(x) < 500 &&
                fabs(y) > 0.5 && fabs(y) < 500 &&
                fabs(z) > 0.5 && fabs(z) < 500) {
                // Проверяем, что рядом нет "мусорных" огромных чисел
                printf("Vec3 @ 0x%lx: (%.2f, %.2f, %.2f)\n", r.start + i, x, y, z);
                if (++found >= 80) break;
            }
        }
        if (found >= 80) break;
    }
    if (found == 0) printf("Не найдено\n");
    fclose(f);
    return 0;
}
