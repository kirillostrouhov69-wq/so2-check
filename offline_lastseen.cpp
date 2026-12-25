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

    int found = 0;
    for (auto& r : regs) {
        size_t sz = r.end - r.start;
        if (sz < 0x1000) continue;
        std::vector<char> buf(sz);
        fseek(f, r.off, SEEK_SET);
        if (fread(buf.data(), 1, sz, f) != sz) continue;

        for (size_t i = 0; i + 0x14 < sz; i += 4) {
            float ct = 0, px = 0, py = 0, pz = 0;
            uint8_t team = buf[i+0x10];
            memcpy(&ct, &buf[i], 4);
            memcpy(&px, &buf[i+4], 4);
            memcpy(&py, &buf[i+8], 4);
            memcpy(&pz, &buf[i+0xC], 4);

            if (team <= 1 &&
                !(ct != ct) && ct > 0 && ct < 1e6 &&
                !(px != px) && !(py != py) && !(pz != pz) &&
                (fabs(px) > 0.1 || fabs(py) > 0.1 || fabs(pz) > 0.1) &&
                fabs(px) < 500 && fabs(py) < 500 && fabs(pz) < 500) {
                printf("LastSeen @ 0x%lx: t=%.2f pos=(%.2f,%.2f,%.2f) team=%d\n",
                       r.start + i, ct, px, py, pz, team);
                if (++found >= 50) break;
            }
        }
        if (found >= 50) break;
    }
    if (found == 0) printf("Не найдено\n");
    fclose(f);
    return 0;
}
