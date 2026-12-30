/* seticon <app.exe> <icon.ico>
 * Writes the icon into the executable's resources (RT_ICON entries plus RT_GROUP_ICON 1), so
 * Explorer, the taskbar and shortcuts show it. Blood links no resource files, so the packaging
 * script runs this after `blood build`. Build: clang -O2 seticon.c -o seticon.exe */
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#pragma pack(push, 1)
typedef struct { uint8_t w, h, colors, reserved; uint16_t planes, bits; uint32_t size, offset; } IcoEntry;
typedef struct { uint8_t w, h, colors, reserved; uint16_t planes, bits; uint32_t size; uint16_t id; } GrpEntry;
#pragma pack(pop)

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "usage: seticon <app.exe> <icon.ico>\n");
        return 2;
    }
    FILE *f = fopen(argv[2], "rb");
    if (!f) { fprintf(stderr, "cannot open %s\n", argv[2]); return 1; }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *ico = malloc((size_t)n);
    if (!ico || fread(ico, 1, (size_t)n, f) != (size_t)n) { fclose(f); fprintf(stderr, "cannot read icon\n"); return 1; }
    fclose(f);
    uint16_t count = *(uint16_t *)(ico + 4);
    if (n < 6 || *(uint16_t *)(ico + 2) != 1 || count == 0 || 6 + 16L * count > n) {
        fprintf(stderr, "not an .ico file\n");
        return 1;
    }
    IcoEntry *e = (IcoEntry *)(ico + 6);
    size_t grp_len = 6 + sizeof(GrpEntry) * count;
    uint8_t *grp = calloc(1, grp_len);
    memcpy(grp, ico, 6);
    HANDLE h = BeginUpdateResourceA(argv[1], FALSE);
    if (!h) { fprintf(stderr, "cannot open %s for update (is it running?)\n", argv[1]); return 1; }
    for (uint16_t i = 0; i < count; i++) {
        if ((long)e[i].offset + (long)e[i].size > n) { fprintf(stderr, "bad entry\n"); return 1; }
        if (!UpdateResourceA(h, (LPCSTR)RT_ICON, MAKEINTRESOURCEA(i + 1), MAKELANGID(LANG_NEUTRAL, SUBLANG_NEUTRAL),
                             ico + e[i].offset, e[i].size)) {
            fprintf(stderr, "cannot write icon %u\n", i + 1);
            return 1;
        }
        GrpEntry *g = (GrpEntry *)(grp + 6) + i;
        g->w = e[i].w; g->h = e[i].h; g->colors = e[i].colors; g->reserved = 0;
        g->planes = e[i].planes; g->bits = e[i].bits; g->size = e[i].size; g->id = (uint16_t)(i + 1);
    }
    if (!UpdateResourceA(h, (LPCSTR)RT_GROUP_ICON, MAKEINTRESOURCEA(1), MAKELANGID(LANG_NEUTRAL, SUBLANG_NEUTRAL),
                         grp, (DWORD)grp_len)) {
        fprintf(stderr, "cannot write icon group\n");
        return 1;
    }
    if (!EndUpdateResourceA(h, FALSE)) { fprintf(stderr, "cannot save %s\n", argv[1]); return 1; }
    printf("icon set: %u sizes\n", count);
    return 0;
}
