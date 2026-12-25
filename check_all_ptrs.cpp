#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unistd.h>
#include <fcntl.h>
#include <string>
#include <vector>
#include <dirent.h>
#include <cstdint>
#include <cmath>

static std::string find_pid() {
    DIR* d = opendir("/proc");
    if (!d) return "";
    struct dirent* e; std::string pid;
    while ((e = readdir(d))) {
        if (e->d_name[0] < '0' || e->d_name[0] > '9') continue;
        std::string cmd = std::string("/proc/") + e->d_name + "/cmdline";
        FILE* fp = fopen(cmd.c_str(), "r");
        if (!fp) continue;
        char buf[256]{}; size_t n = fread(buf, 1, sizeof(buf)-1, fp);
        fclose(fp);
        if (n > 0 && strstr(buf, "com.axlebolt.standoff2")) { pid = e->d_name; break; }
    }
    closedir(d);
    return pid;
}

static bool read_mem(int fd, uint64_t addr, void* buf, size_t sz) {
    return pread(fd, buf, sz, (off_t)addr) == (ssize_t)sz;
}

int main() {
    std::string pid = find_pid();
    if (pid.empty()) { printf("Игра не запущена\n"); return 1; }
    int memfd = open(("/proc/"+pid+"/mem").c_str(), O_RDONLY);
    if (memfd < 0) { printf("Не открыть mem\n"); return 1; }

    // Найдём структуру по нику ещё раз (адреса могли поменяться)
    const wchar_t* nick = L"Nwealess";
    size_t nlen = wcslen(nick) * 2;
    uint64_t nick_addr = 0;
    FILE* fp = fopen(("/proc/"+pid+"/maps").c_str(), "r");
    char line[512];
    while (fgets(line, sizeof(line), fp)) {
        uint64_t s, e; char perms[8]{};
        if (sscanf(line, "%lx-%lx %7s", &s, &e, perms) != 3) continue;
        if (!strstr(perms, "rw")) continue;
        size_t sz = e - s;
        if (sz < 0x1000 || sz > 0x8000000) continue;
        std::vector<char> buf(sz);
        if (!read_mem(memfd, s, buf.data(), sz)) continue;
        for (size_t i = 0; i + nlen < sz; i += 2) {
            if (memcmp(&buf[i], nick, nlen) == 0) { nick_addr = s + i; break; }
        }
        if (nick_addr) break;
    }
    fclose(fp);
    if (!nick_addr) { printf("Ник не найден\n"); close(memfd); return 0; }
    printf("Ник @ 0x%lx\n", nick_addr);

    // Ищем ссылку
    uint64_t ref_addr = 0;
    fp = fopen(("/proc/"+pid+"/maps").c_str(), "r");
    while (fgets(line, sizeof(line), fp)) {
        uint64_t s, e; char perms[8]{};
        if (sscanf(line, "%lx-%lx %7s", &s, &e, perms) != 3) continue;
        if (!strstr(perms, "rw")) continue;
        size_t sz = e - s;
        if (sz < 0x1000 || sz > 0x8000000) continue;
        std::vector<char> buf(sz);
        if (!read_mem(memfd, s, buf.data(), sz)) continue;
        for (size_t i = 0; i + 8 < sz; i += 8) {
            uint64_t v = 0; memcpy(&v, &buf[i], 8);
            if (v >= nick_addr - 0x100 && v <= nick_addr + 0x100) { ref_addr = s + i; break; }
        }
        if (ref_addr) break;
    }
    fclose(fp);
    if (!ref_addr) { printf("Ссылка не найдена\n"); close(memfd); return 0; }
    printf("Ссылка @ 0x%lx\n", ref_addr);

    // Читаем структуру и проходим по всем указателям
    uint8_t buf[0x200];
    if (!read_mem(memfd, ref_addr - 0x40, buf, sizeof(buf))) {
        printf("Не читается структура\n");
        close(memfd);
        return 0;
    }

    for (int off = 0; off < 0x200; off += 8) {
        uint64_t v = 0; memcpy(&v, &buf[off], 8);
        if (v < 0x1000000000ULL || v > 0x8000000000ULL) continue;
        uint8_t sub[0x40];
        if (!read_mem(memfd, v, sub, sizeof(sub))) continue;
        for (int k = 0; k + 12 <= 0x40; k += 4) {
            float x, y, z;
            memcpy(&x, &sub[k], 4);
            memcpy(&y, &sub[k+4], 4);
            memcpy(&z, &sub[k+8], 4);
            if (!(x != x) && !(y != y) && !(z != z) &&
                fabs(x) > 0.1 && fabs(x) < 500 &&
                fabs(y) > 0.1 && fabs(y) < 500 &&
                fabs(z) > 0.1 && fabs(z) < 500) {
                printf("Координаты по +0x%x -> 0x%lx: (%.2f, %.2f, %.2f)\n",
                       off - 0x40, v, x, y, z);
                break;
            }
        }
    }
    close(memfd);
    return 0;
}
