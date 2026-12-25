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

struct MapRegion { uint64_t start, end; std::string perms; };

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

static std::vector<MapRegion> read_maps(const std::string& pid) {
    std::vector<MapRegion> out;
    FILE* fp = fopen(("/proc/"+pid+"/maps").c_str(), "r");
    if (!fp) return out;
    char line[512];
    while (fgets(line, sizeof(line), fp)) {
        MapRegion r;
        char perms[8]{};
        if (sscanf(line, "%lx-%lx %7s", &r.start, &r.end, perms) == 3) {
            r.perms = perms;
            if (r.perms.find("rw-p") != std::string::npos) out.push_back(r);
        }
    }
    fclose(fp);
    return out;
}

static bool read_mem(int fd, uint64_t addr, void* buf, size_t sz) {
    return pread(fd, buf, sz, (off_t)addr) == (ssize_t)sz;
}

static bool is_finite(float f) {
    return !(f != f) && f > -10000.0f && f < 10000.0f;
}

int main() {
    std::string pid = find_pid();
    if (pid.empty()) { printf("Игра не запущена\n"); return 1; }
    int memfd = open(("/proc/"+pid+"/mem").c_str(), O_RDONLY);
    if (memfd < 0) { printf("Не открыть mem\n"); return 1; }
    auto regions = read_maps(pid);
    printf("PID %s, rw-p регионов: %zu\n", pid.c_str(), regions.size());

    int found = 0;
    for (auto& r : regions) {
        size_t size = r.end - r.start;
        if (size < 0x1000 || size > 0x4000000) continue;
        std::vector<uint8_t> buf(size);
        if (!read_mem(memfd, r.start, buf.data(), size)) continue;
        for (size_t i = 0; i + 0x14 < size; i += 4) {
            float ct = 0, px = 0, py = 0, pz = 0;
            uint8_t team = buf[i+0x10];
            memcpy(&ct, &buf[i+0x0], 4);
            memcpy(&px, &buf[i+0x4], 4);
            memcpy(&py, &buf[i+0x8], 4);
            memcpy(&pz, &buf[i+0xC], 4);
            if (team <= 1 && is_finite(ct) && ct > 0 &&
                is_finite(px) && is_finite(py) && is_finite(pz) &&
                (fabs(px) > 0.1 || fabs(py) > 0.1 || fabs(pz) > 0.1)) {
                printf("LastSeen @ 0x%lx: t=%.2f pos=(%.1f,%.1f,%.1f) team=%d\n",
                       r.start + i, ct, px, py, pz, team);
                if (++found >= 30) { printf("...\n"); break; }
            }
        }
        if (found >= 30) break;
    }
    if (found == 0) printf("Ничего не найдено\n");
    close(memfd);
    return 0;
}
