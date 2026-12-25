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

    uint64_t ptr = 0x6593e0b000ULL; // из +0x10 дампа
    uint8_t buf[0x100];
    if (!read_mem(memfd, ptr, buf, sizeof(buf))) {
        printf("Не читается 0x%lx\n", ptr);
        close(memfd);
        return 0;
    }

    printf("Дамп 0x%lx:\n", ptr);
    for (int i = 0; i < 0x100; i += 16) {
        printf("+0x%02x: ", i);
        for (int j = 0; j < 16; j++) printf("%02x ", buf[i+j]);
        printf("\n");
    }

    printf("\nПоиск float-троек:\n");
    for (int i = 0; i + 12 <= 0x100; i += 4) {
        float x, y, z;
        memcpy(&x, &buf[i], 4);
        memcpy(&y, &buf[i+4], 4);
        memcpy(&z, &buf[i+8], 4);
        if (!(x != x) && !(y != y) && !(z != z) &&
            fabs(x) > 0.1 && fabs(x) < 500 &&
            fabs(y) > 0.1 && fabs(y) < 500 &&
            fabs(z) > 0.1 && fabs(z) < 500) {
            printf("+0x%02x: (%.2f, %.2f, %.2f)\n", i, x, y, z);
        }
    }
    close(memfd);
    return 0;
}
