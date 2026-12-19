/*
 * AstroClicker - programa nativo para Windows (nao precisa de Python).
 * Interface Win32 pura.
 *
 * Recursos: intervalo, variacao, botao, simples/duplo, repeticao, posicao,
 * sequencia de pontos, perfis salvos, parar apos X min / iniciar em horario,
 * atalho livre, estatisticas, bandeja, aviso de atualizacao, PT/EN.
 */
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <wininet.h>
#include <shellapi.h>
#include <mmsystem.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#ifndef BUILD_NUMBER
#define BUILD_NUMBER 0
#endif

#define WM_TRAY (WM_APP + 1)
#define WM_UPD  (WM_APP + 2)
#define MAXSEQ  64

/* ------------------------------------------------------------------ textos */
enum {
    T_INTERVAL, T_H, T_MIN, T_S, T_MS, T_JIT, T_CLICK, T_BUTTON, T_LEFT, T_RIGHT,
    T_MIDDLE, T_TYPE, T_SINGLE, T_DOUBLE, T_REPEAT_G, T_UNTIL, T_REPEAT, T_TIMES,
    T_POS_G, T_AT_MOUSE, T_FIXED, T_UNDEF, T_CAPTURE, T_POSWAIT, T_HOT_G, T_HOTKEY,
    T_PRESSKEY, T_DELAY, T_START, T_STOP, T_IDLE, T_RUN, T_WAIT, T_HINT, T_SEQ_G,
    T_SEQ_USE, T_SEQ_ADD, T_SEQ_DEL, T_SEQ_CLR, T_SEQ_HINT, T_PROF_G, T_SAVE, T_LOAD,
    T_DEL, T_PROF_NAME, T_PROF_NF, T_SCH_G, T_STOPMIN, T_SCHED, T_STAT_G, T_CPS,
    T_LAST, T_SESSION, T_TRAY, T_LANG, T_UPDATE, T_INVALID, T_ERR_FIXPOS, T_ERR_REP,
    T_ERR_SEQ, T_ERR_SCH, T_OPEN, T_TOGGLE, T_EXIT, T_NONE, T_COUNT
};

static const wchar_t *TX[T_COUNT][2] = {
    [T_INTERVAL] = { L"Intervalo entre cliques", L"Click interval" },
    [T_H]        = { L"h", L"h" },
    [T_MIN]      = { L"min", L"min" },
    [T_S]        = { L"s", L"s" },
    [T_MS]       = { L"ms", L"ms" },
    [T_JIT]      = { L"Variação aleatória (ms):", L"Random variation (ms):" },
    [T_CLICK]    = { L"Clique", L"Click" },
    [T_BUTTON]   = { L"Botão:", L"Button:" },
    [T_LEFT]     = { L"Esquerdo", L"Left" },
    [T_RIGHT]    = { L"Direito", L"Right" },
    [T_MIDDLE]   = { L"Meio", L"Middle" },
    [T_TYPE]     = { L"Tipo:", L"Type:" },
    [T_SINGLE]   = { L"Simples", L"Single" },
    [T_DOUBLE]   = { L"Duplo", L"Double" },
    [T_REPEAT_G] = { L"Repetição", L"Repeat" },
    [T_UNTIL]    = { L"Até eu parar", L"Until I stop" },
    [T_REPEAT]   = { L"Repetir", L"Repeat" },
    [T_TIMES]    = { L"vezes", L"times" },
    [T_POS_G]    = { L"Posição do clique", L"Click position" },
    [T_AT_MOUSE] = { L"Onde o mouse estiver", L"Wherever the mouse is" },
    [T_FIXED]    = { L"Posição fixa", L"Fixed position" },
    [T_UNDEF]    = { L"(não definida)", L"(not set)" },
    [T_CAPTURE]  = { L"Capturar (3s)", L"Capture (3s)" },
    [T_POSWAIT]  = { L"Posicione o mouse... %d", L"Move the mouse... %d" },
    [T_HOT_G]    = { L"Atalho e atraso", L"Hotkey and delay" },
    [T_HOTKEY]   = { L"Tecla iniciar/parar:", L"Start/stop key:" },
    [T_PRESSKEY] = { L"Aperte uma tecla...", L"Press a key..." },
    [T_DELAY]    = { L"Atraso inicial (s):", L"Start delay (s):" },
    [T_START]    = { L"INICIAR", L"START" },
    [T_STOP]     = { L"PARAR", L"STOP" },
    [T_IDLE]     = { L"Parado  |  Cliques: %ld", L"Stopped  |  Clicks: %ld" },
    [T_RUN]      = { L"Rodando...  |  Cliques: %ld", L"Running...  |  Clicks: %ld" },
    [T_WAIT]     = { L"Aguardando para começar (%ld s)...", L"Waiting to start (%ld s)..." },
    [T_HINT]     = { L"O atalho inicia/para. Mouse no canto (0,0) também para.",
                     L"The hotkey starts/stops. Mouse at corner (0,0) also stops." },
    [T_SEQ_G]    = { L"Sequência de cliques", L"Click sequence" },
    [T_SEQ_USE]  = { L"Usar a sequência (em vez de um ponto)", L"Use the sequence (instead of one point)" },
    [T_SEQ_ADD]  = { L"Adicionar ponto (3s)", L"Add point (3s)" },
    [T_SEQ_DEL]  = { L"Remover", L"Remove" },
    [T_SEQ_CLR]  = { L"Limpar", L"Clear" },
    [T_SEQ_HINT] = { L"Cada ponto usa o intervalo definido ao adicioná-lo.",
                     L"Each point uses the interval set when it was added." },
    [T_PROF_G]   = { L"Perfis salvos", L"Saved profiles" },
    [T_SAVE]     = { L"Salvar", L"Save" },
    [T_LOAD]     = { L"Carregar", L"Load" },
    [T_DEL]      = { L"Excluir", L"Delete" },
    [T_PROF_NAME]= { L"Digite um nome para o perfil.", L"Type a name for the profile." },
    [T_PROF_NF]  = { L"Perfil não encontrado.", L"Profile not found." },
    [T_SCH_G]    = { L"Parar sozinho e agendar", L"Auto-stop and schedule" },
    [T_STOPMIN]  = { L"Parar após (min, 0 = nunca):", L"Stop after (min, 0 = never):" },
    [T_SCHED]    = { L"Iniciar às", L"Start at" },
    [T_STAT_G]   = { L"Estatísticas", L"Statistics" },
    [T_CPS]      = { L"Cliques por segundo: %.1f", L"Clicks per second: %.1f" },
    [T_LAST]     = { L"Últimas sessões:", L"Last sessions:" },
    [T_SESSION]  = { L"%ld cliques em %ld s (%.1f/s)", L"%ld clicks in %ld s (%.1f/s)" },
    [T_TRAY]     = { L"Minimizar para a bandeja", L"Minimize to tray" },
    [T_LANG]     = { L"Idioma:", L"Language:" },
    [T_UPDATE]   = { L"Atualização disponível (build %d) - abrir página",
                     L"Update available (build %d) - open page" },
    [T_INVALID]  = { L"Valor inválido nos campos numéricos.", L"Invalid value in numeric fields." },
    [T_ERR_FIXPOS]={ L"Capture uma posição fixa primeiro.", L"Capture a fixed position first." },
    [T_ERR_REP]  = { L"Repetições deve ser no mínimo 1.", L"Repeat must be at least 1." },
    [T_ERR_SEQ]  = { L"Adicione pelo menos um ponto à sequência.", L"Add at least one point to the sequence." },
    [T_ERR_SCH]  = { L"Horário inválido (use 0-23 e 0-59).", L"Invalid time (use 0-23 and 0-59)." },
    [T_OPEN]     = { L"Abrir", L"Open" },
    [T_TOGGLE]   = { L"Iniciar/Parar", L"Start/Stop" },
    [T_EXIT]     = { L"Sair", L"Exit" },
    [T_NONE]     = { L"(nenhuma)", L"(none)" },
};

