#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <cstdint>
#include <cmath>
#include <cwchar>

struct Region { uint64_t start, end, off; };

int main() {
    FILE* rf = fopen("/data/data/com.termux/files/home/srhelper/regions.txt", "r");
    if (!rf) { printf("Не открыть regions.txt\n"); return 1; }
    std::vector<Region> regs;
    uint64_t s, e, o;
    while (fscanf(rf, "%lx %lx %lx", &s, &e, &o) == 3) {
        regs.push_back({s, e, o});
    }
    fclose(rf);
    printf("Регионов: %zu\n", regs.size());

    FILE* f = fopen("/data/data/com.termux/files/home/srhelper/heap_dump.bin", "rb");
    if (!f) { printf("Не открыть heap_dump.bin\n"); return 1; }

    const char* nick8 = "Nwealess";
    size_t nlen8 = strlen(nick8);
    const wchar_t* nick16 = L"Nwealess";
    size_t nlen16 = wcslen(nick16) * 2;

    uint64_t nick_va = 0;
    int nick_type = 0;

    for (auto& r : regs) {
        size_t sz = r.end - r.start;
        if (sz < 0x1000) continue;
        std::vector<char> buf(sz);
        fseek(f, r.off, SEEK_SET);
        if (fread(buf.data(), 1, sz, f) != sz) continue;

        for (size_t i = 0; i + nlen16 < sz; i += 2) {
            if (memcmp(&buf[i], nick16, nlen16) == 0) {
                nick_va = r.start + i;
                nick_type = 16;
                printf("Ник (UTF-16) @ VA 0x%lx (reg 0x%lx+0x%lx)\n", nick_va, r.start, i);
                break;
            }
        }
        if (nick_va) break;

        for (size_t i = 0; i + nlen8 < sz; i++) {
            if (memcmp(&buf[i], nick8, nlen8) == 0) {
                nick_va = r.start + i;
                nick_type = 8;
                printf("Ник (UTF-8) @ VA 0x%lx (reg 0x%lx+0x%lx)\n", nick_va, r.start, i);
                break;
            }
        }
        if (nick_va) break;
    }

    if (!nick_va) { printf("Ник не найден\n"); fclose(f); return 0; }

    int found = 0;
    for (auto& r : regs) {
        size_t sz = r.end - r.start;
        if (sz < 0x1000) continue;
        std::vector<char> buf(sz);
        fseek(f, r.off, SEEK_SET);
        if (fread(buf.data(), 1, sz, f) != sz) continue;

        for (size_t i = 0; i + 8 < sz; i += 8) {
            uint64_t v = 0; memcpy(&v, &buf[i], 8);
            if (v >= nick_va - 0x100 && v <= nick_va + 0x100) {
                printf("Ссылка @ VA 0x%lx -> 0x%lx\n", r.start + i, v);
                if (++found >= 10) break;
            }
        }
        if (found >= 10) break;
    }

    fclose(f);
    return 0;
}
