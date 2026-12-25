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

    uint64_t ptrs[] = {0x6d90258ac0ULL, 0x6d91e21070ULL, 0x6c09f42000ULL, 0x6d90255540ULL};
    for (int p = 0; p < 4; p++) {
        printf("=== PTR 0x%lx ===\n", ptrs[p]);
        uint8_t buf[0x80];
        if (read_mem(memfd, ptrs[p], buf, sizeof(buf))) {
            for (int i = 0; i < 0x80; i += 8) {
                uint64_t v = 0; memcpy(&v, &buf[i], 8);
                printf("+0x%02x: 0x%016lx\n", i, v);
            }
        } else {
            printf("Не читается\n");
        }
    }
    close(memfd);
    return 0;
}