static int g_lang = 0;
#define TT(i) TX[i][g_lang]

/* ------------------------------------------------------------------ ids */
enum {
    ID_H = 101, ID_M, ID_S, ID_MS, ID_JIT,
    ID_BTN, ID_TYPE,
    ID_REP_INF, ID_REP_N, ID_REP_NUM,
    ID_POS_CUR, ID_POS_FIX, ID_POS_LBL, ID_CAPTURE,
    ID_HOTKEY, ID_DELAY,
    ID_START, ID_STOP, ID_STATUS,
    ID_SEQ_USE, ID_SEQ_LIST, ID_SEQ_ADD, ID_SEQ_DEL, ID_SEQ_CLR,
    ID_PROF, ID_PSAVE, ID_PLOAD, ID_PDEL,
    ID_STOPMIN, ID_SCH_USE, ID_SCH_H, ID_SCH_M,
    ID_CPS, ID_HIST, ID_TRAY, ID_LANG, ID_UPDATE
};

static int g_dpi = 96;
#define S(v) MulDiv((v), g_dpi, 96)

typedef struct { int x, y; long delayMs; } SeqPt;

typedef struct {
    double interval;   /* segundos */
    double jitter;     /* segundos */
    int button;        /* 0 esq, 1 dir, 2 meio */
    int dbl;
    long repeat;       /* 0 = infinito */
    int usepos;
    int px, py;
    long delay;        /* segundos antes de comecar */
    long stopSec;      /* 0 = nunca */
    int seqUse;
    int seqN;
    SeqPt seq[MAXSEQ];
} Cfg;

static HANDLE g_stopEv;
static volatile LONG g_running = 0;
static volatile LONG g_count = 0;
static volatile LONG g_phase = 0;          /* 0 parado, 1 aguardando, 2 clicando */
static volatile LONG g_waitUntil = 0;
static volatile LONG g_firstTick = 0;
static int g_uiRunning = 0;
static int g_hasPos = 0;
static POINT g_pos;
static int g_capN = 0, g_capMode = 0;      /* 0 = posicao fixa, 1 = ponto da sequencia */
static int g_hotWasDown = 0;
static int g_hotVk = VK_F6;
static int g_capKey = 0, g_capWait = 0;
static int g_updVer = 0;
static HFONT g_font;
static wchar_t g_lastStatus[128];
static wchar_t g_lastCps[64];
static SeqPt g_seq[MAXSEQ];
static int g_seqN = 0;
static wchar_t g_hist[3][96];
static int g_histN = 0;
static wchar_t g_ini[MAX_PATH];
static NOTIFYICONDATAW g_nid;
static int g_inTray = 0;

/* ------------------------------------------------------------------ cliques */
static void do_click(int button)
{
    DWORD down = MOUSEEVENTF_LEFTDOWN, up = MOUSEEVENTF_LEFTUP;
    if (button == 1) { down = MOUSEEVENTF_RIGHTDOWN;  up = MOUSEEVENTF_RIGHTUP; }
    if (button == 2) { down = MOUSEEVENTF_MIDDLEDOWN; up = MOUSEEVENTF_MIDDLEUP; }
    mouse_event(down, 0, 0, 0, 0);
    mouse_event(up, 0, 0, 0, 0);
}

static DWORD WINAPI worker(LPVOID p)
{
    Cfg *c = (Cfg *)p;
    long done = 0;
    int idx = 0;
    DWORD t0;

    InterlockedExchange(&g_phase, 1);
    InterlockedExchange(&g_waitUntil, (LONG)(GetTickCount() + (DWORD)c->delay * 1000UL));
    if (c->delay > 0 &&
        WaitForSingleObject(g_stopEv, (DWORD)c->delay * 1000UL) == WAIT_OBJECT_0)
        goto end;

    InterlockedExchange(&g_phase, 2);
    t0 = GetTickCount();
    InterlockedExchange(&g_firstTick, (LONG)t0);

    for (;;) {
        POINT pt;
        double wait;
        DWORD ms;

        if (WaitForSingleObject(g_stopEv, 0) == WAIT_OBJECT_0) break;
        GetCursorPos(&pt);
        if (pt.x == 0 && pt.y == 0) break;           /* parada de emergencia */
        if (c->stopSec > 0 && (GetTickCount() - t0) >= (DWORD)c->stopSec * 1000UL) break;

        if (c->seqUse && c->seqN > 0) {
            SeqPt *sp = &c->seq[idx];
            SetCursorPos(sp->x, sp->y);
            wait = sp->delayMs / 1000.0;
            idx = (idx + 1) % c->seqN;
        } else {
            if (c->usepos) SetCursorPos(c->px, c->py);
            wait = c->interval;
        }

        do_click(c->button);
        if (c->dbl) { Sleep(30); do_click(c->button); }
        done++;
        InterlockedExchange(&g_count, done);
        if (c->repeat > 0 && done >= c->repeat) break;

        if (c->jitter > 0)
            wait += ((rand() / (double)RAND_MAX) * 2.0 - 1.0) * c->jitter;
        if (wait < 0.001) wait = 0.001;
        ms = (DWORD)(wait * 1000.0);
        if (ms < 1) ms = 1;
        if (c->stopSec > 0) {
            DWORD el = GetTickCount() - t0;
            DWORD left = (DWORD)c->stopSec * 1000UL;
            if (el >= left) break;
            if (left - el < ms) ms = left - el;
        }
        if (WaitForSingleObject(g_stopEv, ms) == WAIT_OBJECT_0) break;
    }
end:
    free(c);
    InterlockedExchange(&g_phase, 0);
    InterlockedExchange(&g_running, 0);
    return 0;
}

