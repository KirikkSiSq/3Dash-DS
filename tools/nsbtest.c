#include <stdio.h>
#include <stdlib.h>
#include "../source/texdec.h"
int main(int c, char **v) {   // nsbtest file.nsbtx outprefix  -> one RGBA file per texture
    FILE *f = fopen(v[1], "rb"); fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    unsigned char *b = malloc(n + 8); fread(b, 1, n, f); fclose(f);
    TexSrc t[16]; unsigned pb[16]; int k = nsbtx_parse(b, n, t, pb, 16);
    for (int i = 0; i < k; i++) {
        unsigned short *o = malloc(t[i].w * t[i].h * 2); tex_decode(&t[i], o);
        char p[512]; snprintf(p, 512, "%s%d_%d_%d_%d.rgba", v[2], i, t[i].w, t[i].h, t[i].fmt); FILE *q = fopen(p, "wb");
        for (int j = 0; j < t[i].w * t[i].h; j++) { unsigned short x = o[j]; unsigned char r[4] = { (x & 31) << 3 | (x & 31) >> 2, ((x >> 5) & 31) << 3 | ((x >> 5) & 31) >> 2, ((x >> 10) & 31) << 3 | ((x >> 10) & 31) >> 2, (x & 0x8000) ? 255 : 0 }; fwrite(r, 1, 4, q); }
        fclose(q);
    }
    printf("%d textures\n", k); return 0;
}
