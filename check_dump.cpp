#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <cstdint>

struct Region { uint64_t start, end, off; };

int main() {
    FILE* f = fopen("/data/data/com.termux/files/home/srhelper/heap_dump.bin", "rb");
    if (!f) { printf("Не открыть\n"); return 1; }
    uint32_t nreg = 0;
    fread(&nreg, 4, 1, f);
    std::vector<Region> regs(nreg);
    for (uint32_t i = 0; i < nreg; i++) {
        fread(&regs[i].start, 8, 1, f);
        fread(&regs[i].end, 8, 1, f);
        fread(&regs[i].off, 8, 1, f);
    }
    printf("Регионов: %u\n", nreg);
    int non_zero_regions = 0;
    for (uint32_t i = 0; i < nreg; i += 100) {
        size_t sz = regs[i].end - regs[i].start;
        if (sz > 0x1000) {
            char buf[16];
            fseek(f, regs[i].off, SEEK_SET);
            fread(buf, 1, 16, f);
            int nz = 0;
            for (int j = 0; j < 16; j++) if (buf[j] != 0) nz++;
            if (nz > 0) non_zero_regions++;
            printf("Регион %u (0x%lx): первые байты %02x %02x %02x %02x\n",
                   i, regs[i].start, (unsigned char)buf[0], (unsigned char)buf[1],
                   (unsigned char)buf[2], (unsigned char)buf[3]);
        }
    }
    printf("Ненулевых регионов из выборки: %d\n", non_zero_regions);
    fclose(f);
    return 0;
}
