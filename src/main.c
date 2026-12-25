// Não Fume: O Homebrew (libdragon, branch preview)
#include <libdragon.h>
#include <string.h>

// Fonte 5x7 própria: só as letras usadas no jogo. '@' representa o Ã.
static const char FONTE_CHARS[] = "ABCDEFGHIJLMNOPQRSTUVXZ:-";
static const uint8_t FONTE[][7] = {
    {14,17,17,31,17,17,17}, {30,17,17,30,17,17,30}, {14,17,16,16,16,17,14},
    {30,17,17,17,17,17,30}, {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16},
    {14,17,16,23,17,17,15}, {17,17,17,31,17,17,17}, {14,4,4,4,4,4,14},
    {7,2,2,2,2,18,12},      {16,16,16,16,16,16,31}, {17,27,21,21,17,17,17},
    {17,25,21,19,17,17,17}, {14,17,17,17,17,17,14}, {30,17,17,30,16,16,16},
    {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17}, {15,16,16,14,1,1,30},
    {31,4,4,4,4,4,4},       {17,17,17,17,17,17,14}, {17,17,17,17,17,10,4},
    {17,17,10,4,10,17,17},  {31,1,2,4,8,16,31},     {0,4,4,0,4,4,0},
    {0,0,0,31,0,0,0},
};

static const char ALVO[] = "N@O VOU FUMAR";
#define TAM 13

// Teclado 7 x 4. ' ' = espaço, '<' = apagar.
static const char TECLAS[4][8] = { "ABCDEFG", "HIJLMNO", "PQRSTUV", "XZ@ <  " };
static const int COLUNAS[4] = { 7, 7, 7, 5 };

static void ret(int x, int y, int w, int h, color_t c) {
    rdpq_set_mode_fill(c);
    rdpq_fill_rectangle(x, y, x + w, y + h);
}

static void letra(int x, int y, char c, int e, color_t cor) {
    if (c == '@') {   // A com til
        static const uint8_t TIL[2] = { 13, 22 };
        for (int l = 0; l < 2; l++)
            for (int b = 0; b < 5; b++)
                if (TIL[l] & (16 >> b)) ret(x + b*e, y + (l-3)*e, e, e, cor);
        c = 'A';
    }
    const char *p = strchr(FONTE_CHARS, c);
    if (!c || !p) return;
    const uint8_t *g = FONTE[p - FONTE_CHARS];
    for (int l = 0; l < 7; l++)
        for (int b = 0; b < 5; b++)
            if (g[l] & (16 >> b)) ret(x + b*e, y + l*e, e, e, cor);
}

static void texto(int y, const char *s, int e, color_t cor) {
    int x = 160 - (int)strlen(s) * 3 * e;
    for (; *s; s++, x += 6*e) letra(x, y, *s, e, cor);
}

static void tela(const char *digitado, int n, int cx, int cy, bool errou) {
    color_t branco = RGBA32(240,240,230,255), amarelo = RGBA32(255,205,40,255);
    color_t fundo = RGBA32(20,30,50,255), vermelho = RGBA32(230,60,50,255);
    surface_t *d = display_get();
    rdpq_attach(d, NULL);
    ret(0, 0, 320, 240, fundo);

    texto(22, "N@O FUME", 3, amarelo);
    texto(54, "DIGITE: N@O VOU FUMAR", 1, branco);

    for (int i = 0; i < TAM; i++) {
        int x = 43 + i*18;
        if (i < n) letra(x, 76, digitado[i], 2, errou ? vermelho : branco);
        if (ALVO[i] != ' ') ret(x, 93, 10, 2, errou ? vermelho : amarelo);
    }

    for (int l = 0; l < 4; l++) {
        for (int c = 0; c < COLUNAS[l]; c++) {
            int x = 55 + c*30, y = 108 + l*24;
            bool sel = (l == cy && c == cx);
            color_t cor = sel ? fundo : branco;
            if (sel) ret(x, y, 28, 22, amarelo);
            char t = TECLAS[l][c];
            if (t == ' ')      ret(x + 6, y + 14, 16, 2, cor);   // espaço
            else if (t == '<') { ret(x + 8, y + 10, 14, 2, cor); // apagar
                                 ret(x + 8, y + 8, 2, 6, cor);
                                 ret(x + 6, y + 10, 2, 2, cor); }
            else letra(x + 9, y + 7, t, 2, cor);
        }
    }
    texto(212, errou ? "TENTE DE NOVO" : "A: DIGITAR  B: APAGAR", 1,
          errou ? vermelho : branco);
    rdpq_detach_show();
}

static void digitar_frase(void) {
    char s[TAM + 1] = {0};
    int n = 0, cx = 0, cy = 0;
    bool errou = false;

    display_init(RESOLUTION_320x240, DEPTH_16_BPP, 3, GAMMA_NONE, FILTERS_RESAMPLE);
    while (1) {
        joypad_poll();
        joypad_buttons_t b = joypad_get_buttons_pressed(JOYPAD_PORT_1);
        int dx = joypad_get_axis_pressed(JOYPAD_PORT_1, JOYPAD_AXIS_STICK_X);
        int dy = -joypad_get_axis_pressed(JOYPAD_PORT_1, JOYPAD_AXIS_STICK_Y);
        if (b.d_left) dx = -1;
        if (b.d_right) dx = 1;
        if (b.d_up) dy = -1;
        if (b.d_down) dy = 1;

        cy = (cy + dy + 4) % 4;
        if (cx >= COLUNAS[cy]) cx = COLUNAS[cy] - 1;
        cx = (cx + dx + COLUNAS[cy]) % COLUNAS[cy];

        char t = b.a ? TECLAS[cy][cx] : 0;
        if ((b.b || t == '<') && n > 0) { s[--n] = 0; errou = false; }
        else if (t && t != '<' && n < TAM) {
            s[n++] = t;
            if (n == TAM) {
                if (strcmp(s, ALVO) == 0) break;
                errou = true;
            }
        }
        tela(s, n, cx, cy, errou);
    }
    rspq_wait();
    display_close();
}

int main(void) {
    joypad_init();
    debug_init_emulog();
    debug_init_usblog();
    dfs_init(DFS_DEFAULT_LOCATION);
    rdpq_init();
    yuv_init();
    audio_init(32000, 4);
    mixer_init(8);
    video_register_codec(&h264_codec);

    while (1) {
        digitar_frase();
        fmv_play("rom:/movie.h264", &(fmv_parms_t){ .loop = false });
    }
}
