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

        for (size_t i = 0; i + 0x20 < sz; i += 4) {
            uint8_t crouch = buf[i];
            uint8_t jump = buf[i+1];
            float speed = 0, px = 0, py = 0, pz = 0, vx = 0, vy = 0, vz = 0;
            memcpy(&speed, &buf[i+4], 4);
            memcpy(&px, &buf[i+8], 4);
            memcpy(&py, &buf[i+0xC], 4);
            memcpy(&pz, &buf[i+0x10], 4);
            memcpy(&vx, &buf[i+0x14], 4);
            memcpy(&vy, &buf[i+0x18], 4);
            memcpy(&vz, &buf[i+0x1C], 4);

            if (crouch <= 1 && jump <= 1 &&
                !(speed != speed) && speed >= 0 && speed < 100 &&
                !(px != px) && !(py != py) && !(pz != pz) &&
                (fabs(px) > 0.01 || fabs(py) > 0.01 || fabs(pz) > 0.01) &&
                fabs(px) < 500 && fabs(py) < 500 && fabs(pz) < 500 &&
                !(vx != vx) && !(vy != vy) && !(vz != vz) &&
                fabs(vx) < 100 && fabs(vy) < 100 && fabs(vz) < 100) {
                printf("Nav @ 0x%lx: crouch=%d jump=%d speed=%.1f pos=(%.2f,%.2f,%.2f) vel=(%.2f,%.2f,%.2f)\n",
                       r.start + i, crouch, jump, speed, px, py, pz, vx, vy, vz);
                if (++found >= 50) break;
            }
        }
        if (found >= 50) break;
    }
    if (found == 0) printf("Не найдено\n");
    fclose(f);
    return 0;
}
