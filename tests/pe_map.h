// Maps a Windows program or DLL as data on Linux. Shared by the tests.
#pragma once
#include "patch_core.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <sys/mman.h>
#include <vector>
#define MS __attribute__((ms_abi))
#define CHECK(x) do { if (!(x)) { printf("FAILED line %d: %s\n", __LINE__, #x); exit(1); } } while (0)

struct Image { uint8_t* base; uint32_t code_begin, code_end; char build[13]; };
static Image Map(const char* path, bool at_home) {
    std::ifstream f(path, std::ios::binary);
    std::vector<char> d((std::istreambuf_iterator<char>(f)), {});
    CHECK(d.size() > 1024);
    const uint8_t* pe = (uint8_t*)d.data() + *(int32_t*)&d[0x3c];
    const uint32_t size = *(uint32_t*)(pe + 24 + 56);
    void* want = at_home ? *(void**)(pe + 24 + 24) : nullptr;
    void* got = mmap(want, size, PROT_READ | PROT_WRITE | PROT_EXEC,
                     MAP_PRIVATE | MAP_ANONYMOUS | (at_home ? MAP_FIXED_NOREPLACE : 0), -1, 0);
    CHECK(got != MAP_FAILED);
    Image m = { (uint8_t*)got, 0, 0, "" };
    memcpy(m.base, d.data(), *(uint32_t*)(pe + 24 + 60));
    const uint8_t* s = pe + 24 + *(uint16_t*)(pe + 20);
    for (int i = 0; i < *(uint16_t*)(pe + 6); ++i, s += 40) {
        uint32_t vs = *(uint32_t*)(s + 8), va = *(uint32_t*)(s + 12), rs = *(uint32_t*)(s + 16), ro = *(uint32_t*)(s + 20), fl = *(uint32_t*)(s + 36);
        memcpy(m.base + va, d.data() + ro, vs < rs ? vs : rs);
        if ((fl & 0x20000000) && !m.code_end) { m.code_begin = va; m.code_end = va + vs; }
        if (!m.build[0] && (fl & 0x40000040) == 0x40000040 && !(fl & 0x20000000)) FindBuildId(m.base + va, vs, m.build);
    }
    return m;
}
static void* Export(const Image& m, const char* name) {
    const uint8_t* b = m.base; const uint8_t* e = b + *(uint32_t*)(b + *(int32_t*)(b + 0x3c) + 24 + 112);
    const uint32_t* fn = (uint32_t*)(b + *(uint32_t*)(e + 28)); const uint32_t* nm = (uint32_t*)(b + *(uint32_t*)(e + 32));
    const uint16_t* od = (uint16_t*)(b + *(uint32_t*)(e + 36));
    for (uint32_t i = 0; i < *(uint32_t*)(e + 24); ++i) if (!strcmp((char*)b + nm[i], name)) return (void*)(b + fn[od[i]]);
    return nullptr;
}

