#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unistd.h>
#include <fcntl.h>
#include <string>
#include <vector>
#include <dirent.h>
#include <cstdint>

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

    uint64_t target = 0x6c16b88be8ULL; // адрес ника
    int found = 0;

    FILE* fp = fopen(("/proc/"+pid+"/maps").c_str(), "r");
    char line[512];
    while (fgets(line, sizeof(line), fp)) {
        uint64_t s, e; char perms[8]{};
        if (sscanf(line, "%lx-%lx %7s", &s, &e, perms) != 3) continue;
        if (!strstr(perms, "rw-p")) continue;
        size_t sz = e - s;
        if (sz < 0x1000 || sz > 0x8000000) continue;
        std::vector<char> buf(sz);
        if (!read_mem(memfd, s, buf.data(), sz)) continue;

        for (size_t i = 0; i + 8 < sz; i += 8) {
            uint64_t v = 0;
            memcpy(&v, &buf[i], 8);
            if (v == target) {
                printf("Ссылка @ 0x%lx -> 0x%lx\n", s + i, v);
                // Выводим 0x40 байт вокруг ссылки
                size_t start = (i >= 0x40) ? i - 0x40 : 0;
                size_t end = (i + 0x40 < sz) ? i + 0x40 : sz;
                printf("Байты вокруг (0x%lx): ", s + start);
                for (size_t j = start; j < end; j++) {
                    printf("%02x ", (unsigned char)buf[j]);
                }
                printf("\n\n");
                if (++found >= 10) break;
            }
        }
        if (found >= 10) break;
    }
    fclose(fp);
    if (found == 0) printf("Ссылок не найдено\n");
    close(memfd);
    return 0;
}
