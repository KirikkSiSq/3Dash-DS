// host test: decode a native texture and write a raw RGBA file (checked against the PNG by tools/textest.py)
#include <stdio.h>
#include <stdlib.h>
#include "../source/texdec.h"
static unsigned char *rd(const char *p, long *n) { FILE *f = fopen(p, "rb"); if (!f) return 0; fseek(f, 0, SEEK_END); *n = ftell(f); fseek(f, 0, SEEK_SET); unsigned char *b = malloc(*n + 4); fread(b, 1, *n, f); fclose(f); return b; }
int main(int c, char **v) {   // textest base fmt w h c0 out.rgba
    char p[512]; long n, m, k; TexSrc t = {0};
    t.fmt = atoi(v[2]); t.w = atoi(v[3]); t.h = atoi(v[4]); t.c0 = atoi(v[5]);
    snprintf(p, 512, "%s.ntft", v[1]); t.data = rd(p, &n);
    snprintf(p, 512, "%s.ntfp", v[1]); t.pal = (unsigned short*)rd(p, &m);
    snprintf(p, 512, "%s.ntfi", v[1]); t.idx = rd(p, &k);
    unsigned short *o = malloc(t.w * t.h * 2); tex_decode(&t, o);
    FILE *f = fopen(v[6], "wb"); for (int i = 0; i < t.w * t.h; i++) { unsigned short x = o[i]; unsigned char q[4] = { (x & 31) << 3 | (x & 31) >> 2, ((x >> 5) & 31) << 3 | ((x >> 5) & 31) >> 2, ((x >> 10) & 31) << 3 | ((x >> 10) & 31) >> 2, (x & 0x8000) ? 255 : 0 }; fwrite(q, 1, 4, f); }
    fclose(f); return 0;
}
