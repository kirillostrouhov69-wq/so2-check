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
    printf("Регионов: %u\n", nreg);

    int found = 0;
    for (auto& r : regs) {
        size_t sz = r.end - r.start;
        if (sz < 0x1000 || sz > 0x20000000) continue;
        std::vector<char> buf(sz);
        fseek(f, r.off, SEEK_SET);
        if (fread(buf.data(), 1, sz, f) != sz) continue;

        for (size_t i = 0; i + 0x20 < sz; i += 4) {
            float px, py, pz, qx, qy, qz, qw;
            memcpy(&px, &buf[i], 4);
            memcpy(&py, &buf[i+4], 4);
            memcpy(&pz, &buf[i+8], 4);
            memcpy(&qx, &buf[i+0xC], 4);
            memcpy(&qy, &buf[i+0x10], 4);
            memcpy(&qz, &buf[i+0x14], 4);
            memcpy(&qw, &buf[i+0x18], 4);
            if (!(px != px) && !(py != py) && !(pz != pz) &&
                !(qx != qx) && !(qy != qy) && !(qz != qz) && !(qw != qw) &&
                fabs(px) > 0.1 && fabs(px) < 500 &&
                fabs(py) > 0.1 && fabs(py) < 500 &&
                fabs(pz) > 0.1 && fabs(pz) < 500 &&
                fabs(qx) <= 1.01 && fabs(qy) <= 1.01 && fabs(qz) <= 1.01 && fabs(qw) <= 1.01 &&
                (qx*qx + qy*qy + qz*qz + qw*qw) > 0.9f &&
                (qx*qx + qy*qy + qz*qz + qw*qw) < 1.1f) {
                printf("Transform @ 0x%lx: pos=(%.2f, %.2f, %.2f)\n", r.start + i, px, py, pz);
                if (++found >= 50) break;
            }
        }
        if (found >= 50) break;
    }
    if (found == 0) printf("Не найдено\n");
    fclose(f);
    return 0;
}
