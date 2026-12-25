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

static bool is_f(float f) {
    return !(f != f) && f > -2000.0f && f < 2000.0f;
}

int main() {
    std::string pid = find_pid();
    if (pid.empty()) { printf("Игра не запущена\n"); return 1; }
    int memfd = open(("/proc/"+pid+"/mem").c_str(), O_RDONLY);
    if (memfd < 0) { printf("Не открыть mem\n"); return 1; }

    for (int iter = 0; iter < 20; iter++) {
        printf("=== Итерация %d ===\n", iter);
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
            for (size_t i = 0; i + 0x20 < sz; i += 4) {
                float px, py, pz, qx, qy, qz, qw;
                memcpy(&px, &buf[i], 4); memcpy(&py, &buf[i+4], 4); memcpy(&pz, &buf[i+8], 4);
                memcpy(&qx, &buf[i+0xC], 4); memcpy(&qy, &buf[i+0x10], 4); memcpy(&qz, &buf[i+0x14], 4); memcpy(&qw, &buf[i+0x18], 4);
                if (is_f(px) && is_f(py) && is_f(pz) && is_f(qx) && is_f(qy) && is_f(qz) && is_f(qw) &&
                    fabs(qx) <= 1.01 && fabs(qy) <= 1.01 && fabs(qz) <= 1.01 && fabs(qw) <= 1.01 &&
                    (qx*qx + qy*qy + qz*qz + qw*qw) > 0.9f &&
                    (fabs(px) > 0.1 || fabs(py) > 0.1 || fabs(pz) > 0.1)) {
                    printf("T @ 0x%lx pos=(%.1f,%.1f,%.1f)\n", s + i, px, py, pz);
                    if (++found >= 20) break;
                }
            }
            if (found >= 20) break;
        }
        fclose(fp);
        if (found == 0) printf("Нет\n");
        sleep(2);
    }
    close(memfd);
    return 0;
}
