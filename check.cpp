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
    struct dirent* e;
    std::string pid;
    while ((e = readdir(d))) {
        if (e->d_name[0] < '0' || e->d_name[0] > '9') continue;
        std::string cmd = std::string("/proc/") + e->d_name + "/cmdline";
        FILE* fp = fopen(cmd.c_str(), "r");
        if (!fp) continue;
        char buf[256]{};
        size_t n = fread(buf, 1, sizeof(buf)-1, fp);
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

    uint64_t va1 = 0x6caa9f2258ULL; // первый сегмент
    uint64_t va2 = 0x6dfcc25000ULL + (0xD034258ULL - 0xCC92000ULL); // rw-p
    printf("VA1 (r--p): 0x%lx\n", va1);
    printf("VA2 (rw-p): 0x%lx\n", va2);

    uint8_t buf[16];
    if (read_mem(memfd, va1, buf, 16)) {
        printf("VA1 bytes: ");
        for (int i = 0; i < 16; i++) printf("%02x ", buf[i]);
        printf("\n");
    }
    if (read_mem(memfd, va2, buf, 16)) {
        printf("VA2 bytes: ");
        for (int i = 0; i < 16; i++) printf("%02x ", buf[i]);
        printf("\n");
    }
    close(memfd);
    return 0;
}
