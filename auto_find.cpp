#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unistd.h>
#include <fcntl.h>
#include <string>
#include <vector>
#include <dirent.h>
#include <cstdint>
#include <cwchar>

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

    const wchar_t* nick = L"Nwealess";
    size_t nlen = wcslen(nick) * 2;
    std::vector<uint64_t> nick_addrs;

    FILE* fp = fopen(("/proc/"+pid+"/maps").c_str(), "r");
    char line[512];
    std::vector<std::pair<uint64_t,uint64_t>> rw_regions;
    while (fgets(line, sizeof(line), fp)) {
        uint64_t s, e; char perms[8]{};
        if (sscanf(line, "%lx-%lx %7s", &s, &e, perms) != 3) continue;
        if (!strstr(perms, "rw")) continue;
        size_t sz = e - s;
        if (sz < 0x1000 || sz > 0x8000000) continue;
        rw_regions.push_back({s, e});
        std::vector<char> buf(sz);
        if (!read_mem(memfd, s, buf.data(), sz)) continue;
        for (size_t i = 0; i + nlen < sz; i += 2) {
            if (memcmp(&buf[i], nick, nlen) == 0) {
                nick_addrs.push_back(s + i);
                printf("Ник @ 0x%lx\n", s + i);
            }
        }
    }
    fclose(fp);

    if (nick_addrs.empty()) { printf("Ник не найден\n"); close(memfd); return 0; }

    uint64_t nick_addr = nick_addrs[0];
    int found = 0;
    for (auto& r : rw_regions) {
        uint64_t s = r.first, e = r.second;
        size_t sz = e - s;
        std::vector<char> buf(sz);
        if (!read_mem(memfd, s, buf.data(), sz)) continue;
        for (size_t i = 0; i + 8 < sz; i += 8) {
            uint64_t v = 0;
            memcpy(&v, &buf[i], 8);
            if (v >= nick_addr - 0x200 && v <= nick_addr + 0x200) {
                printf("Ссылка @ 0x%lx -> 0x%lx\n", s + i, v);
                uint64_t ref = s + i;
                uint8_t dump[0x80];
                if (read_mem(memfd, ref - 0x20, dump, sizeof(dump))) {
                    printf("Байты вокруг 0x%lx:\n", ref);
                    for (int j = 0; j < 0x80; j++) {
                        if (j % 16 == 0) printf("\n0x%lx: ", ref - 0x20 + j);
                        printf("%02x ", dump[j]);
                    }
                    printf("\n");
                }
                if (++found >= 5) break;
            }
        }
        if (found >= 5) break;
    }
    if (found == 0) printf("Ссылок нет\n");
    close(memfd);
    return 0;
}
