#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unistd.h>
#include <fcntl.h>
#include <string>
#include <vector>
#include <dirent.h>
#include <cstdint>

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

int main() {
    std::string pid = find_pid();
    if (pid.empty()) { printf("Игра не запущена\n"); return 1; }
    int memfd = open(("/proc/"+pid+"/mem").c_str(), O_RDONLY);
    if (memfd < 0) { printf("Не открыть mem\n"); return 1; }
    auto regions = read_maps(pid);
    printf("PID %s, rw-p регионов: %zu\n", pid.c_str(), regions.size());

    for (auto& r : regions) {
        size_t size = r.end - r.start;
        if (size < 0x1000 || size > 0x4000000) continue;
        std::vector<uint8_t> buf(size);
        if (!read_mem(memfd, r.start, buf.data(), size)) continue;
        for (size_t i = 0; i + 0x34 < size; i += 4) {
            uint8_t team = buf[i+8];
            uint8_t local = buf[i+9];
            uint8_t dead = buf[i+16];
            uint64_t nameptr = 0;
            memcpy(&nameptr, &buf[i+0x18], 8);
            uint16_t kills = 0, deaths = 0;
            memcpy(&kills, &buf[i+0x22], 2);
            memcpy(&deaths, &buf[i+0x24], 2);

            if ((team <= 1) && (local <= 1) && (dead <= 1) &&
                (kills < 200) && (deaths < 200) &&
                (nameptr > 0x1000000000ULL) && (nameptr < 0x8000000000ULL)) {
                printf("Candidate @ 0x%lx: team=%d local=%d dead=%d K=%d D=%d name=0x%lx\n",
                       r.start + i, team, local, dead, kills, deaths, nameptr);
            }
        }
    }
    close(memfd);
    return 0;
}
