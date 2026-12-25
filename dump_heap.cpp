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

int main() {
    std::string pid = find_pid();
    if (pid.empty()) { printf("Игра не запущена\n"); return 1; }
    int memfd = open(("/proc/"+pid+"/mem").c_str(), O_RDONLY);
    if (memfd < 0) { printf("Не открыть mem\n"); return 1; }

    FILE* out = fopen("/data/data/com.termux/files/home/srhelper/heap_dump.bin", "wb");
    FILE* reg = fopen("/data/data/com.termux/files/home/srhelper/regions.txt", "w");
    if (!out || !reg) { printf("Не открыть файлы\n"); return 1; }

    FILE* fp = fopen(("/proc/"+pid+"/maps").c_str(), "r");
    char line[512];
    uint64_t total = 0;
    int nreg = 0;
    while (fgets(line, sizeof(line), fp)) {
        uint64_t s, e; char perms[8]{};
        if (sscanf(line, "%lx-%lx %7s", &s, &e, perms) != 3) continue;
        if (!strstr(perms, "rw-p")) continue;
        size_t sz = e - s;
        if (sz < 0x1000 || sz > 0x8000000) continue;

        std::vector<char> buf(sz);
        if (!pread(memfd, buf.data(), sz, (off_t)s)) continue;

        fprintf(reg, "%lx %lx %lx\n", (unsigned long)s, (unsigned long)e, (unsigned long)total);
        fwrite(buf.data(), 1, sz, out);
        total += sz;
        nreg++;
    }
    fclose(fp);
    fclose(out);
    fclose(reg);
    printf("Дамп сохранён: %d регионов, %lu байт\n", nreg, (unsigned long)total);
    close(memfd);
    return 0;
}