/* ------------------------------------------------------------------ utilidades */
static void warn(HWND hw, const wchar_t *msg)
{
    MessageBoxW(hw, msg, L"AstroClicker", MB_OK | MB_ICONWARNING | MB_TOPMOST);
}

static void set_ui(HWND hw, int running)
{
    g_uiRunning = running;
    EnableWindow(GetDlgItem(hw, ID_START), !running);
    EnableWindow(GetDlgItem(hw, ID_STOP), running);
}

static void key_name(int vk, wchar_t *out, int n)
{
    UINT sc = MapVirtualKeyW((UINT)vk, MAPVK_VK_TO_VSC);
    LONG lp = (LONG)(sc << 16);
    if ((vk >= 0x21 && vk <= 0x28) || vk == 0x2D || vk == 0x2E) lp |= (1L << 24);
    if (!GetKeyNameTextW(lp, out, n)) swprintf(out, n, L"VK %d", vk);
}

static void update_hotkey_btn(HWND hw)
{
    wchar_t b[64];
    if (g_capKey) {
        SetDlgItemTextW(hw, ID_HOTKEY, TT(T_PRESSKEY));
    } else {
        key_name(g_hotVk, b, 64);
        SetDlgItemTextW(hw, ID_HOTKEY, b);
    }
}

static void refresh_seq_list(HWND hw)
{
    int i;
    wchar_t b[96];
    SendDlgItemMessageW(hw, ID_SEQ_LIST, LB_RESETCONTENT, 0, 0);
    for (i = 0; i < g_seqN; i++) {
        swprintf(b, 96, L"%d:  X=%d  Y=%d  -  %ld ms", i + 1, g_seq[i].x, g_seq[i].y, g_seq[i].delayMs);
        SendDlgItemMessageW(hw, ID_SEQ_LIST, LB_ADDSTRING, 0, (LPARAM)b);
    }
}

static void refresh_hist(HWND hw)
{
    wchar_t buf[400];
    int i;
    wcscpy(buf, TT(T_LAST));
    if (g_histN == 0) {
        wcscat(buf, L"\r\n  ");
        wcscat(buf, TT(T_NONE));
    }
    for (i = 0; i < g_histN; i++) {
        wcscat(buf, L"\r\n  ");
        wcscat(buf, g_hist[i]);
    }
    SetDlgItemTextW(hw, ID_HIST, buf);
}

static void hist_push(const wchar_t *s)
{
    int i;
    for (i = 2; i > 0; i--) wcscpy(g_hist[i], g_hist[i - 1]);
    wcscpy(g_hist[0], s);
    if (g_histN < 3) g_histN++;
}

/* ------------------------------------------------------------------ INI (ultima config e perfis) */
static void ini_init(void)
{
    wchar_t dir[MAX_PATH];
    DWORD n = GetEnvironmentVariableW(L"APPDATA", dir, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) { wcscpy(dir, L"."); }
    else {
        wcscat(dir, L"\\AstroClicker");
        CreateDirectoryW(dir, NULL);
    }
    swprintf(g_ini, MAX_PATH, L"%ls\\config.ini", dir);
}

static void wi(const wchar_t *sec, const wchar_t *key, long v)
{
    wchar_t b[32];
    swprintf(b, 32, L"%ld", v);
    WritePrivateProfileStringW(sec, key, b, g_ini);
}

static int ri(const wchar_t *sec, const wchar_t *key, int def)
{
    return (int)GetPrivateProfileIntW(sec, key, def, g_ini);
}

static void cfg_write(HWND hw, const wchar_t *sec)
{
    int i;
    wchar_t k[16];
    WritePrivateProfileStringW(sec, NULL, NULL, g_ini);   /* limpa a secao */
    wi(sec, L"h", (long)GetDlgItemInt(hw, ID_H, NULL, FALSE));
    wi(sec, L"m", (long)GetDlgItemInt(hw, ID_M, NULL, FALSE));
    wi(sec, L"s", (long)GetDlgItemInt(hw, ID_S, NULL, FALSE));
    wi(sec, L"ms", (long)GetDlgItemInt(hw, ID_MS, NULL, FALSE));
    wi(sec, L"jit", (long)GetDlgItemInt(hw, ID_JIT, NULL, FALSE));
    wi(sec, L"btn", (long)SendDlgItemMessageW(hw, ID_BTN, CB_GETCURSEL, 0, 0));
    wi(sec, L"type", (long)SendDlgItemMessageW(hw, ID_TYPE, CB_GETCURSEL, 0, 0));
    wi(sec, L"repn", IsDlgButtonChecked(hw, ID_REP_N) == BST_CHECKED);
    wi(sec, L"repnum", (long)GetDlgItemInt(hw, ID_REP_NUM, NULL, FALSE));
    wi(sec, L"posfix", IsDlgButtonChecked(hw, ID_POS_FIX) == BST_CHECKED);
    wi(sec, L"haspos", g_hasPos);
    wi(sec, L"px", g_pos.x);
    wi(sec, L"py", g_pos.y);
    wi(sec, L"hotkey", g_hotVk);
    wi(sec, L"delay", (long)GetDlgItemInt(hw, ID_DELAY, NULL, FALSE));
    wi(sec, L"stopmin", (long)GetDlgItemInt(hw, ID_STOPMIN, NULL, FALSE));
    wi(sec, L"schuse", IsDlgButtonChecked(hw, ID_SCH_USE) == BST_CHECKED);
    wi(sec, L"schh", (long)GetDlgItemInt(hw, ID_SCH_H, NULL, FALSE));
    wi(sec, L"schm", (long)GetDlgItemInt(hw, ID_SCH_M, NULL, FALSE));
    wi(sec, L"squse", IsDlgButtonChecked(hw, ID_SEQ_USE) == BST_CHECKED);
    wi(sec, L"seqn", g_seqN);
    for (i = 0; i < g_seqN; i++) {
        swprintf(k, 16, L"p%dx", i); wi(sec, k, g_seq[i].x);
        swprintf(k, 16, L"p%dy", i); wi(sec, k, g_seq[i].y);
        swprintf(k, 16, L"p%dd", i); wi(sec, k, g_seq[i].delayMs);
    }
}

static void set_num(HWND hw, int id, long v)
{
    SetDlgItemInt(hw, id, (UINT)v, FALSE);
}

