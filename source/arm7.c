// ARM7: sound + shared input. Talks to the ARM9 through a ring buffer in main RAM.
#include "hw.h"
#define REG_SOUNDCNT  R16(0x04000500)
#define REG_SOUNDBIAS R16(0x04000508)
#define REG_POWCNT2   R16(0x04000304)
#define REG_SPICNT    R16(0x040001C0)
#define REG_SPIDATA   R16(0x040001C2)
#define REG_EXTKEYIN  R16(0x04000136)
#define CH_CNT(c)  R32(0x04000400 + (c)*16)
#define CH_SAD(c)  R32(0x04000404 + (c)*16)
#define CH_TMR(c)  R16(0x04000408 + (c)*16)
#define CH_PNT(c)  R16(0x0400040A + (c)*16)
#define CH_LEN(c)  R32(0x0400040C + (c)*16)

static void spi_wait(void) { while (REG_SPICNT & 0x80) ; }
static void pm_write(u8 reg, u8 val) {
    spi_wait(); REG_SPICNT = 0x8000 | 0x0800 | 0x0002; REG_SPIDATA = reg;
    spi_wait(); REG_SPICNT = 0x8000 | 0x0002;          REG_SPIDATA = val; spi_wait();
}
static u8 pm_read(u8 reg) {
    spi_wait(); REG_SPICNT = 0x8000 | 0x0800 | 0x0002; REG_SPIDATA = reg | 0x80;
    spi_wait(); REG_SPICNT = 0x8000 | 0x0002;          REG_SPIDATA = 0; spi_wait();
    return REG_SPIDATA & 0xFF;
}

// ---- command handler (entries are 8 words: cmd, a, b, c, d, e)
static void handle(u32 cmd, u32 a, u32 b, u32 c, u32 d, u32 e) {
    switch (cmd) {
    case CMD_STREAM:          // a = left ring, b = right ring, c = words per ring, d = timer, e = volume
        CH_CNT(0) = 0; CH_CNT(1) = 0;
        CH_SAD(0) = a; CH_TMR(0) = (u16)d; CH_PNT(0) = 0; CH_LEN(0) = c;
        CH_SAD(1) = b; CH_TMR(1) = (u16)d; CH_PNT(1) = 0; CH_LEN(1) = c;
        CH_CNT(0) = 0x80000000u | (1u << 29) | (1u << 27) | (0u << 16)   | (e & 0x7F);
        CH_CNT(1) = 0x80000000u | (1u << 29) | (1u << 27) | (127u << 16) | (e & 0x7F);
        break;
    case CMD_STOP: CH_CNT(0) = 0; CH_CNT(1) = 0; break;
    case CMD_SFX: {           // a = left, b = right (0 = mono), c = words, d = timer, e = volume | channel << 8
        int ch = (e >> 8) & 15, vol = e & 0x7F;
        CH_CNT(ch) = 0; CH_SAD(ch) = a; CH_TMR(ch) = (u16)d; CH_PNT(ch) = 0; CH_LEN(ch) = c;
        if (b) {
            CH_CNT(ch + 1) = 0; CH_SAD(ch + 1) = b; CH_TMR(ch + 1) = (u16)d; CH_PNT(ch + 1) = 0; CH_LEN(ch + 1) = c;
            CH_CNT(ch)     = 0x80000000u | (2u << 27) | (0u << 16)   | vol;
            CH_CNT(ch + 1) = 0x80000000u | (2u << 27) | (127u << 16) | vol;
        } else CH_CNT(ch) = 0x80000000u | (2u << 27) | (64u << 16) | vol;
        break; }
    }
}

int main(void) {
    REG_POWCNT2 |= 1;
    pm_write(0, (pm_read(0) | 1) & ~2);          // sound amp on, mute off
    REG_SOUNDCNT = 0x8000 | 0x7F;
    REG_SOUNDBIAS = 0x200;
    MBOX[MB_ALIVE] = 1;
    u32 tail = 0;
    for (;;) {
        while (REG_VCOUNT != 192) ;
        MBOX[MB_XY] = REG_EXTKEYIN;
        while (tail != MBOX[6]) {
            volatile u32 *e = &MBOX[16 + (tail & 7) * 8];
            handle(e[0], e[1], e[2], e[3], e[4], e[5]);
            tail++;
        }
        while (REG_VCOUNT == 192) ;
    }
}
