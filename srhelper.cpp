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
        if (n > 0 && strstr(buf, "com.axlebolt.standoff2")) {
            pid = e->d_name;
            break;
        }
    }
    closedir(d);
    return pid;
}

static uint64_t find_base(const std::string& pid, const char* lib) {
    std::string path = "/proc/" + pid + "/maps";
    FILE* fp = fopen(path.c_str(), "r");
    if (!fp) return 0;
    char line[512];
    uint64_t base = 0;
    while (fgets(line, sizeof(line), fp)) {
        if (strstr(line, lib)) {
            sscanf(line, "%lx-", &base);
            break;
        }
    }
    fclose(fp);
    return base;
}

static bool read_mem(int memfd, uint64_t addr, void* buf, size_t size) {
    return pread(memfd, buf, size, (off_t)addr) == (ssize_t)size;
}

int main() {
    std::string pid = find_pid();
    if (pid.empty()) {
        printf("Игра не запущена\n");
        return 1;
    }
    printf("PID: %s\n", pid.c_str());
    uint64_t base = find_base(pid, "libunity.so");
    printf("libunity.so base: 0x%lx\n", base);

    std::string mempath = "/proc/" + pid + "/mem";
    int memfd = open(mempath.c_str(), O_RDONLY);
    if (memfd < 0) {
        printf("Не удалось открыть %s\n", mempath.c_str());
        return 1;
    }

    // Проверка чтения: читаем ELF-заголовок по базе
    unsigned char ehdr[16];
    if (read_mem(memfd, base, ehdr, sizeof(ehdr))) {
        printf("ELF magic: %02x %02x %02x %02x\n", ehdr[0], ehdr[1], ehdr[2], ehdr[3]);
    } else {
        printf("Не удалось прочитать память по базе\n");
    }

    close(memfd);
    return 0;
}