static void cfg_read(HWND hw, const wchar_t *sec)
{
    int i, n;
    wchar_t k[16], b[64];

    set_num(hw, ID_H, ri(sec, L"h", 0));
    set_num(hw, ID_M, ri(sec, L"m", 0));
    set_num(hw, ID_S, ri(sec, L"s", 0));
    set_num(hw, ID_MS, ri(sec, L"ms", 100));
    set_num(hw, ID_JIT, ri(sec, L"jit", 0));
    SendDlgItemMessageW(hw, ID_BTN, CB_SETCURSEL, ri(sec, L"btn", 0), 0);
    SendDlgItemMessageW(hw, ID_TYPE, CB_SETCURSEL, ri(sec, L"type", 0), 0);
    CheckRadioButton(hw, ID_REP_INF, ID_REP_N, ri(sec, L"repn", 0) ? ID_REP_N : ID_REP_INF);
    set_num(hw, ID_REP_NUM, ri(sec, L"repnum", 100));
    g_hasPos = ri(sec, L"haspos", 0);
    g_pos.x = ri(sec, L"px", 0);
    g_pos.y = ri(sec, L"py", 0);
    if (g_hasPos) swprintf(b, 64, L"X=%ld  Y=%ld", (long)g_pos.x, (long)g_pos.y);
    else wcscpy(b, TT(T_UNDEF));
    SetDlgItemTextW(hw, ID_POS_LBL, b);
    CheckRadioButton(hw, ID_POS_CUR, ID_POS_FIX,
                     (ri(sec, L"posfix", 0) && g_hasPos) ? ID_POS_FIX : ID_POS_CUR);
    g_hotVk = ri(sec, L"hotkey", VK_F6);
    if (g_hotVk < 8 || g_hotVk > 254) g_hotVk = VK_F6;
    g_capKey = 0;
    update_hotkey_btn(hw);
    set_num(hw, ID_DELAY, ri(sec, L"delay", 0));
    set_num(hw, ID_STOPMIN, ri(sec, L"stopmin", 0));
    CheckDlgButton(hw, ID_SCH_USE, ri(sec, L"schuse", 0) ? BST_CHECKED : BST_UNCHECKED);
    set_num(hw, ID_SCH_H, ri(sec, L"schh", 12));
    set_num(hw, ID_SCH_M, ri(sec, L"schm", 0));
    CheckDlgButton(hw, ID_SEQ_USE, ri(sec, L"squse", 0) ? BST_CHECKED : BST_UNCHECKED);
    n = ri(sec, L"seqn", 0);
    if (n < 0) n = 0;
    if (n > MAXSEQ) n = MAXSEQ;
    g_seqN = n;
    for (i = 0; i < n; i++) {
        swprintf(k, 16, L"p%dx", i); g_seq[i].x = ri(sec, k, 0);
        swprintf(k, 16, L"p%dy", i); g_seq[i].y = ri(sec, k, 0);
        swprintf(k, 16, L"p%dd", i); g_seq[i].delayMs = ri(sec, k, 100);
    }
    refresh_seq_list(hw);
}

static void fill_profiles(HWND hw)
{
    static wchar_t buf[16384];
    wchar_t *p;
    DWORD n = GetPrivateProfileSectionNamesW(buf, 16384, g_ini);
    SendDlgItemMessageW(hw, ID_PROF, CB_RESETCONTENT, 0, 0);
    if (n == 0) return;
    for (p = buf; *p; p += wcslen(p) + 1) {
        if (wcsncmp(p, L"P:", 2) == 0)
            SendDlgItemMessageW(hw, ID_PROF, CB_ADDSTRING, 0, (LPARAM)(p + 2));
    }
}

static int profile_section(HWND hw, wchar_t *sec, int n)
{
    wchar_t name[64];
    int i, len;
    GetDlgItemTextW(hw, ID_PROF, name, 64);
    len = (int)wcslen(name);
    while (len > 0 && name[len - 1] == L' ') name[--len] = 0;
    if (len == 0) { warn(hw, TT(T_PROF_NAME)); return 0; }
    for (i = 0; i < len; i++)
        if (name[i] == L'[' || name[i] == L']' || name[i] == L'=') name[i] = L'_';
    swprintf(sec, n, L"P:%ls", name);
    return 1;
}

static int section_exists(const wchar_t *sec)
{
    wchar_t t[8];
    return GetPrivateProfileStringW(sec, L"h", L"", t, 8, g_ini) > 0;
}

/* ------------------------------------------------------------------ iniciar / parar */
#define GETN(var, id)                                                 \
    do {                                                              \
        BOOL ok_;                                                     \
        var = GetDlgItemInt(hw, (id), &ok_, FALSE);                   \
        if (!ok_) { warn(hw, TT(T_INVALID)); return; }                \
    } while (0)

static void do_start(HWND hw)
{
    UINT h, m, s, ms, jit, delay, reps = 0, stopmin, sh = 0, sm = 0;
    Cfg *c;
    HANDLE th;
    int fixed = (IsDlgButtonChecked(hw, ID_POS_FIX) == BST_CHECKED);
    int seq = (IsDlgButtonChecked(hw, ID_SEQ_USE) == BST_CHECKED);
    int sched = (IsDlgButtonChecked(hw, ID_SCH_USE) == BST_CHECKED);

    if (g_running) return;

    GETN(h, ID_H);
    GETN(m, ID_M);
    GETN(s, ID_S);
    GETN(ms, ID_MS);
    GETN(jit, ID_JIT);
    GETN(delay, ID_DELAY);
    GETN(stopmin, ID_STOPMIN);
    if (IsDlgButtonChecked(hw, ID_REP_N) == BST_CHECKED) {
        GETN(reps, ID_REP_NUM);
        if (reps < 1) { warn(hw, TT(T_ERR_REP)); return; }
    }
    if (sched) {
        GETN(sh, ID_SCH_H);
        GETN(sm, ID_SCH_M);
        if (sh > 23 || sm > 59) { warn(hw, TT(T_ERR_SCH)); return; }
    }
    if (seq && g_seqN < 1) { warn(hw, TT(T_ERR_SEQ)); return; }
    if (!seq && fixed && !g_hasPos) { warn(hw, TT(T_ERR_FIXPOS)); return; }

    c = (Cfg *)calloc(1, sizeof(Cfg));
    if (!c) return;
    c->interval = h * 3600.0 + m * 60.0 + s + ms / 1000.0;
    if (c->interval < 0.001) c->interval = 0.001;
    c->jitter = jit / 1000.0;
    c->button = (int)SendDlgItemMessageW(hw, ID_BTN, CB_GETCURSEL, 0, 0);
    if (c->button < 0) c->button = 0;
    c->dbl = (int)SendDlgItemMessageW(hw, ID_TYPE, CB_GETCURSEL, 0, 0) == 1;
    c->repeat = (long)reps;
    c->usepos = fixed;
    c->px = g_pos.x;
    c->py = g_pos.y;
    c->delay = (long)delay;
    c->stopSec = (long)stopmin * 60L;
    c->seqUse = seq;
    c->seqN = g_seqN;
    memcpy(c->seq, g_seq, sizeof(SeqPt) * (size_t)g_seqN);

    if (sched) {
        SYSTEMTIME st;
        long now, target, diff;
        GetLocalTime(&st);
        now = st.wHour * 3600L + st.wMinute * 60L + st.wSecond;
        target = (long)sh * 3600L + (long)sm * 60L;
        diff = target - now;
        if (diff <= 0) diff += 86400L;
        c->delay = diff;
    }

    ResetEvent(g_stopEv);
    InterlockedExchange(&g_count, 0);
    InterlockedExchange(&g_running, 1);
    set_ui(hw, 1);
    th = CreateThread(NULL, 0, worker, c, 0, NULL);
    if (th) {
        CloseHandle(th);
    } else {
        free(c);
        InterlockedExchange(&g_running, 0);
        set_ui(hw, 0);
    }
}

