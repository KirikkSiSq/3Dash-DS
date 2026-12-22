#include "texdec.h"
unsigned tex_bytes(int fmt, int w, int h) {
    switch (fmt) {
    case TF_A3I5: case TF_256COL: case TF_A5I3: return w * h;
    case TF_4COL: case TF_COMP: return w * h / 4;
    case TF_16COL: return w * h / 2;
    default: return w * h * 2;
    }
}
static unsigned short pe(const unsigned short *p, int i) { return p[i] & 0x7FFF; }
static unsigned short mix(unsigned short a, unsigned short b, int wa, int wb) {   // (a*wa + b*wb) / (wa+wb) per channel
    int r = ((a & 31) * wa + (b & 31) * wb) / (wa + wb), g = (((a >> 5) & 31) * wa + ((b >> 5) & 31) * wb) / (wa + wb),
        bl = (((a >> 10) & 31) * wa + ((b >> 10) & 31) * wb) / (wa + wb);
    return r | (g << 5) | (bl << 10);
}
void tex_decode(const TexSrc *t, unsigned short *out) {
    int w = t->w, h = t->h;
    const unsigned char *d = t->data;
    switch (t->fmt) {
    case TF_A3I5: for (int i = 0; i < w * h; i++) { int a = d[i] >> 5; out[i] = (a >= 4) ? (pe(t->pal, d[i] & 31) | 0x8000) : 0; } break;
    case TF_A5I3: for (int i = 0; i < w * h; i++) { int a = d[i] >> 3; out[i] = (a >= 16) ? (pe(t->pal, d[i] & 7) | 0x8000) : 0; } break;
    case TF_4COL: for (int i = 0; i < w * h; i++) { int c = (d[i >> 2] >> ((i & 3) * 2)) & 3; out[i] = (c == 0 && t->c0) ? 0 : (pe(t->pal, c) | 0x8000); } break;
    case TF_16COL: for (int i = 0; i < w * h; i++) { int c = (d[i >> 1] >> ((i & 1) * 4)) & 15; out[i] = (c == 0 && t->c0) ? 0 : (pe(t->pal, c) | 0x8000); } break;
    case TF_256COL: for (int i = 0; i < w * h; i++) { int c = d[i]; out[i] = (c == 0 && t->c0) ? 0 : (pe(t->pal, c) | 0x8000); } break;
    case TF_DIRECT: for (int i = 0; i < w * h; i++) { unsigned short v = d[i * 2] | (d[i * 2 + 1] << 8); out[i] = (v & 0x8000) ? v : 0; } break;
    case TF_COMP:
        for (int by = 0; by < h / 4; by++) for (int bx = 0; bx < w / 4; bx++) {
            int b = by * (w / 4) + bx;
            unsigned texels = d[b * 4] | (d[b * 4 + 1] << 8) | (d[b * 4 + 2] << 16) | ((unsigned)d[b * 4 + 3] << 24);
            unsigned ix = t->idx[b * 2] | (t->idx[b * 2 + 1] << 8);
            int mode = ix >> 14, po = (ix & 0x3FFF) * 2;
            unsigned short c[4]; int tr3 = 0;
            c[0] = pe(t->pal, po); c[1] = pe(t->pal, po + 1);
            switch (mode) {
            case 0: c[2] = pe(t->pal, po + 2); tr3 = 1; c[3] = 0; break;
            case 1: c[2] = mix(c[0], c[1], 1, 1); tr3 = 1; c[3] = 0; break;
            case 2: c[2] = pe(t->pal, po + 2); c[3] = pe(t->pal, po + 3); break;
            default: c[2] = mix(c[0], c[1], 5, 3); c[3] = mix(c[0], c[1], 3, 5); break;
            }
            for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) {
                int s = (texels >> ((y * 4 + x) * 2)) & 3;
                out[(by * 4 + y) * w + bx * 4 + x] = (tr3 && s == 3) ? 0 : (c[s] | 0x8000);
            }
        }
        break;
    }
}

static unsigned r16(const unsigned char *p) { return p[0] | (p[1] << 8); }
static unsigned r32(const unsigned char *p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((unsigned)p[3] << 24); }
int nsbtx_parse(const unsigned char *d, unsigned size, TexSrc *out, unsigned *palbytes, int max) {
    if (size < 64 || d[0] != 'B' || d[1] != 'T' || d[2] != 'X' || d[3] != '0') return 0;
    unsigned t = r32(d + 16);
    if (d[t] != 'T' || d[t + 1] != 'E' || d[t + 2] != 'X' || d[t + 3] != '0') return 0;
    unsigned blk_end = t + r32(d + t + 4);
    unsigned texData = t + r32(d + t + 0x14), compData = t + r32(d + t + 0x24), compIdx = t + r32(d + t + 0x28);
    unsigned palData = t + r32(d + t + 0x38), texInfo = t + r16(d + t + 0x0E), palInfo = t + r32(d + t + 0x34);
    int n = d[texInfo + 1]; if (n > max) n = max;
    unsigned p = texInfo + r16(d + texInfo + 6), es = r16(d + p); p += 4;
    for (int i = 0; i < n; i++) {
        const unsigned char *e = d + p + i * es; unsigned off = r16(e) * 8, par = r16(e + 2);
        TexSrc *o = &out[i];
        o->fmt = (par >> 10) & 7; o->w = 8 << ((par >> 4) & 7); o->h = 8 << ((par >> 7) & 7); o->c0 = (par >> 13) & 1;
        if (o->fmt == TF_COMP) { o->data = d + compData + off; o->idx = d + compIdx + off / 2; }
        else { o->data = d + texData + off; o->idx = 0; }
        o->pal = 0;
    }
    int np = d[palInfo + 1];
    unsigned pp = palInfo + r16(d + palInfo + 6), pes = r16(d + pp); pp += 4;
    for (int i = 0; i < np && i < n; i++) {
        unsigned off = r16(d + pp + i * pes) * 8;
        unsigned next = (i + 1 < np) ? r16(d + pp + (i + 1) * pes) * 8 : blk_end - palData;
        out[i].pal = (const unsigned short*)(d + palData + off); palbytes[i] = next - off;
    }
    return n;
}
