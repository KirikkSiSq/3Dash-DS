#ifndef TEXDEC_H
#define TEXDEC_H
// Decoder for the Nintendo DS texture formats (as stored in .ntft/.ntfp/.ntfi and NSBTX) -> RGBA5551 (bit15 = opaque)
enum { TF_A3I5 = 1, TF_4COL = 2, TF_16COL = 3, TF_256COL = 4, TF_COMP = 5, TF_A5I3 = 6, TF_DIRECT = 7 };
typedef struct {
    int fmt, w, h, c0;                 // c0: palette index 0 is transparent (palette formats)
    const unsigned char *data;         // texel data
    const unsigned char *idx;          // 4x4 compressed: index data (2 bytes per 4x4 block)
    const unsigned short *pal;         // RGB555 palette
} TexSrc;
unsigned tex_bytes(int fmt, int w, int h);        // size of the texel data
void tex_decode(const TexSrc *t, unsigned short *out);
// NSBTX (BTX0/TEX0): fills out[] with every texture (data/idx/pal point inside the file buffer); palette sizes in palbytes[]
int nsbtx_parse(const unsigned char *file, unsigned size, TexSrc *out, unsigned *palbytes, int max);
#endif