static void do_stop(void)
{
    SetEvent(g_stopEv);
}

/* ------------------------------------------------------------------ bandeja */
static void tray_add(HWND hw)
{
    if (g_inTray) return;
    ZeroMemory(&g_nid, sizeof(g_nid));
    g_nid.cbSize = sizeof(g_nid);
    g_nid.hWnd = hw;
    g_nid.uID = 1;
    g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    g_nid.uCallbackMessage = WM_TRAY;
    g_nid.hIcon = LoadIconW(NULL, IDI_APPLICATION);
    wcscpy(g_nid.szTip, L"AstroClicker");
    Shell_NotifyIconW(NIM_ADD, &g_nid);
    g_inTray = 1;
}

static void tray_del(void)
{
    if (!g_inTray) return;
    Shell_NotifyIconW(NIM_DELETE, &g_nid);
    g_inTray = 0;
}

static void restore_from_tray(HWND hw)
{
    tray_del();
    ShowWindow(hw, SW_SHOW);
    ShowWindow(hw, SW_RESTORE);
    SetForegroundWindow(hw);
}

static void tray_menu(HWND hw)
{
    POINT pt;
    HMENU m = CreatePopupMenu();
    int cmd;
    AppendMenuW(m, MF_STRING, 1, TT(T_OPEN));
    AppendMenuW(m, MF_STRING, 2, TT(T_TOGGLE));
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_STRING, 3, TT(T_EXIT));
    GetCursorPos(&pt);
    SetForegroundWindow(hw);
    cmd = (int)TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hw, NULL);
    DestroyMenu(m);
    if (cmd == 1) restore_from_tray(hw);
    else if (cmd == 2) { if (g_running) do_stop(); else do_start(hw); }
    else if (cmd == 3) DestroyWindow(hw);
}

/* ------------------------------------------------------------------ atualizacao */
static DWORD WINAPI update_thread(LPVOID p)
{
    HWND hw = (HWND)p;
    HINTERNET hi, hu;
    char buf[32768];
    DWORD n = 0, tot = 0;
    char *q;

    hi = InternetOpenW(L"AstroClicker", INTERNET_OPEN_TYPE_PRECONFIG, NULL, NULL, 0);
    if (!hi) return 0;
    hu = InternetOpenUrlW(hi,
        L"https://api.github.com/repos/walbrunid-AURA/AstroClick/releases/latest",
        L"Accept: application/vnd.github+json\r\n", (DWORD)-1,
        INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE | INTERNET_FLAG_SECURE, 0);
    if (hu) {
        while (tot < sizeof(buf) - 1 &&
               InternetReadFile(hu, buf + tot, (DWORD)(sizeof(buf) - 1 - tot), &n) && n > 0)
            tot += n;
        buf[tot] = 0;
        q = strstr(buf, "AstroClicker build ");
        if (q) {
            int v = atoi(q + 19);
            if (v > BUILD_NUMBER) PostMessageW(hw, WM_UPD, (WPARAM)v, 0);
        }
        InternetCloseHandle(hu);
    }
    InternetCloseHandle(hi);
    return 0;
}

static void show_update(HWND hw)
{
    wchar_t b[96];
    HWND u = GetDlgItem(hw, ID_UPDATE);
    if (g_updVer <= 0 || !u) return;
    swprintf(b, 96, TT(T_UPDATE), g_updVer);
    SetWindowTextW(u, b);
    ShowWindow(u, SW_SHOW);
}

/* ------------------------------------------------------------------ interface */
static BOOL CALLBACK set_font_cb(HWND h, LPARAM lp)
{
    SendMessageW(h, WM_SETFONT, (WPARAM)lp, TRUE);
    return TRUE;
}

