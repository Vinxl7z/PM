/* Purple Mayhem PS2 - Etapa 3 (esqueleto)
 * Objetivo: abrir video, detectar ate 4 controles (portas + Multitap)
 * e mover um quadrado colorido por jogador com o analogico esquerdo.
 * AINDA NAO COMPILADO/TESTADO. Confira cada API no ps2sdk. */
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <stdio.h>
#include <string.h>
#include <libpad.h>
#include <libmtap.h>
#include <gsKit.h>
#include <dmaKit.h>

#define MAX_PLAYERS 4

typedef struct { int port, slot, active; float x, y; } Player;

static char padBuf[2][4][256] __attribute__((aligned(64)));
static Player players[MAX_PLAYERS];
static int nplayers = 0;

static void load_modules(void)
{
    SifInitRpc(0);
    SifLoadModule("rom0:XSIO2MAN", 0, NULL);
    SifLoadModule("rom0:XPADMAN", 0, NULL);
    SifLoadModule("rom0:XMTAPMAN", 0, NULL);
}

static void init_pads(void)
{
    mtapInit();
    padInit(0);
    for (int port = 0; port < 2; port++) {
        mtapPortOpen(port);
        int slots = (mtapGetConnection(port) == 1) ? 4 : 1;
        for (int slot = 0; slot < slots && nplayers < MAX_PLAYERS; slot++) {
            padPortOpen(port, slot, padBuf[port][slot]);
            players[nplayers].port = port;
            players[nplayers].slot = slot;
            players[nplayers].active = 1;
            players[nplayers].x = 100.0f + 120.0f * nplayers;
            players[nplayers].y = 200.0f;
            nplayers++;
        }
    }
}

static void read_player(Player *p)
{
    struct padButtonStatus b;
    int st = padGetState(p->port, p->slot);
    if (st != PAD_STATE_STABLE && st != PAD_STATE_FINDCTP1) return;
    if (!padRead(p->port, p->slot, &b)) return;
    int dx = (int)b.ljoy_h - 128, dy = (int)b.ljoy_v - 128;
    if (dx > -30 && dx < 30) dx = 0;
    if (dy > -30 && dy < 30) dy = 0;
    p->x += dx / 32.0f;
    p->y += dy / 32.0f;
}

int main(void)
{
    load_modules();

    GSGLOBAL *gs = gsKit_init_global();
    gs->ZBuffering = GS_SETTING_OFF;
    dmaKit_init(D_CTRL_RELE_OFF, D_CTRL_MFD_OFF, D_CTRL_STS_UNSPEC,
                D_CTRL_STD_OFF, D_CTRL_RCYC_8, 1 << DMA_CHANNEL_GIF);
    dmaKit_chan_init(DMA_CHANNEL_GIF);
    gsKit_init_screen(gs);
    gsKit_mode_switch(gs, GS_ONESHOT);

    init_pads();

    u64 cols[MAX_PLAYERS] = {
        GS_SETREG_RGBAQ(255, 107, 107, 0x80, 0),
        GS_SETREG_RGBAQ(79, 209, 255, 0x80, 0),
        GS_SETREG_RGBAQ(125, 255, 155, 0x80, 0),
        GS_SETREG_RGBAQ(255, 211, 77, 0x80, 0)
    };
    u64 bg = GS_SETREG_RGBAQ(18, 11, 34, 0x00, 0);

    for (;;) {
        gsKit_clear(gs, bg);
        for (int i = 0; i < nplayers; i++) {
            read_player(&players[i]);
            gsKit_prim_sprite(gs, players[i].x, players[i].y,
                              players[i].x + 32, players[i].y + 32, 1, cols[i]);
        }
        gsKit_queue_exec(gs);
        gsKit_sync_flip(gs);
    }
    return 0;
}
