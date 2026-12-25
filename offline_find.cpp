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

    // Загружаем все регионы в память (1.6 ГБ — может быть много, но попробуем)
    // Ищем ник
    const wchar_t* nick = L"Nwealess";
    size_t nlen = wcslen(nick) * 2;
    uint64_t nick_va = 0;

    for (auto& r : regs) {
        size_t sz = r.end - r.start;
        if (sz < 0x1000 || sz > 0x8000000) continue;
        std::vector<char> buf(sz);
        fseek(f, r.off, SEEK_SET);
        if (fread(buf.data(), 1, sz, f) != sz) continue;
        for (size_t i = 0; i + nlen < sz; i += 2) {
            if (memcmp(&buf[i], nick, nlen) == 0) {
                nick_va = r.start + i;
                printf("Ник @ VA 0x%lx (reg 0x%lx+0x%lx)\n", nick_va, r.start, i);
                break;
            }
        }
        if (nick_va) break;
    }

    if (!nick_va) { printf("Ник не найден\n"); fclose(f); return 0; }

    // Ищем ссылки на ник
    int found = 0;
    for (auto& r : regs) {
        size_t sz = r.end - r.start;
        if (sz < 0x1000 || sz > 0x8000000) continue;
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