static HWND mk(HWND parent, DWORD ex, const wchar_t *cls, const wchar_t *txt,
               DWORD style, int x, int y, int w, int h, int id)
{
    return CreateWindowExW(ex, cls, txt, WS_CHILD | WS_VISIBLE | style,
                           S(x), S(y), S(w), S(h), parent,
                           (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
}

static void label(HWND p, const wchar_t *t, int x, int y, int w)
{
    mk(p, 0, L"STATIC", t, SS_LEFT, x, y, w, 18, -1);
}

static void edit(HWND p, const wchar_t *t, int x, int y, int w, int id)
{
    mk(p, WS_EX_CLIENTEDGE, L"EDIT", t, ES_NUMBER | ES_CENTER | ES_AUTOHSCROLL | WS_TABSTOP,
       x, y, w, 22, id);
}

static HWND combo(HWND p, int x, int y, int w, int id)
{
    return mk(p, 0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP,
              x, y, w, 140, id);
}

static void build_ui(HWND hw)
{
    HWND cb;
    NONCLIENTMETRICSW ncm;

    /* ===== coluna esquerda ===== */
    mk(hw, 0, L"BUTTON", TT(T_INTERVAL), BS_GROUPBOX, 10, 8, 360, 84, -1);
    edit(hw, L"0",   22, 28, 48, ID_H);   label(hw, TT(T_H),   74, 31, 26);
    edit(hw, L"0",  102, 28, 48, ID_M);   label(hw, TT(T_MIN), 154, 31, 28);
    edit(hw, L"0",  184, 28, 48, ID_S);   label(hw, TT(T_S),   236, 31, 22);
    edit(hw, L"100",262, 28, 48, ID_MS);  label(hw, TT(T_MS),  314, 31, 30);
    label(hw, TT(T_JIT), 22, 62, 170);
    edit(hw, L"0", 196, 58, 60, ID_JIT);

    mk(hw, 0, L"BUTTON", TT(T_CLICK), BS_GROUPBOX, 10, 98, 360, 56, -1);
    label(hw, TT(T_BUTTON), 22, 124, 48);
    cb = combo(hw, 72, 120, 100, ID_BTN);
    SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)TT(T_LEFT));
    SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)TT(T_RIGHT));
    SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)TT(T_MIDDLE));
    SendMessageW(cb, CB_SETCURSEL, 0, 0);
    label(hw, TT(T_TYPE), 192, 124, 40);
    cb = combo(hw, 236, 120, 100, ID_TYPE);
    SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)TT(T_SINGLE));
    SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)TT(T_DOUBLE));
    SendMessageW(cb, CB_SETCURSEL, 0, 0);

    mk(hw, 0, L"BUTTON", TT(T_REPEAT_G), BS_GROUPBOX, 10, 160, 360, 70, -1);
    mk(hw, 0, L"BUTTON", TT(T_UNTIL), BS_RADIOBUTTON | WS_TABSTOP, 22, 180, 220, 20, ID_REP_INF);
    mk(hw, 0, L"BUTTON", TT(T_REPEAT), BS_RADIOBUTTON, 22, 204, 70, 20, ID_REP_N);
    edit(hw, L"100", 96, 203, 70, ID_REP_NUM);
    label(hw, TT(T_TIMES), 172, 206, 60);
    CheckRadioButton(hw, ID_REP_INF, ID_REP_N, ID_REP_INF);

    mk(hw, 0, L"BUTTON", TT(T_POS_G), BS_GROUPBOX, 10, 236, 360, 70, -1);
    mk(hw, 0, L"BUTTON", TT(T_AT_MOUSE), BS_RADIOBUTTON | WS_TABSTOP, 22, 256, 250, 20, ID_POS_CUR);
    mk(hw, 0, L"BUTTON", TT(T_FIXED), BS_RADIOBUTTON, 22, 280, 104, 20, ID_POS_FIX);
    mk(hw, 0, L"STATIC", TT(T_UNDEF), SS_LEFT, 130, 283, 110, 18, ID_POS_LBL);
    mk(hw, 0, L"BUTTON", TT(T_CAPTURE), BS_PUSHBUTTON | WS_TABSTOP, 244, 277, 112, 24, ID_CAPTURE);
    CheckRadioButton(hw, ID_POS_CUR, ID_POS_FIX, ID_POS_CUR);

    mk(hw, 0, L"BUTTON", TT(T_HOT_G), BS_GROUPBOX, 10, 312, 360, 56, -1);
    label(hw, TT(T_HOTKEY), 22, 338, 118);
    mk(hw, 0, L"BUTTON", L"F6", BS_PUSHBUTTON | WS_TABSTOP, 142, 333, 66, 24, ID_HOTKEY);
    label(hw, TT(T_DELAY), 216, 338, 100);
    edit(hw, L"0", 320, 334, 40, ID_DELAY);

    mk(hw, 0, L"BUTTON", TT(T_START), BS_PUSHBUTTON | WS_TABSTOP, 10, 376, 176, 36, ID_START);
    mk(hw, 0, L"BUTTON", TT(T_STOP), BS_PUSHBUTTON | WS_TABSTOP, 194, 376, 176, 36, ID_STOP);
    EnableWindow(GetDlgItem(hw, ID_STOP), FALSE);
    mk(hw, 0, L"STATIC", L"", SS_LEFT, 12, 420, 356, 18, ID_STATUS);
    mk(hw, 0, L"STATIC", TT(T_HINT), SS_LEFT, 12, 440, 356, 18, -1);

    mk(hw, 0, L"BUTTON", TT(T_TRAY), BS_AUTOCHECKBOX | WS_TABSTOP, 10, 464, 190, 20, ID_TRAY);
    label(hw, TT(T_LANG), 210, 466, 56);
    cb = combo(hw, 268, 462, 102, ID_LANG);
    SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)L"Português");
    SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)L"English");
    SendMessageW(cb, CB_SETCURSEL, g_lang, 0);
    mk(hw, 0, L"BUTTON", L"", BS_PUSHBUTTON | WS_TABSTOP, 10, 490, 360, 26, ID_UPDATE);
    ShowWindow(GetDlgItem(hw, ID_UPDATE), SW_HIDE);

    /* ===== coluna direita ===== */
    mk(hw, 0, L"BUTTON", TT(T_SEQ_G), BS_GROUPBOX, 380, 8, 340, 204, -1);
    mk(hw, 0, L"BUTTON", TT(T_SEQ_USE), BS_AUTOCHECKBOX | WS_TABSTOP, 392, 26, 316, 20, ID_SEQ_USE);
    mk(hw, WS_EX_CLIENTEDGE, L"LISTBOX", L"", LBS_NOTIFY | WS_VSCROLL | WS_TABSTOP,
       392, 50, 316, 96, ID_SEQ_LIST);
    mk(hw, 0, L"BUTTON", TT(T_SEQ_ADD), BS_PUSHBUTTON | WS_TABSTOP, 392, 152, 150, 26, ID_SEQ_ADD);
    mk(hw, 0, L"BUTTON", TT(T_SEQ_DEL), BS_PUSHBUTTON | WS_TABSTOP, 548, 152, 76, 26, ID_SEQ_DEL);
    mk(hw, 0, L"BUTTON", TT(T_SEQ_CLR), BS_PUSHBUTTON | WS_TABSTOP, 630, 152, 78, 26, ID_SEQ_CLR);
    label(hw, TT(T_SEQ_HINT), 392, 184, 320);

    mk(hw, 0, L"BUTTON", TT(T_PROF_G), BS_GROUPBOX, 380, 218, 340, 80, -1);
    mk(hw, 0, L"COMBOBOX", L"", CBS_DROPDOWN | CBS_AUTOHSCROLL | WS_VSCROLL | WS_TABSTOP,
       392, 238, 316, 140, ID_PROF);
    mk(hw, 0, L"BUTTON", TT(T_SAVE), BS_PUSHBUTTON | WS_TABSTOP, 392, 266, 100, 24, ID_PSAVE);
    mk(hw, 0, L"BUTTON", TT(T_LOAD), BS_PUSHBUTTON | WS_TABSTOP, 498, 266, 100, 24, ID_PLOAD);
    mk(hw, 0, L"BUTTON", TT(T_DEL), BS_PUSHBUTTON | WS_TABSTOP, 604, 266, 104, 24, ID_PDEL);

    mk(hw, 0, L"BUTTON", TT(T_SCH_G), BS_GROUPBOX, 380, 304, 340, 64, -1);
    label(hw, TT(T_STOPMIN), 392, 326, 220);
    edit(hw, L"0", 650, 322, 58, ID_STOPMIN);
    mk(hw, 0, L"BUTTON", TT(T_SCHED), BS_AUTOCHECKBOX | WS_TABSTOP, 392, 346, 110, 20, ID_SCH_USE);
    edit(hw, L"12", 508, 344, 40, ID_SCH_H);
    label(hw, L":", 552, 347, 8);
    edit(hw, L"0", 562, 344, 40, ID_SCH_M);

    mk(hw, 0, L"BUTTON", TT(T_STAT_G), BS_GROUPBOX, 380, 376, 340, 108, -1);
    mk(hw, 0, L"STATIC", L"", SS_LEFT, 392, 396, 316, 18, ID_CPS);
    mk(hw, 0, L"STATIC", L"", SS_LEFT, 392, 418, 316, 60, ID_HIST);

    ZeroMemory(&ncm, sizeof(ncm));
    ncm.cbSize = sizeof(ncm);
    SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0);
    if (g_font) DeleteObject(g_font);
    g_font = CreateFontIndirectW(&ncm.lfMessageFont);
    EnumChildWindows(hw, set_font_cb, (LPARAM)g_font);

    g_lastStatus[0] = 0;
    g_lastCps[0] = 0;
    fill_profiles(hw);
    refresh_hist(hw);
    refresh_seq_list(hw);
    show_update(hw);
}

