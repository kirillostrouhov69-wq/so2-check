#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unistd.h>
#include <fcntl.h>
#include <string>
#include <vector>
#include <dirent.h>
#include <cstdint>

struct Seg { uint64_t start, end; uint64_t off; std::string perms; };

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

static std::vector<Seg> read_segs(const std::string& pid, const char* lib) {
    std::vector<Seg> out;
    FILE* fp = fopen(("/proc/"+pid+"/maps").c_str(), "r");
    if (!fp) return out;
    char line[512];
    while (fgets(line, sizeof(line), fp)) {
        if (!strstr(line, lib)) continue;
        Seg s; char perms[8]{};
        if (sscanf(line, "%lx-%lx %7s %lx", &s.start, &s.end, perms, &s.off) == 4) {
            s.perms = perms;
            out.push_back(s);
        }
    }
    fclose(fp);
    return out;
}

static bool read_mem(int fd, uint64_t addr, void* buf, size_t sz) {
    return pread(fd, buf, sz, (off_t)addr) == (ssize_t)sz;
}

static uint64_t read_ptr(int fd, uint64_t addr) {
    uint64_t v = 0;
    read_mem(fd, addr, &v, 8);
    return v;
}

static uint64_t rva_to_va(const std::vector<Seg>& segs, uint64_t rva) {
    for (auto& s : segs) {
        uint64_t sz = s.end - s.start;
        if (rva >= s.off && rva < s.off + sz) {
            return s.start + (rva - s.off);
        }
    }
    return 0;
}

int main() {
    std::string pid = find_pid();
    if (pid.empty()) { printf("Игра не запущена\n"); return 1; }
    auto segs = read_segs(pid, "libunity.so");
    printf("PID %s, сегментов libunity.so: %zu\n", pid.c_str(), segs.size());
    for (auto& s : segs) {
        printf("  %lx-%lx %s off=%lx\n", s.start, s.end, s.perms.c_str(), s.off);
    }

    int memfd = open(("/proc/"+pid+"/mem").c_str(), O_RDONLY);
    if (memfd < 0) { printf("Не открыть mem\n"); return 1; }

    uint64_t rva = 0xD034258; // LagCompensationUtils_TypeInfo
    uint64_t va = rva_to_va(segs, rva);
    printf("RVA 0x%lx -> VA 0x%lx\n", rva, va);

    if (va == 0) { printf("RVA не попал ни в один сегмент\n"); close(memfd); return 0; }

    uint64_t klass = read_ptr(memfd, va);
    printf("Il2CppClass* = 0x%lx\n", klass);

    if (klass) {
        uint64_t static_fields = read_ptr(memfd, klass + 0x118);
        printf("static_fields = 0x%lx\n", static_fields);
        uint64_t uuiq = read_ptr(memfd, static_fields + 0x18);
        printf("uuiq = 0x%lx\n", uuiq);
        if (uuiq) {
            uint64_t buckets = read_ptr(memfd, uuiq + 0x10);
            uint64_t entries = read_ptr(memfd, uuiq + 0x18);
            int count = 0;
            read_mem(memfd, uuiq + 0x20, &count, 4);
            printf("buckets=0x%lx entries=0x%lx count=%d\n", buckets, entries, count);
        }
    }
    close(memfd);
    return 0;
}