static void rebuild_for_language(HWND hw, int lang)
{
    HWND c;
    int tray = IsDlgButtonChecked(hw, ID_TRAY) == BST_CHECKED;
    int run = g_uiRunning;
    cfg_write(hw, L"R");
    while ((c = GetWindow(hw, GW_CHILD)) != NULL) DestroyWindow(c);
    g_lang = lang;
    build_ui(hw);
    cfg_read(hw, L"R");
    CheckDlgButton(hw, ID_TRAY, tray ? BST_CHECKED : BST_UNCHECKED);
    set_ui(hw, run);
    WritePrivateProfileStringW(L"R", NULL, NULL, g_ini);
}

/* ------------------------------------------------------------------ timers */
static void scan_hotkey_capture(HWND hw)
{
    int vk, any = 0;
    if (g_capWait) {
        for (vk = 8; vk < 255; vk++)
            if (GetAsyncKeyState(vk) & 0x8000) { any = 1; break; }
        if (!any) g_capWait = 0;
        return;
    }
    for (vk = 8; vk < 255; vk++) {
        if (GetAsyncKeyState(vk) & 0x8000) {
            if (vk != VK_ESCAPE) g_hotVk = vk;
            g_capKey = 0;
            g_hotWasDown = 1;
            update_hotkey_btn(hw);
            return;
        }
    }
}

static void on_timer(HWND hw)
{
    int down;
    int running = (int)g_running;
    wchar_t buf[128];

    if (g_capKey) {
        scan_hotkey_capture(hw);
    } else {
        down = (GetAsyncKeyState(g_hotVk) & 0x8000) != 0;
        if (down && !g_hotWasDown) {
            if (running) do_stop(); else do_start(hw);
        }
        g_hotWasDown = down;
    }

    running = (int)g_running;
    if (running != g_uiRunning) {
        if (!running && g_uiRunning) {
            long n = (long)g_count;
            if (n > 0) {
                long secs = (long)((GetTickCount() - (DWORD)g_firstTick) / 1000UL);
                double cps = secs > 0 ? n / (double)secs : (double)n;
                swprintf(buf, 128, TT(T_SESSION), n, secs, cps);
                hist_push(buf);
                refresh_hist(hw);
            }
        }
        set_ui(hw, running);
    }

    if (running && g_phase == 1) {
        long left = ((long)((DWORD)g_waitUntil - GetTickCount()) + 999) / 1000;
        if (left < 0) left = 0;
        swprintf(buf, 128, TT(T_WAIT), left);
    } else {
        swprintf(buf, 128, running ? TT(T_RUN) : TT(T_IDLE), (long)g_count);
    }
    if (wcscmp(buf, g_lastStatus) != 0) {
        wcscpy(g_lastStatus, buf);
        SetDlgItemTextW(hw, ID_STATUS, buf);
    }

    if (running && g_phase == 2) {
        DWORD el = GetTickCount() - (DWORD)g_firstTick;
        double cps = el > 0 ? (double)g_count * 1000.0 / (double)el : 0.0;
        swprintf(buf, 128, TT(T_CPS), cps);
    } else {
        swprintf(buf, 128, TT(T_CPS), 0.0);
    }
    if (wcscmp(buf, g_lastCps) != 0) {
        wcscpy(g_lastCps, buf);
        SetDlgItemTextW(hw, ID_CPS, buf);
    }
}

static long interval_ms_from_ui(HWND hw)
{
    long h = (long)GetDlgItemInt(hw, ID_H, NULL, FALSE);
    long m = (long)GetDlgItemInt(hw, ID_M, NULL, FALSE);
    long s = (long)GetDlgItemInt(hw, ID_S, NULL, FALSE);
    long ms = (long)GetDlgItemInt(hw, ID_MS, NULL, FALSE);
    long t = ((h * 60L + m) * 60L + s) * 1000L + ms;
    return t < 1 ? 1 : t;
}

static void on_capture_tick(HWND hw)
{
    wchar_t buf[64];
    g_capN--;
    if (g_capN > 0) {
        swprintf(buf, 64, TT(T_POSWAIT), g_capN);
        SetDlgItemTextW(hw, g_capMode ? ID_SEQ_ADD : ID_POS_LBL, buf);
    } else {
        POINT pt;
        KillTimer(hw, 2);
        GetCursorPos(&pt);
        if (g_capMode == 0) {
            g_pos = pt;
            g_hasPos = 1;
            swprintf(buf, 64, L"X=%ld  Y=%ld", (long)g_pos.x, (long)g_pos.y);
            SetDlgItemTextW(hw, ID_POS_LBL, buf);
            CheckRadioButton(hw, ID_POS_CUR, ID_POS_FIX, ID_POS_FIX);
        } else {
            SetDlgItemTextW(hw, ID_SEQ_ADD, TT(T_SEQ_ADD));
            if (g_seqN < MAXSEQ) {
                g_seq[g_seqN].x = pt.x;
                g_seq[g_seqN].y = pt.y;
                g_seq[g_seqN].delayMs = interval_ms_from_ui(hw);
                g_seqN++;
                refresh_seq_list(hw);
                SendDlgItemMessageW(hw, ID_SEQ_LIST, LB_SETCURSEL, g_seqN - 1, 0);
            }
        }
    }
}

/* ------------------------------------------------------------------ janela */
static LRESULT CALLBACK wndproc(HWND hw, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CREATE:
        build_ui(hw);
        cfg_read(hw, L"L");
        CheckDlgButton(hw, ID_TRAY, ri(L"app", L"tray", 1) ? BST_CHECKED : BST_UNCHECKED);
        SetTimer(hw, 1, 30, NULL);
        {
            HANDLE t = CreateThread(NULL, 0, update_thread, hw, 0, NULL);
            if (t) CloseHandle(t);
        }
        return 0;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_START:   do_start(hw); break;
        case ID_STOP:    do_stop(); break;
        case ID_REP_INF:
        case ID_REP_N:   CheckRadioButton(hw, ID_REP_INF, ID_REP_N, LOWORD(wp)); break;
        case ID_POS_CUR:
        case ID_POS_FIX: CheckRadioButton(hw, ID_POS_CUR, ID_POS_FIX, LOWORD(wp)); break;
        case ID_CAPTURE:
            g_capMode = 0;
            g_capN = 4;
            SetTimer(hw, 2, 1000, NULL);
            on_capture_tick(hw);
            break;
        case ID_SEQ_ADD:
            if (g_seqN >= MAXSEQ) break;
            g_capMode = 1;
            g_capN = 4;
            SetTimer(hw, 2, 1000, NULL);
            on_capture_tick(hw);
            break;
        case ID_SEQ_DEL: {
            int i, sel = (int)SendDlgItemMessageW(hw, ID_SEQ_LIST, LB_GETCURSEL, 0, 0);
            if (sel >= 0 && sel < g_seqN) {
                for (i = sel; i < g_seqN - 1; i++) g_seq[i] = g_seq[i + 1];
                g_seqN--;
                refresh_seq_list(hw);
            }
            break;
        }
        case ID_SEQ_CLR:
            g_seqN = 0;
            refresh_seq_list(hw);
            break;
        case ID_HOTKEY:
            g_capKey = 1;
            g_capWait = 1;
            update_hotkey_btn(hw);
            break;
        case ID_PSAVE: {
            wchar_t sec[80];
            if (profile_section(hw, sec, 80)) {
                cfg_write(hw, sec);
                {
                    wchar_t nm[64];
                    GetDlgItemTextW(hw, ID_PROF, nm, 64);
                    fill_profiles(hw);
                    SetDlgItemTextW(hw, ID_PROF, nm);
                }
            }
            break;
        }
        case ID_PLOAD: {
            wchar_t sec[80];
            if (profile_section(hw, sec, 80)) {
                if (section_exists(sec)) cfg_read(hw, sec);
                else warn(hw, TT(T_PROF_NF));
            }
            break;
        }
        case ID_PDEL: {
            wchar_t sec[80];
            if (profile_section(hw, sec, 80)) {
                WritePrivateProfileStringW(sec, NULL, NULL, g_ini);
                fill_profiles(hw);
                SetDlgItemTextW(hw, ID_PROF, L"");
            }
            break;
        }
        case ID_LANG:
            if (HIWORD(wp) == CBN_SELCHANGE) {
                int sel = (int)SendDlgItemMessageW(hw, ID_LANG, CB_GETCURSEL, 0, 0);
                if (sel >= 0 && sel != g_lang) rebuild_for_language(hw, sel);
            }
            break;
        case ID_UPDATE:
            ShellExecuteW(hw, L"open", L"https://github.com/walbrunid-AURA/AstroClick/releases/latest",
                          NULL, NULL, SW_SHOWNORMAL);
            break;
        }
        return 0;
    case WM_SIZE:
        if (wp == SIZE_MINIMIZED && IsDlgButtonChecked(hw, ID_TRAY) == BST_CHECKED) {
            tray_add(hw);
            ShowWindow(hw, SW_HIDE);
        }
        return 0;
    case WM_TRAY:
        if (lp == WM_LBUTTONDBLCLK || lp == WM_LBUTTONUP) restore_from_tray(hw);
        else if (lp == WM_RBUTTONUP) tray_menu(hw);
        return 0;
    case WM_UPD:
        g_updVer = (int)wp;
        show_update(hw);
        return 0;
    case WM_TIMER:
        if (wp == 1) on_timer(hw);
        else if (wp == 2) on_capture_tick(hw);
        return 0;
    case WM_CTLCOLORSTATIC:
        return DefWindowProcW(hw, msg, wp, lp);
    case WM_DESTROY:
        SetEvent(g_stopEv);
        KillTimer(hw, 1);
        cfg_write(hw, L"L");
        wi(L"app", L"lang", g_lang);
        wi(L"app", L"tray", IsDlgButtonChecked(hw, ID_TRAY) == BST_CHECKED);
        tray_del();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hw, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE hp, LPSTR cmd, int show)
{
    WNDCLASSEXW wc;
    HWND hw;
    MSG m;
    RECT r;
    HDC dc;
    wchar_t title[64];
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    DWORD ex = WS_EX_TOPMOST;
    (void)hp; (void)cmd;

    SetProcessDPIAware();
    dc = GetDC(NULL);
    g_dpi = GetDeviceCaps(dc, LOGPIXELSX);
    ReleaseDC(NULL, dc);
    if (g_dpi < 96) g_dpi = 96;

    ini_init();
    g_lang = ri(L"app", L"lang",
                (GetUserDefaultUILanguage() & 0xFF) == LANG_PORTUGUESE ? 0 : 1);
    if (g_lang < 0 || g_lang > 1) g_lang = 0;

    timeBeginPeriod(1);
    srand((unsigned)GetTickCount());
    g_stopEv = CreateEventW(NULL, TRUE, FALSE, NULL);

    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = wndproc;
    wc.hInstance = hi;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = L"AstroClickerWnd";
    wc.hIcon = LoadIconW(NULL, IDI_APPLICATION);
    if (!RegisterClassExW(&wc)) return 1;

    if (BUILD_NUMBER > 0) swprintf(title, 64, L"AstroClicker (build %d)", BUILD_NUMBER);
    else wcscpy(title, L"AstroClicker");

    r.left = 0; r.top = 0; r.right = S(730); r.bottom = S(524);
    AdjustWindowRectEx(&r, style, FALSE, ex);
    hw = CreateWindowExW(ex, wc.lpszClassName, title, style,
                         CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top,
                         NULL, NULL, hi, NULL);
    if (!hw) return 1;
    ShowWindow(hw, show);
    UpdateWindow(hw);

    while (GetMessageW(&m, NULL, 0, 0) > 0) {
        if (!IsDialogMessageW(hw, &m)) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
    }
    timeEndPeriod(1);
    return (int)m.wParam;
}
