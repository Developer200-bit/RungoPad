#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "gdi32.lib")

#include <windows.h>
#include <commdlg.h>
#include <commctrl.h>
#include <shlobj.h>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <cstdlib>
#include <cmath>

constexpr int IDM_ARQUIVO_NOVO = 101;
constexpr int IDM_ARQUIVO_ABRIR = 102;
constexpr int IDM_ARQUIVO_SALVAR = 103;
constexpr int IDM_ARQUIVO_SALVARCOMO = 104;
constexpr int IDM_ARQUIVO_SAIR = 105;

constexpr int IDM_EDITAR_DESFAZER = 201;
constexpr int IDM_EDITAR_RECORTAR = 202;
constexpr int IDM_EDITAR_COPIAR = 203;
constexpr int IDM_EDITAR_COLAR = 204;
constexpr int IDM_EDITAR_SELECIONARTD = 205;

constexpr int IDM_EXECUTAR_TESTAR = 301;
constexpr int IDM_EXECUTAR_GERAR_EXE = 302;
constexpr int IDM_EXECUTAR_ABRIR_PASTA = 303;

constexpr int IDM_FORMATAR_QUEBRA = 401;
constexpr int IDM_FORMATAR_FONTE = 402;

constexpr int IDM_EXIBIR_STATUS = 501;

constexpr int IDM_AJUDA_DICIONARIO = 601;
constexpr int IDM_AJUDA_SOBRE = 602;

constexpr int IDC_EDITOR = 1001;
constexpr int IDC_STATUS = 1002;
constexpr int IDC_DICT_LIST = 2001;
constexpr int IDC_DICT_DETAIL = 2002;
constexpr int IDC_DICT_INSERT = 2003;

constexpr UINT_PTR GAME_TIMER_ID = 7001;

struct CommandDocEntry {
    std::wstring cmd;
    std::wstring syntax;
    std::wstring desc;
    std::wstring example;
};

enum class UiCtrlType {
    Button,
    Label,
    Input
};

struct UiControlSpec {
    UiCtrlType type = UiCtrlType::Button;
    std::wstring text;
    int x = 0;
    int y = 0;
    int w = 100;
    int h = 24;
    int id = 5001;
};

struct UiWindowSpec {
    std::wstring title = L"RungoPad Janela";
    int width = 460;
    int height = 300;
    std::vector<UiControlSpec> controls;
};

struct GameShapeSpec {
    std::wstring name;
    int kind = 0;
    float x = 0.0f;
    float y = 0.0f;
    float x2 = 40.0f;
    float y2 = 40.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    int w = 24;
    int h = 24;
    COLORREF color = RGB(120, 190, 255);
    bool bounceWalls = false;
    bool isPlayer = false;
    bool isTarget = false;
    bool isObstacle = false;
};

struct GameWorldSpec {
    std::wstring title = L"RungoPad Motor Grafico / Jogo";
    int width = 680;
    int height = 440;
    int fps = 60;
    int winScore = 10;
    COLORREF bgColor = RGB(18, 22, 32);
    bool showGrid = false;
    std::wstring hudLabel = L"RungoPad GDI";

    bool hasPlayer = false;
    GameShapeSpec player{ L"player", 0, 80.0f, 180.0f, 0.0f, 0.0f, 0.0f, 0.0f, 26, 26, RGB(70, 220, 120), false, true, false, false };
    float playerSpeed = 5.0f;

    bool hasTarget = false;
    GameShapeSpec target{ L"target", 1, 440.0f, 180.0f, 0.0f, 0.0f, 0.0f, 0.0f, 22, 22, RGB(255, 205, 50), false, false, true, false };

    std::vector<GameShapeSpec> obstacles;
    std::vector<GameShapeSpec> entities;
    std::vector<GameShapeSpec> shapes;
};

struct ActiveGameState {
    GameWorldSpec spec;
    int score = 0;
    bool finished = false;
};

static HINSTANCE g_hInst = nullptr;
static HWND g_hMain = nullptr;
static HWND g_hEditor = nullptr;
static HWND g_hStatus = nullptr;
static HFONT g_hFont = nullptr;

static std::wstring g_currentFile = L"";
static bool g_modified = false;
static bool g_wordWrap = false;
static bool g_showStatus = true;
static std::wstring g_statusMsg = L"Pronto";

static UiWindowSpec g_pendingUi;
static GameWorldSpec g_pendingGame;

static std::vector<CommandDocEntry> BuildCommandDictionary() {
    return {
        { L"var", L"var nome = \"valor\"",
          L"Declara ou atualiza uma variavel de texto/numero na memoria do script.",
          L"var msg = \"Ola RungoPad!\"" },
        { L"set", L"set nome = \"valor\"",
          L"Define o valor de uma variavel (aceita interpolacao com $variavel).",
          L"set pontos = \"0\"" },
        { L"msgbox", L"msgbox \"Titulo\", \"Mensagem\"",
          L"Exibe uma janela nativa de informacao do Windows.",
          L"msgbox \"Aviso\", \"Operacao concluida com sucesso!\"" },
        { L"wait", L"wait milissegundos",
          L"Pausa a execucao do script pelo tempo informado em milissegundos.",
          L"wait 500" },
        { L"dir", L"dir \"caminho_pasta\"",
          L"Cria um diretorio no sistema de arquivos.",
          L"dir \"minha_pasta\"" },
        { L"file", L"file \"caminho\", \"conteudo\"",
          L"Cria ou sobrescreve um arquivo com o conteudo informado.",
          L"file \"nota.txt\", \"Texto inicial\"" },
        { L"appendfile", L"appendfile \"arquivo\", \"linha\"",
          L"Adiciona uma nova linha ao final de um arquivo existente.",
          L"appendfile \"log.txt\", \"Evento registrado.\"" },
        { L"exists", L"exists \"caminho\"",
          L"Verifica se arquivo ou pasta existe e salva \"true\" ou \"false\" em $last_check.",
          L"exists \"nota.txt\"" },
        { L"readfile", L"readfile \"caminho\"",
          L"Le todo o conteudo de um arquivo e salva na variavel $last_read.",
          L"readfile \"nota.txt\"" },
        { L"deletefile", L"deletefile \"caminho\"",
          L"Remove um arquivo do disco.",
          L"deletefile \"nota.txt\"" },
        { L"abrir", L"abrir \"programa_ou_arquivo\"",
          L"Abre um programa, pasta ou arquivo usando o Shell do Windows.",
          L"abrir \"notepad.exe\"" },
        { L"exec", L"exec \"comando_ou_programa\"",
          L"Executa um aplicativo ou comando externo.",
          L"exec \"calc.exe\"" },
        { L"loop", L"loop quantidade\n  ...\nendloop",
          L"Repete um bloco de comandos N vezes (define $index de 0 a N-1).",
          L"loop 3\n  msgbox \"Loop\", \"Iteracao $index\"\nendloop" },
        { L"if", L"if variavel, \"valor\"\n  ...\nelse\n  ...\nendif",
          L"Executa um bloco se a variavel corresponder ao valor esperado.",
          L"if last_answer, \"yes\"\n  msgbox \"OK\", \"Confirmado!\"\nendif" },
        { L"game_window", L"game_window \"Titulo\", largura, altura, fps",
          L"Configura a janela nativa GDI para jogos e graficos 2D.",
          L"game_window \"Arena Rungo\", 680, 440, 60" },
        { L"game_bg", L"game_bg r, g, b [, grid_0_ou_1]",
          L"Define a cor de fundo RGB e opcionalmente grade visual (1 = ativa).",
          L"game_bg 18, 22, 34, 1" },
        { L"game_player", L"game_player x, y, w, h, velocidade [, r, g, b]",
          L"Cria o jogador controlavel por setas ou WASD.",
          L"game_player 90, 190, 26, 26, 5, 70, 225, 130" },
        { L"game_target", L"game_target x, y, w, h [, r, g, b]",
          L"Cria o alvo coletavel que aumenta a pontuacao ao tocar.",
          L"game_target 440, 190, 22, 22, 255, 205, 50" },
        { L"game_obstacle", L"game_obstacle x, y, w, h [, r, g, b]",
          L"Adiciona um obstaculo solido com colisao.",
          L"game_obstacle 270, 110, 28, 170, 210, 75, 85" },
        { L"game_entity", L"game_entity nome, x, y, w, h, vx, vy [, r, g, b]",
          L"Adiciona uma entidade movel com velocidade vx e vy.",
          L"game_entity inimigo1, 320, 80, 20, 20, 3.5, 2.5, 100, 185, 255" },
        { L"game_sprite", L"game_sprite tipo_0_1_2, x, y, w_ou_x2, h_ou_y2, r, g, b",
          L"Desenha forma grafica GDI (0=retangulo, 1=circulo, 2=linha).",
          L"game_sprite 1, 160, 120, 36, 36, 180, 120, 255" },
        { L"game_bounce", L"game_bounce nome_entidade",
          L"Faz a entidade rebater nas bordas da janela do jogo.",
          L"game_bounce inimigo1" },
        { L"game_hud", L"game_hud \"Texto HUD\", meta_pontos",
          L"Define o titulo do HUD e a meta de pontos para vencer.",
          L"game_hud \"RungoEngine 2D\", 8" },
        { L"game_start", L"game_start",
          L"Inicia a janela e o loop nativo GDI do jogo.",
          L"game_start" },
        { L"ui_window", L"ui_window \"Titulo\", largura, altura",
          L"Prepara uma janela nativa de interface com controles Win32.",
          L"ui_window \"Painel\", 360, 200" },
        { L"ui_label", L"ui_label \"Texto\", x, y, w, h",
          L"Adiciona um rotulo de texto na janela UI.",
          L"ui_label \"Digite seu nome:\", 20, 20, 200, 22" },
        { L"ui_input", L"ui_input \"Padrao\", x, y, w, h",
          L"Adiciona uma caixa de entrada na janela UI.",
          L"ui_input \"\", 20, 48, 220, 24" },
        { L"ui_button", L"ui_button \"Rotulo\", x, y, w, h",
          L"Adiciona um botao clicavel na janela UI.",
          L"ui_button \"Confirmar\", 20, 88, 120, 28" },
        { L"ui_show", L"ui_show",
          L"Exibe a janela UI configurada.",
          L"ui_show" }
    };
}

static std::wstring Trim(const std::wstring& s) {
    const size_t a = s.find_first_not_of(L" \t\r\n");
    if (a == std::wstring::npos) return L"";
    const size_t b = s.find_last_not_of(L" \t\r\n");
    return s.substr(a, b - a + 1);
}

static std::wstring Unquote(const std::wstring& s) {
    const std::wstring t = Trim(s);
    if (t.size() >= 2 && t.front() == L'"' && t.back() == L'"') {
        return t.substr(1, t.size() - 2);
    }
    return t;
}

static std::wstring GetBaseTitleName() {
    if (g_currentFile.empty()) return L"Sem Titulo";
    const size_t pos = g_currentFile.find_last_of(L"\\/");
    return (pos == std::wstring::npos) ? g_currentFile : g_currentFile.substr(pos + 1);
}

static std::wstring GetCurrentDirectorySafe() {
    wchar_t buf[MAX_PATH] = { 0 };
    if (GetCurrentDirectoryW(MAX_PATH, buf) > 0) return buf;
    return L".";
}

static void RefreshTitle() {
    std::wstring title = g_modified ? L"*" : L"";
    title += GetBaseTitleName();
    title += L" - RungoPad";
    SetWindowTextW(g_hMain, title.c_str());
}

static void UpdateStatusBar() {
    if (!g_hStatus || !g_hEditor || !g_showStatus) return;

    DWORD selStart = 0;
    SendMessageW(g_hEditor, EM_GETSEL, reinterpret_cast<WPARAM>(&selStart), 0);

    const int lineIdx = static_cast<int>(SendMessageW(g_hEditor, EM_LINEFROMCHAR, static_cast<WPARAM>(selStart), 0));
    const int lineStartChar = static_cast<int>(SendMessageW(g_hEditor, EM_LINEINDEX, static_cast<WPARAM>(lineIdx), 0));
    const int colNum = (std::max)(1, static_cast<int>(selStart) - lineStartChar + 1);
    const int lineNum = lineIdx + 1;
    const int totalChars = GetWindowTextLengthW(g_hEditor);

    const std::wstring rightInfo =
        L"Ln " + std::to_wstring(lineNum) +
        L", Col " + std::to_wstring(colNum) +
        L" | Caracteres: " + std::to_wstring(totalChars);

    SendMessageW(g_hStatus, SB_SETTEXTW, 0, reinterpret_cast<LPARAM>(g_statusMsg.c_str()));
    SendMessageW(g_hStatus, SB_SETTEXTW, 1, reinterpret_cast<LPARAM>(rightInfo.c_str()));
}

static void SetStatusMessage(const std::wstring& msg) {
    g_statusMsg = msg;
    UpdateStatusBar();
}

static std::wstring GetEditorText() {
    const int len = GetWindowTextLengthW(g_hEditor);
    std::wstring buf(len + 1, L'\0');
    GetWindowTextW(g_hEditor, &buf[0], len + 1);
    buf.resize(len);
    return buf;
}

static void InsertTextAtSelection(const std::wstring& text) {
    SendMessageW(g_hEditor, EM_REPLACESEL, TRUE, reinterpret_cast<LPARAM>(text.c_str()));
    SetFocus(g_hEditor);
    g_modified = true;
    RefreshTitle();
    UpdateStatusBar();
}

static std::vector<std::wstring> SplitArgs(const std::wstring& input) {
    std::vector<std::wstring> args;
    std::wstring cur;
    bool inQuotes = false;

    for (size_t i = 0; i < input.size(); ++i) {
        const wchar_t c = input[i];
        if (c == L'"') {
            inQuotes = !inQuotes;
        }
        else if (c == L',' && !inQuotes) {
            args.push_back(Trim(cur));
            cur.clear();
        }
        else {
            cur.push_back(c);
        }
    }
    if (!cur.empty() || !args.empty()) {
        args.push_back(Trim(cur));
    }
    return args;
}

static std::wstring ExpandVars(const std::wstring& text, const std::map<std::wstring, std::wstring>& vars) {
    std::wstring out = text;
    for (const auto& kv : vars) {
        const std::wstring token = L"$" + kv.first;
        size_t pos = 0;
        while ((pos = out.find(token, pos)) != std::wstring::npos) {
            out.replace(pos, token.length(), kv.second);
            pos += kv.second.length();
        }
    }
    return out;
}

static int ParseIntArg(const std::vector<std::wstring>& args, size_t idx, int fallback, const std::map<std::wstring, std::wstring>& vars) {
    if (idx >= args.size()) return fallback;
    const std::wstring val = ExpandVars(Unquote(args[idx]), vars);
    if (val.empty()) return fallback;
    return _wtoi(val.c_str());
}

static float ParseFloatArg(const std::vector<std::wstring>& args, size_t idx, float fallback, const std::map<std::wstring, std::wstring>& vars) {
    if (idx >= args.size()) return fallback;
    const std::wstring val = ExpandVars(Unquote(args[idx]), vars);
    if (val.empty()) return fallback;
    return static_cast<float>(_wtof(val.c_str()));
}

static COLORREF ParseRgb(const std::vector<std::wstring>& args, size_t startIdx, COLORREF fallback, const std::map<std::wstring, std::wstring>& vars) {
    if (startIdx + 2 >= args.size()) return fallback;
    const int r = std::clamp(ParseIntArg(args, startIdx, 255, vars), 0, 255);
    const int g = std::clamp(ParseIntArg(args, startIdx + 1, 255, vars), 0, 255);
    const int b = std::clamp(ParseIntArg(args, startIdx + 2, 255, vars), 0, 255);
    return RGB(r, g, b);
}

static bool BoxesOverlap(float ax, float ay, int aw, int ah, float bx, float by, int bw, int bh) {
    return (ax < bx + bw) && (ax + aw > bx) && (ay < by + bh) && (ay + ah > by);
}

static void RespawnTargetAwayFromPlayer(ActiveGameState* st, int clientW, int clientH) {
    const int maxX = (std::max)(10, clientW - st->spec.target.w - 10);
    const int maxY = (std::max)(10, clientH - st->spec.target.h - 10);

    for (int attempt = 0; attempt < 25; ++attempt) {
        const float nx = static_cast<float>(10 + (std::rand() % maxX));
        const float ny = static_cast<float>(10 + (std::rand() % maxY));
        bool hitWall = false;
        for (const auto& obs : st->spec.obstacles) {
            if (BoxesOverlap(nx, ny, st->spec.target.w, st->spec.target.h, obs.x, obs.y, obs.w, obs.h)) {
                hitWall = true;
                break;
            }
        }
        if (!hitWall && !BoxesOverlap(nx, ny, st->spec.target.w, st->spec.target.h, st->spec.player.x, st->spec.player.y, st->spec.player.w, st->spec.player.h)) {
            st->spec.target.x = nx;
            st->spec.target.y = ny;
            return;
        }
    }
    st->spec.target.x = static_cast<float>(10 + (std::rand() % maxX));
    st->spec.target.y = static_cast<float>(10 + (std::rand() % maxY));
}

static void StepGameFrame(HWND hwnd, ActiveGameState* st) {
    if (!st || st->finished) return;

    RECT rc;
    GetClientRect(hwnd, &rc);
    const int cw = (std::max)(100, static_cast<int>(rc.right));
    const int ch = (std::max)(100, static_cast<int>(rc.bottom));

    for (auto& ent : st->spec.entities) {
        ent.x += ent.vx;
        ent.y += ent.vy;

        if (ent.bounceWalls) {
            if (ent.x <= 0.0f) {
                ent.x = 0.0f;
                ent.vx = std::abs(ent.vx);
            }
            else if (ent.x + ent.w >= static_cast<float>(cw)) {
                ent.x = static_cast<float>(cw - ent.w);
                ent.vx = -std::abs(ent.vx);
            }

            if (ent.y <= 0.0f) {
                ent.y = 0.0f;
                ent.vy = std::abs(ent.vy);
            }
            else if (ent.y + ent.h >= static_cast<float>(ch)) {
                ent.y = static_cast<float>(ch - ent.h);
                ent.vy = -std::abs(ent.vy);
            }
        }
    }

    if (st->spec.hasPlayer && GetForegroundWindow() == hwnd) {
        float dx = 0.0f;
        float dy = 0.0f;

        if ((GetAsyncKeyState(VK_LEFT) & 0x8000) || (GetAsyncKeyState('A') & 0x8000)) dx -= st->spec.playerSpeed;
        if ((GetAsyncKeyState(VK_RIGHT) & 0x8000) || (GetAsyncKeyState('D') & 0x8000)) dx += st->spec.playerSpeed;
        if ((GetAsyncKeyState(VK_UP) & 0x8000) || (GetAsyncKeyState('W') & 0x8000)) dy -= st->spec.playerSpeed;
        if ((GetAsyncKeyState(VK_DOWN) & 0x8000) || (GetAsyncKeyState('S') & 0x8000)) dy += st->spec.playerSpeed;

        if (dx != 0.0f && dy != 0.0f) {
            dx *= 0.7071f;
            dy *= 0.7071f;
        }

        const float nextX = std::clamp(st->spec.player.x + dx, 0.0f, static_cast<float>(cw - st->spec.player.w));
        bool hitX = false;
        for (const auto& obs : st->spec.obstacles) {
            if (BoxesOverlap(nextX, st->spec.player.y, st->spec.player.w, st->spec.player.h, obs.x, obs.y, obs.w, obs.h)) {
                hitX = true;
                break;
            }
        }
        if (!hitX) st->spec.player.x = nextX;

        const float nextY = std::clamp(st->spec.player.y + dy, 0.0f, static_cast<float>(ch - st->spec.player.h));
        bool hitY = false;
        for (const auto& obs : st->spec.obstacles) {
            if (BoxesOverlap(st->spec.player.x, nextY, st->spec.player.w, st->spec.player.h, obs.x, obs.y, obs.w, obs.h)) {
                hitY = true;
                break;
            }
        }
        if (!hitY) st->spec.player.y = nextY;

        if (st->spec.hasTarget && BoxesOverlap(
            st->spec.player.x, st->spec.player.y, st->spec.player.w, st->spec.player.h,
            st->spec.target.x, st->spec.target.y, st->spec.target.w, st->spec.target.h)) {
            st->score += 1;
            RespawnTargetAwayFromPlayer(st, cw, ch);

            if (st->score >= st->spec.winScore) {
                st->finished = true;
                KillTimer(hwnd, GAME_TIMER_ID);
                InvalidateRect(hwnd, nullptr, FALSE);
                MessageBoxW(hwnd, (L"Objetivo concluido! Pontos: " + std::to_wstring(st->score)).c_str(), L"RungoPad", MB_OK | MB_ICONINFORMATION);
                DestroyWindow(hwnd);
                return;
            }
        }
    }

    InvalidateRect(hwnd, nullptr, FALSE);
}

static void DrawShapeGdi(HDC memDc, const GameShapeSpec& s) {
    HBRUSH brush = CreateSolidBrush(s.color);
    HPEN pen = CreatePen(PS_SOLID, 1, s.color);
    HGDIOBJ oldBrush = SelectObject(memDc, brush);
    HGDIOBJ oldPen = SelectObject(memDc, pen);

    if (s.kind == 1) {
        Ellipse(memDc, static_cast<int>(s.x), static_cast<int>(s.y), static_cast<int>(s.x) + s.w, static_cast<int>(s.y) + s.h);
    }
    else if (s.kind == 2) {
        HPEN linePen = CreatePen(PS_SOLID, 2, s.color);
        SelectObject(memDc, linePen);
        MoveToEx(memDc, static_cast<int>(s.x), static_cast<int>(s.y), nullptr);
        LineTo(memDc, static_cast<int>(s.x2), static_cast<int>(s.y2));
        SelectObject(memDc, oldPen);
        DeleteObject(linePen);
    }
    else {
        RECT r{ static_cast<int>(s.x), static_cast<int>(s.y), static_cast<int>(s.x) + s.w, static_cast<int>(s.y) + s.h };
        FillRect(memDc, &r, brush);
    }

    SelectObject(memDc, oldBrush);
    SelectObject(memDc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);
}

static void RenderGameFrame(HWND hwnd, HDC hdc, ActiveGameState* st) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    const int cw = (std::max)(1, static_cast<int>(rc.right));
    const int ch = (std::max)(1, static_cast<int>(rc.bottom));

    HDC memDc = CreateCompatibleDC(hdc);
    HBITMAP backBmp = CreateCompatibleBitmap(hdc, cw, ch);
    HGDIOBJ oldBmp = SelectObject(memDc, backBmp);

    HBRUSH bgBrush = CreateSolidBrush(st ? st->spec.bgColor : RGB(18, 22, 32));
    RECT fullRect{ 0, 0, cw, ch };
    FillRect(memDc, &fullRect, bgBrush);
    DeleteObject(bgBrush);

    if (st) {
        if (st->spec.showGrid) {
            HPEN gridPen = CreatePen(PS_DOT, 1, RGB(45, 55, 75));
            HGDIOBJ oldPen = SelectObject(memDc, gridPen);
            for (int gx = 0; gx < cw; gx += 40) {
                MoveToEx(memDc, gx, 0, nullptr);
                LineTo(memDc, gx, ch);
            }
            for (int gy = 0; gy < ch; gy += 40) {
                MoveToEx(memDc, 0, gy, nullptr);
                LineTo(memDc, cw, gy);
            }
            SelectObject(memDc, oldPen);
            DeleteObject(gridPen);
        }

        for (const auto& sh : st->spec.shapes) {
            DrawShapeGdi(memDc, sh);
        }

        for (const auto& obs : st->spec.obstacles) {
            DrawShapeGdi(memDc, obs);
        }

        for (const auto& ent : st->spec.entities) {
            DrawShapeGdi(memDc, ent);
        }

        if (st->spec.hasTarget) {
            DrawShapeGdi(memDc, st->spec.target);
        }

        if (st->spec.hasPlayer) {
            DrawShapeGdi(memDc, st->spec.player);
        }

        SetBkMode(memDc, TRANSPARENT);
        SetTextColor(memDc, RGB(240, 244, 248));
        HGDIOBJ oldFont = g_hFont ? SelectObject(memDc, g_hFont) : nullptr;

        const std::wstring hud =
            st->spec.hudLabel + L"  |  Pontos: " + std::to_wstring(st->score) +
            L" / " + std::to_wstring(st->spec.winScore) + L"  |  WASD/Setas  |  ESC: Sair";
        TextOutW(memDc, 12, 10, hud.c_str(), static_cast<int>(hud.size()));

        if (oldFont) SelectObject(memDc, oldFont);
    }

    BitBlt(hdc, 0, 0, cw, ch, memDc, 0, 0, SRCCOPY);

    SelectObject(memDc, oldBmp);
    DeleteObject(backBmp);
    DeleteDC(memDc);
}

static LRESULT CALLBACK NativeGameProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    ActiveGameState* st = reinterpret_cast<ActiveGameState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    switch (msg) {
    case WM_CREATE: {
        CREATESTRUCTW* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        st = reinterpret_cast<ActiveGameState*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));

        const int fps = (st && st->spec.fps > 0) ? std::clamp(st->spec.fps, 10, 120) : 60;
        const UINT intervalMs = static_cast<UINT>(1000 / fps);
        SetTimer(hwnd, GAME_TIMER_ID, intervalMs, nullptr);
        break;
    }

    case WM_TIMER:
        if (wParam == GAME_TIMER_ID) {
            StepGameFrame(hwnd, st);
        }
        break;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RenderGameFrame(hwnd, hdc, st);
        EndPaint(hwnd, &ps);
        break;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) {
            DestroyWindow(hwnd);
        }
        break;

    case WM_DESTROY:
        KillTimer(hwnd, GAME_TIMER_ID);
        break;

    default:
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
    return 0;
}

static void LaunchNativeGameWindow(const GameWorldSpec& spec) {
    const wchar_t* clsName = L"RungoPadNativeGameWnd";
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.lpfnWndProc = NativeGameProc;
    wc.hInstance = g_hInst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = clsName;
    RegisterClassExW(&wc);

    ActiveGameState* state = new ActiveGameState();
    state->spec = spec;
    state->score = 0;
    state->finished = false;

    HWND hGame = CreateWindowExW(
        0, clsName, spec.title.c_str(),
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT, spec.width, spec.height,
        g_hMain, nullptr, g_hInst, state
    );

    if (!hGame) {
        delete state;
        SetStatusMessage(L"Erro ao abrir janela grafica");
        return;
    }

    SetStatusMessage(L"Executando jogo: " + spec.title);
    MSG m;
    while (IsWindow(hGame) && GetMessageW(&m, nullptr, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }

    SetStatusMessage(L"Execucao concluida");
    delete state;
}

static LRESULT CALLBACK ScriptUiProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        CREATESTRUCTW* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        UiWindowSpec* spec = reinterpret_cast<UiWindowSpec*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(spec));

        if (spec) {
            for (const auto& ctrl : spec->controls) {
                if (ctrl.type == UiCtrlType::Button) {
                    HWND hBtn = CreateWindowExW(
                        0, L"BUTTON", ctrl.text.c_str(),
                        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                        ctrl.x, ctrl.y, ctrl.w, ctrl.h,
                        hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ctrl.id)), g_hInst, nullptr
                    );
                    SendMessageW(hBtn, WM_SETFONT, reinterpret_cast<WPARAM>(g_hFont), TRUE);
                }
                else if (ctrl.type == UiCtrlType::Label) {
                    HWND hLbl = CreateWindowExW(
                        0, L"STATIC", ctrl.text.c_str(),
                        WS_CHILD | WS_VISIBLE,
                        ctrl.x, ctrl.y, ctrl.w, ctrl.h,
                        hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ctrl.id)), g_hInst, nullptr
                    );
                    SendMessageW(hLbl, WM_SETFONT, reinterpret_cast<WPARAM>(g_hFont), TRUE);
                }
                else if (ctrl.type == UiCtrlType::Input) {
                    HWND hInp = CreateWindowExW(
                        WS_EX_CLIENTEDGE, L"EDIT", ctrl.text.c_str(),
                        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                        ctrl.x, ctrl.y, ctrl.w, ctrl.h,
                        hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ctrl.id)), g_hInst, nullptr
                    );
                    SendMessageW(hInp, WM_SETFONT, reinterpret_cast<WPARAM>(g_hFont), TRUE);
                }
            }
        }
        break;
    }

    case WM_COMMAND: {
        const int id = LOWORD(wParam);
        if (HIWORD(wParam) == BN_CLICKED) {
            UiWindowSpec* spec = reinterpret_cast<UiWindowSpec*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
            std::wstring btnName = L"Botao #" + std::to_wstring(id);
            if (spec) {
                for (const auto& c : spec->controls) {
                    if (c.id == id) {
                        btnName = c.text;
                        break;
                    }
                }
            }
            MessageBoxW(hwnd, (L"Botao acionado: " + btnName).c_str(), L"RungoPad UI", MB_OK | MB_ICONINFORMATION);
        }
        break;
    }

    case WM_CLOSE:
        DestroyWindow(hwnd);
        break;

    default:
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
    return 0;
}

static void OpenNativeScriptWindow(const UiWindowSpec& spec) {
    const wchar_t* clsName = L"RungoPadScriptUiWnd";
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.lpfnWndProc = ScriptUiProc;
    wc.hInstance = g_hInst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_3DFACE + 1);
    wc.lpszClassName = clsName;
    RegisterClassExW(&wc);

    UiWindowSpec* heapSpec = new UiWindowSpec(spec);
    HWND hUi = CreateWindowExW(
        0, clsName, spec.title.c_str(),
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT, spec.width, spec.height,
        g_hMain, nullptr, g_hInst, heapSpec
    );

    if (!hUi) {
        delete heapSpec;
        return;
    }

    MSG m;
    while (IsWindow(hUi) && GetMessageW(&m, nullptr, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    delete heapSpec;
}

static void RunLinesRange(
    const std::vector<std::wstring>& lines,
    size_t startIdx,
    size_t endIdx,
    std::map<std::wstring, std::wstring>& vars
) {
    for (size_t i = startIdx; i < endIdx && i < lines.size(); ++i) {
        const int lineNum = static_cast<int>(i) + 1;
        const std::wstring clean = Trim(lines[i]);
        if (clean.empty() || clean.rfind(L"//", 0) == 0 || clean.rfind(L"#", 0) == 0) {
            continue;
        }

        if (clean.rfind(L"loop ", 0) == 0) {
            const int times = _wtoi(ExpandVars(Unquote(clean.substr(5)), vars).c_str());
            int depth = 1;
            size_t endPos = i + 1;
            while (endPos < lines.size() && depth > 0) {
                const std::wstring t = Trim(lines[endPos]);
                if (t.rfind(L"loop ", 0) == 0) depth++;
                else if (t == L"endloop") depth--;
                if (depth > 0) endPos++;
            }
            if (depth != 0) {
                MessageBoxW(g_hMain, (L"Linha " + std::to_wstring(lineNum) + L": falta endloop.").c_str(), L"RungoPad", MB_ICONERROR);
                return;
            }
            for (int r = 0; r < times; ++r) {
                vars[L"index"] = std::to_wstring(r);
                RunLinesRange(lines, i + 1, endPos, vars);
            }
            i = endPos;
            continue;
        }

        if (clean.rfind(L"if ", 0) == 0) {
            const std::vector<std::wstring> args = SplitArgs(clean.substr(3));
            int depth = 1;
            size_t endPos = i + 1;
            size_t elsePos = std::wstring::npos;
            while (endPos < lines.size() && depth > 0) {
                const std::wstring t = Trim(lines[endPos]);
                if (t.rfind(L"if ", 0) == 0) depth++;
                else if (t == L"else" && depth == 1 && elsePos == std::wstring::npos) elsePos = endPos;
                else if (t == L"endif") depth--;
                if (depth > 0) endPos++;
            }
            if (depth != 0) {
                MessageBoxW(g_hMain, (L"Linha " + std::to_wstring(lineNum) + L": falta endif.").c_str(), L"RungoPad", MB_ICONERROR);
                return;
            }

            bool cond = false;
            if (args.size() >= 2) {
                const std::wstring vName = Trim(args[0]);
                const std::wstring expected = ExpandVars(Unquote(args[1]), vars);
                const std::wstring actual = vars.count(vName) ? vars[vName] : L"";
                cond = (actual == expected);
            }

            if (cond) {
                const size_t trueEnd = (elsePos != std::wstring::npos) ? elsePos : endPos;
                RunLinesRange(lines, i + 1, trueEnd, vars);
            }
            else if (elsePos != std::wstring::npos) {
                RunLinesRange(lines, elsePos + 1, endPos, vars);
            }
            i = endPos;
            continue;
        }

        if (clean == L"else" || clean == L"endif" || clean == L"endloop") {
            continue;
        }

        if (clean.rfind(L"var ", 0) == 0 || clean.rfind(L"set ", 0) == 0) {
            const std::wstring rest = Trim(clean.substr(4));
            const size_t eq = rest.find(L'=');
            if (eq == std::wstring::npos) {
                MessageBoxW(g_hMain, (L"Linha " + std::to_wstring(lineNum) + L": sintaxe invalida em var/set.").c_str(), L"RungoPad", MB_ICONERROR);
                continue;
            }
            const std::wstring name = Trim(rest.substr(0, eq));
            const std::wstring val = ExpandVars(Unquote(rest.substr(eq + 1)), vars);
            vars[name] = val;
            continue;
        }

        const size_t sp = clean.find_first_of(L" \t");
        const std::wstring cmd = (sp == std::wstring::npos) ? clean : clean.substr(0, sp);
        const std::wstring argRaw = (sp == std::wstring::npos) ? L"" : Trim(clean.substr(sp + 1));
        const std::vector<std::wstring> args = SplitArgs(argRaw);

        if (cmd == L"msgbox") {
            const std::wstring title = (args.size() >= 1) ? ExpandVars(Unquote(args[0]), vars) : L"RungoPad";
            const std::wstring msg = (args.size() >= 2) ? ExpandVars(Unquote(args[1]), vars) : ExpandVars(Unquote(args[0]), vars);
            MessageBoxW(g_hMain, msg.c_str(), title.c_str(), MB_OK | MB_ICONINFORMATION);
        }
        else if (cmd == L"wait") {
            const int ms = std::clamp(ParseIntArg(args, 0, 200, vars), 0, 10000);
            Sleep(static_cast<DWORD>(ms));
        }
        else if (cmd == L"dir") {
            if (!args.empty() && !args[0].empty()) {
                CreateDirectoryW(ExpandVars(Unquote(args[0]), vars).c_str(), nullptr);
            }
        }
        else if (cmd == L"file") {
            if (args.size() >= 2) {
                const std::wstring p = ExpandVars(Unquote(args[0]), vars);
                const std::wstring txt = ExpandVars(Unquote(args[1]), vars);
                std::wofstream ofs(p, std::ios::binary);
                if (ofs.is_open()) { ofs << txt; ofs.close(); }
            }
        }
        else if (cmd == L"appendfile") {
            if (args.size() >= 2) {
                const std::wstring p = ExpandVars(Unquote(args[0]), vars);
                const std::wstring txt = ExpandVars(Unquote(args[1]), vars);
                std::wofstream ofs(p, std::ios::binary | std::ios::app);
                if (ofs.is_open()) { ofs << txt << L"\r\n"; ofs.close(); }
            }
        }
        else if (cmd == L"exists") {
            if (!args.empty() && !args[0].empty()) {
                const std::wstring p = ExpandVars(Unquote(args[0]), vars);
                vars[L"last_check"] = (GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES) ? L"true" : L"false";
            }
        }
        else if (cmd == L"readfile") {
            if (!args.empty() && !args[0].empty()) {
                const std::wstring p = ExpandVars(Unquote(args[0]), vars);
                std::wifstream ifs(p, std::ios::binary);
                if (ifs.is_open()) {
                    std::wstringstream buf;
                    buf << ifs.rdbuf();
                    vars[L"last_read"] = buf.str();
                }
            }
        }
        else if (cmd == L"deletefile") {
            if (!args.empty() && !args[0].empty()) {
                DeleteFileW(ExpandVars(Unquote(args[0]), vars).c_str());
            }
        }
        else if (cmd == L"abrir" || cmd == L"exec") {
            if (!args.empty() && !args[0].empty()) {
                const std::wstring target = ExpandVars(Unquote(args[0]), vars);
                ShellExecuteW(nullptr, L"open", target.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            }
        }
        else if (cmd == L"ui_window") {
            g_pendingUi = UiWindowSpec{};
            g_pendingUi.title = (args.size() >= 1) ? ExpandVars(Unquote(args[0]), vars) : L"RungoPad Janela";
            g_pendingUi.width = (std::max)(180, ParseIntArg(args, 1, 420, vars));
            g_pendingUi.height = (std::max)(140, ParseIntArg(args, 2, 240, vars));
        }
        else if (cmd == L"ui_label" || cmd == L"ui_button" || cmd == L"ui_input") {
            if (args.size() >= 5) {
                UiControlSpec spec;
                if (cmd == L"ui_button") spec.type = UiCtrlType::Button;
                else if (cmd == L"ui_label") spec.type = UiCtrlType::Label;
                else spec.type = UiCtrlType::Input;
                spec.text = ExpandVars(Unquote(args[0]), vars);
                spec.x = ParseIntArg(args, 1, 20, vars);
                spec.y = ParseIntArg(args, 2, 20, vars);
                spec.w = (std::max)(24, ParseIntArg(args, 3, 120, vars));
                spec.h = (std::max)(20, ParseIntArg(args, 4, 24, vars));
                spec.id = 5000 + static_cast<int>(g_pendingUi.controls.size()) + 1;
                g_pendingUi.controls.push_back(spec);
            }
        }
        else if (cmd == L"ui_show") {
            OpenNativeScriptWindow(g_pendingUi);
        }
        else if (cmd == L"game_window") {
            g_pendingGame = GameWorldSpec{};
            g_pendingGame.title = (args.size() >= 1) ? ExpandVars(Unquote(args[0]), vars) : L"RungoPad Jogo";
            g_pendingGame.width = (std::max)(280, ParseIntArg(args, 1, 680, vars));
            g_pendingGame.height = (std::max)(200, ParseIntArg(args, 2, 440, vars));
            g_pendingGame.fps = std::clamp(ParseIntArg(args, 3, 60, vars), 10, 120);
        }
        else if (cmd == L"game_bg") {
            g_pendingGame.bgColor = ParseRgb(args, 0, RGB(18, 22, 32), vars);
            g_pendingGame.showGrid = (ParseIntArg(args, 3, 0, vars) != 0);
        }
        else if (cmd == L"game_player") {
            if (args.size() >= 5) {
                g_pendingGame.hasPlayer = true;
                g_pendingGame.player.x = ParseFloatArg(args, 0, 80.0f, vars);
                g_pendingGame.player.y = ParseFloatArg(args, 1, 180.0f, vars);
                g_pendingGame.player.w = (std::max)(8, ParseIntArg(args, 2, 26, vars));
                g_pendingGame.player.h = (std::max)(8, ParseIntArg(args, 3, 26, vars));
                g_pendingGame.playerSpeed = std::clamp(ParseFloatArg(args, 4, 5.0f, vars), 0.5f, 30.0f);
                g_pendingGame.player.color = ParseRgb(args, 5, RGB(70, 220, 120), vars);
            }
        }
        else if (cmd == L"game_target") {
            if (args.size() >= 4) {
                g_pendingGame.hasTarget = true;
                g_pendingGame.target.x = ParseFloatArg(args, 0, 440.0f, vars);
                g_pendingGame.target.y = ParseFloatArg(args, 1, 180.0f, vars);
                g_pendingGame.target.w = (std::max)(8, ParseIntArg(args, 2, 22, vars));
                g_pendingGame.target.h = (std::max)(8, ParseIntArg(args, 3, 22, vars));
                g_pendingGame.target.color = ParseRgb(args, 4, RGB(255, 205, 50), vars);
            }
        }
        else if (cmd == L"game_obstacle") {
            if (args.size() >= 4) {
                GameShapeSpec obs;
                obs.name = L"obs";
                obs.kind = 0;
                obs.isObstacle = true;
                obs.x = ParseFloatArg(args, 0, 260.0f, vars);
                obs.y = ParseFloatArg(args, 1, 120.0f, vars);
                obs.w = (std::max)(8, ParseIntArg(args, 2, 32, vars));
                obs.h = (std::max)(8, ParseIntArg(args, 3, 140, vars));
                obs.color = ParseRgb(args, 4, RGB(220, 70, 80), vars);
                g_pendingGame.obstacles.push_back(obs);
            }
        }
        else if (cmd == L"game_entity") {
            if (args.size() >= 7) {
                GameShapeSpec ent;
                ent.name = ExpandVars(Unquote(args[0]), vars);
                ent.kind = 0;
                ent.x = ParseFloatArg(args, 1, 100.0f, vars);
                ent.y = ParseFloatArg(args, 2, 100.0f, vars);
                ent.w = (std::max)(6, ParseIntArg(args, 3, 20, vars));
                ent.h = (std::max)(6, ParseIntArg(args, 4, 20, vars));
                ent.vx = ParseFloatArg(args, 5, 2.0f, vars);
                ent.vy = ParseFloatArg(args, 6, 2.0f, vars);
                ent.color = ParseRgb(args, 7, RGB(120, 190, 255), vars);
                g_pendingGame.entities.push_back(ent);
            }
        }
        else if (cmd == L"game_sprite") {
            if (args.size() >= 5) {
                GameShapeSpec sh;
                sh.kind = std::clamp(ParseIntArg(args, 0, 0, vars), 0, 2);
                sh.x = ParseFloatArg(args, 1, 50.0f, vars);
                sh.y = ParseFloatArg(args, 2, 50.0f, vars);
                if (sh.kind == 2) {
                    sh.x2 = ParseFloatArg(args, 3, 120.0f, vars);
                    sh.y2 = ParseFloatArg(args, 4, 120.0f, vars);
                    sh.color = ParseRgb(args, 5, RGB(180, 180, 255), vars);
                }
                else {
                    sh.w = (std::max)(4, ParseIntArg(args, 3, 32, vars));
                    sh.h = (std::max)(4, ParseIntArg(args, 4, 32, vars));
                    sh.color = ParseRgb(args, 5, RGB(180, 180, 255), vars);
                }
                g_pendingGame.shapes.push_back(sh);
            }
        }
        else if (cmd == L"game_bounce") {
            if (!args.empty()) {
                const std::wstring targetName = ExpandVars(Unquote(args[0]), vars);
                for (auto& ent : g_pendingGame.entities) {
                    if (ent.name == targetName) ent.bounceWalls = true;
                }
            }
        }
        else if (cmd == L"game_hud") {
            if (!args.empty()) {
                g_pendingGame.hudLabel = ExpandVars(Unquote(args[0]), vars);
            }
            if (args.size() >= 2) {
                g_pendingGame.winScore = (std::max)(1, ParseIntArg(args, 1, 10, vars));
            }
        }
        else if (cmd == L"game_start" || cmd == L"start_game") {
            LaunchNativeGameWindow(g_pendingGame);
        }
        else {
            MessageBoxW(
                g_hMain,
                (L"Linha " + std::to_wstring(lineNum) + L": comando desconhecido \"" + cmd + L"\".").c_str(),
                L"RungoPad", MB_ICONWARNING
            );
        }
    }
}

static void ExecuteScriptCode(const std::wstring& code) {
    SetStatusMessage(L"Executando script...");
    g_pendingUi = UiWindowSpec{};
    g_pendingGame = GameWorldSpec{};

    std::vector<std::wstring> lines;
    std::wstringstream ss(code);
    std::wstring line;
    while (std::getline(ss, line)) {
        lines.push_back(line);
    }

    std::map<std::wstring, std::wstring> vars;
    RunLinesRange(lines, 0, lines.size(), vars);
    SetStatusMessage(L"Execucao concluida");
}

static void GenerateStandaloneExe() {
    OPENFILENAMEW ofn{};
    wchar_t szFile[MAX_PATH] = L"MeuPrograma.exe";
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_hMain;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = L"Aplicativo Windows (*.exe)\0*.exe\0Todos os Arquivos (*.*)\0*.*\0";
    ofn.lpstrDefExt = L"exe";
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;

    if (!GetSaveFileNameW(&ofn)) return;

    wchar_t selfPath[MAX_PATH] = { 0 };
    GetModuleFileNameW(nullptr, selfPath, MAX_PATH);

    if (!CopyFileW(selfPath, szFile, FALSE)) {
        MessageBoxW(g_hMain, L"Falha ao gerar o arquivo executavel.", L"RungoPad", MB_ICONERROR);
        return;
    }

    std::wstring exePathStr(szFile);
    std::wstring sideScript = exePathStr;
    const size_t dotPos = sideScript.find_last_of(L'.');
    if (dotPos != std::wstring::npos) {
        sideScript = sideScript.substr(0, dotPos) + L".rungo";
    }
    else {
        sideScript += L".rungo";
    }

    const std::wstring code = GetEditorText();
    std::wofstream ofs(sideScript, std::ios::binary);
    if (ofs.is_open()) {
        ofs << code;
        ofs.close();
    }

    SetStatusMessage(L"Executavel Standalone gerado com sucesso!");
    const int askRun = MessageBoxW(
        g_hMain,
        L"Executavel gerado com sucesso!\nEle funciona em qualquer computador sem precisar de Visual Studio.\n\nDeseja executar o programa agora?",
        L"RungoPad",
        MB_YESNO | MB_ICONINFORMATION
    );

    if (askRun == IDYES) {
        ShellExecuteW(nullptr, L"open", szFile, nullptr, nullptr, SW_SHOWNORMAL);
    }
}

static LRESULT CALLBACK DictionaryDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static std::vector<CommandDocEntry> s_docs;

    switch (msg) {
    case WM_CREATE: {
        s_docs = BuildCommandDictionary();
        HWND hList = CreateWindowExW(
            WS_EX_CLIENTEDGE, L"LISTBOX", nullptr,
            WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY,
            12, 12, 140, 295,
            hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_DICT_LIST)), g_hInst, nullptr
        );
        SendMessageW(hList, WM_SETFONT, reinterpret_cast<WPARAM>(g_hFont), TRUE);

        HWND hDetail = CreateWindowExW(
            WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
            164, 12, 360, 250,
            hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_DICT_DETAIL)), g_hInst, nullptr
        );
        SendMessageW(hDetail, WM_SETFONT, reinterpret_cast<WPARAM>(g_hFont), TRUE);

        HWND hBtn = CreateWindowExW(
            0, L"BUTTON", L"Inserir Exemplo no Editor",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            245, 274, 200, 32,
            hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_DICT_INSERT)), g_hInst, nullptr
        );
        SendMessageW(hBtn, WM_SETFONT, reinterpret_cast<WPARAM>(g_hFont), TRUE);

        for (const auto& d : s_docs) {
            SendMessageW(hList, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(d.cmd.c_str()));
        }
        SendMessageW(hList, LB_SETCURSEL, 0, 0);
        SendMessageW(hwnd, WM_COMMAND, MAKEWPARAM(IDC_DICT_LIST, LBN_SELCHANGE), reinterpret_cast<LPARAM>(hList));
        break;
    }

    case WM_COMMAND: {
        const int id = LOWORD(wParam);
        const int code = HIWORD(wParam);

        if (id == IDC_DICT_LIST && code == LBN_SELCHANGE) {
            HWND hList = GetDlgItem(hwnd, IDC_DICT_LIST);
            HWND hDetail = GetDlgItem(hwnd, IDC_DICT_DETAIL);
            const int sel = static_cast<int>(SendMessageW(hList, LB_GETCURSEL, 0, 0));
            if (sel >= 0 && sel < static_cast<int>(s_docs.size())) {
                const auto& d = s_docs[sel];
                std::wstring info =
                    L"COMANDO: " + d.cmd + L"\r\n\r\n" +
                    L"SINTAXE:\r\n" + d.syntax + L"\r\n\r\n" +
                    L"DESCRICAO:\r\n" + d.desc + L"\r\n\r\n" +
                    L"EXEMPLO PRATICO:\r\n" + d.example;
                SetWindowTextW(hDetail, info.c_str());
            }
        }
        else if (id == IDC_DICT_INSERT && code == BN_CLICKED) {
            HWND hList = GetDlgItem(hwnd, IDC_DICT_LIST);
            const int sel = static_cast<int>(SendMessageW(hList, LB_GETCURSEL, 0, 0));
            if (sel >= 0 && sel < static_cast<int>(s_docs.size())) {
                InsertTextAtSelection(s_docs[sel].example + L"\r\n");
                DestroyWindow(hwnd);
            }
        }
        break;
    }

    case WM_CLOSE:
        DestroyWindow(hwnd);
        break;

    default:
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
    return 0;
}

static void OpenDictionaryWindow() {
    const wchar_t* clsName = L"RungoPadDictionaryWnd";
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.lpfnWndProc = DictionaryDlgProc;
    wc.hInstance = g_hInst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_3DFACE + 1);
    wc.lpszClassName = clsName;
    RegisterClassExW(&wc);

    HWND hDlg = CreateWindowExW(
        WS_EX_DLGMODALFRAME, clsName, L"Dicionario de Comandos - RungoScript",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT, 550, 355,
        g_hMain, nullptr, g_hInst, nullptr
    );

    if (!hDlg) return;

    MSG m;
    while (IsWindow(hDlg) && GetMessageW(&m, nullptr, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
}

static void DoOpenFile() {
    OPENFILENAMEW ofn{};
    wchar_t szFile[MAX_PATH] = { 0 };
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_hMain;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = L"RungoScript (*.rungo)\0*.rungo\0Todos os Arquivos (*.*)\0*.*\0";
    ofn.lpstrDefExt = L"rungo";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

    if (GetOpenFileNameW(&ofn)) {
        std::wifstream ifs(szFile, std::ios::binary);
        if (ifs.is_open()) {
            std::wstringstream wss;
            wss << ifs.rdbuf();
            SetWindowTextW(g_hEditor, wss.str().c_str());
            g_currentFile = szFile;
            g_modified = false;
            RefreshTitle();
            SetStatusMessage(L"Pronto");
        }
    }
}

static bool DoSaveFile(bool saveAs) {
    wchar_t szFile[MAX_PATH] = { 0 };
    if (!saveAs && !g_currentFile.empty()) {
        wcscpy_s(szFile, g_currentFile.c_str());
    }
    else {
        OPENFILENAMEW ofn{};
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = g_hMain;
        ofn.lpstrFile = szFile;
        ofn.nMaxFile = MAX_PATH;
        ofn.lpstrFilter = L"RungoScript (*.rungo)\0*.rungo\0Todos os Arquivos (*.*)\0*.*\0";
        ofn.lpstrDefExt = L"rungo";
        ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
        if (!GetSaveFileNameW(&ofn)) return false;
    }

    const std::wstring buf = GetEditorText();
    std::wofstream ofs(szFile, std::ios::binary);
    if (!ofs.is_open()) {
        MessageBoxW(g_hMain, L"Nao foi possivel salvar o arquivo.", L"RungoPad", MB_ICONERROR);
        return false;
    }
    ofs << buf;
    ofs.close();

    g_currentFile = szFile;
    g_modified = false;
    RefreshTitle();
    SetStatusMessage(L"Pronto");
    return true;
}

static void DoChooseFont() {
    CHOOSEFONTW cf{};
    LOGFONTW lf{};
    if (g_hFont) {
        GetObjectW(g_hFont, sizeof(LOGFONTW), &lf);
    }
    else {
        wcscpy_s(lf.lfFaceName, L"Consolas");
        lf.lfHeight = -16;
    }

    cf.lStructSize = sizeof(cf);
    cf.hwndOwner = g_hMain;
    cf.lpLogFont = &lf;
    cf.Flags = CF_SCREENFONTS | CF_INITTOLOGFONTSTRUCT;

    if (ChooseFontW(&cf)) {
        HFONT nextFont = CreateFontIndirectW(&lf);
        if (nextFont) {
            if (g_hFont) DeleteObject(g_hFont);
            g_hFont = nextFont;
            SendMessageW(g_hEditor, WM_SETFONT, reinterpret_cast<WPARAM>(g_hFont), TRUE);
        }
    }
}

static void LayoutMainControls(HWND hwnd) {
    RECT rc;
    GetClientRect(hwnd, &rc);

    int statusH = 0;
    if (g_hStatus && g_showStatus) {
        ShowWindow(g_hStatus, SW_SHOW);
        SendMessageW(g_hStatus, WM_SIZE, 0, 0);
        RECT rcSt;
        GetWindowRect(g_hStatus, &rcSt);
        statusH = rcSt.bottom - rcSt.top;
    }
    else if (g_hStatus) {
        ShowWindow(g_hStatus, SW_HIDE);
    }

    const int editorH = (std::max)(40, static_cast<int>(rc.bottom) - statusH);
    MoveWindow(g_hEditor, 0, 0, rc.right, editorH, TRUE);
}

static void RecreateEditor(bool wrap) {
    const std::wstring text = GetEditorText();
    if (g_hEditor) DestroyWindow(g_hEditor);

    DWORD style = WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_NOHIDESEL;
    if (!wrap) {
        style |= WS_HSCROLL | ES_AUTOHSCROLL;
    }

    g_hEditor = CreateWindowExW(
        0, L"EDIT", text.c_str(),
        style, 0, 0, 100, 100,
        g_hMain, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_EDITOR)), g_hInst, nullptr
    );
    SendMessageW(g_hEditor, WM_SETFONT, reinterpret_cast<WPARAM>(g_hFont), TRUE);
    LayoutMainControls(g_hMain);
    UpdateStatusBar();
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        INITCOMMONCONTROLSEX icc{ sizeof(INITCOMMONCONTROLSEX), ICC_BAR_CLASSES };
        InitCommonControlsEx(&icc);

        g_hFont = CreateFontW(
            16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas"
        );

        DWORD style = WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_NOHIDESEL;
        if (!g_wordWrap) style |= WS_HSCROLL | ES_AUTOHSCROLL;

        g_hEditor = CreateWindowExW(
            0, L"EDIT", L"",
            style, 0, 0, 100, 100,
            hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_EDITOR)), g_hInst, nullptr
        );
        SendMessageW(g_hEditor, WM_SETFONT, reinterpret_cast<WPARAM>(g_hFont), TRUE);

        g_hStatus = CreateWindowExW(
            0, STATUSCLASSNAMEW, nullptr,
            WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_STATUS)), g_hInst, nullptr
        );

        const int parts[2] = { 340, -1 };
        SendMessageW(g_hStatus, SB_SETPARTS, 2, reinterpret_cast<LPARAM>(parts));
        RefreshTitle();
        UpdateStatusBar();
        break;
    }

    case WM_SIZE:
        LayoutMainControls(hwnd);
        break;

    case WM_KEYDOWN:
        if (wParam == VK_F1) {
            OpenDictionaryWindow();
            return 0;
        }
        if (wParam == VK_F5) {
            ExecuteScriptCode(GetEditorText());
            return 0;
        }
        break;

    case WM_KEYUP:
    case WM_LBUTTONUP:
        UpdateStatusBar();
        break;

    case WM_COMMAND: {
        if (reinterpret_cast<HWND>(lParam) == g_hEditor) {
            if (HIWORD(wParam) == EN_CHANGE) {
                g_modified = true;
                RefreshTitle();
                UpdateStatusBar();
            }
            else if (HIWORD(wParam) == EN_UPDATE || HIWORD(wParam) == EN_SETFOCUS) {
                UpdateStatusBar();
            }
            break;
        }

        switch (LOWORD(wParam)) {
        case IDM_ARQUIVO_NOVO:
            g_currentFile.clear();
            g_modified = false;
            SetWindowTextW(g_hEditor, L"");
            RefreshTitle();
            SetStatusMessage(L"Pronto");
            break;
        case IDM_ARQUIVO_ABRIR:
            DoOpenFile();
            break;
        case IDM_ARQUIVO_SALVAR:
            DoSaveFile(false);
            break;
        case IDM_ARQUIVO_SALVARCOMO:
            DoSaveFile(true);
            break;
        case IDM_ARQUIVO_SAIR:
            DestroyWindow(hwnd);
            break;

        case IDM_EDITAR_DESFAZER:
            SendMessageW(g_hEditor, EM_UNDO, 0, 0);
            UpdateStatusBar();
            break;
        case IDM_EDITAR_RECORTAR:
            SendMessageW(g_hEditor, WM_CUT, 0, 0);
            UpdateStatusBar();
            break;
        case IDM_EDITAR_COPIAR:
            SendMessageW(g_hEditor, WM_COPY, 0, 0);
            break;
        case IDM_EDITAR_COLAR:
            SendMessageW(g_hEditor, WM_PASTE, 0, 0);
            UpdateStatusBar();
            break;
        case IDM_EDITAR_SELECIONARTD:
            SendMessageW(g_hEditor, EM_SETSEL, 0, -1);
            UpdateStatusBar();
            break;

        case IDM_EXECUTAR_TESTAR:
            ExecuteScriptCode(GetEditorText());
            break;
        case IDM_EXECUTAR_GERAR_EXE:
            GenerateStandaloneExe();
            break;
        case IDM_EXECUTAR_ABRIR_PASTA: {
            std::wstring folder = GetCurrentDirectorySafe();
            if (!g_currentFile.empty()) {
                const size_t pos = g_currentFile.find_last_of(L"\\/");
                if (pos != std::wstring::npos) folder = g_currentFile.substr(0, pos);
            }
            ShellExecuteW(nullptr, L"open", folder.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            break;
        }

        case IDM_FORMATAR_QUEBRA:
            g_wordWrap = !g_wordWrap;
            CheckMenuItem(GetMenu(hwnd), IDM_FORMATAR_QUEBRA, MF_BYCOMMAND | (g_wordWrap ? MF_CHECKED : MF_UNCHECKED));
            RecreateEditor(g_wordWrap);
            break;
        case IDM_FORMATAR_FONTE:
            DoChooseFont();
            break;

        case IDM_EXIBIR_STATUS:
            g_showStatus = !g_showStatus;
            CheckMenuItem(GetMenu(hwnd), IDM_EXIBIR_STATUS, MF_BYCOMMAND | (g_showStatus ? MF_CHECKED : MF_UNCHECKED));
            LayoutMainControls(hwnd);
            UpdateStatusBar();
            break;

        case IDM_AJUDA_DICIONARIO:
            OpenDictionaryWindow();
            break;
        case IDM_AJUDA_SOBRE:
            MessageBoxW(hwnd, L"RungoPad\nEditor Win32 C++, Dicionario RungoScript e Motor Grafico/Jogos", L"Sobre o RungoPad", MB_OK | MB_ICONINFORMATION);
            break;
        }
        break;
    }

    case WM_DESTROY:
        if (g_hFont) DeleteObject(g_hFont);
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    g_hInst = hInstance;

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = L"RungoPadWin32Window";
    wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    wc.hIconSm = LoadIconW(nullptr, IDI_APPLICATION);

    if (!RegisterClassExW(&wc)) return 1;

    HMENU hMenu = CreateMenu();
    HMENU hArquivo = CreatePopupMenu();
    HMENU hEditar = CreatePopupMenu();
    HMENU hExecutar = CreatePopupMenu();
    HMENU hFormatar = CreatePopupMenu();
    HMENU hExibir = CreatePopupMenu();
    HMENU hAjuda = CreatePopupMenu();

    AppendMenuW(hArquivo, MF_STRING, IDM_ARQUIVO_NOVO, L"&Novo");
    AppendMenuW(hArquivo, MF_STRING, IDM_ARQUIVO_ABRIR, L"&Abrir...");
    AppendMenuW(hArquivo, MF_STRING, IDM_ARQUIVO_SALVAR, L"&Salvar");
    AppendMenuW(hArquivo, MF_STRING, IDM_ARQUIVO_SALVARCOMO, L"Salvar &como...");
    AppendMenuW(hArquivo, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hArquivo, MF_STRING, IDM_ARQUIVO_SAIR, L"Sai&r");

    AppendMenuW(hEditar, MF_STRING, IDM_EDITAR_DESFAZER, L"&Desfazer");
    AppendMenuW(hEditar, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hEditar, MF_STRING, IDM_EDITAR_RECORTAR, L"Recor&tar");
    AppendMenuW(hEditar, MF_STRING, IDM_EDITAR_COPIAR, L"&Copiar");
    AppendMenuW(hEditar, MF_STRING, IDM_EDITAR_COLAR, L"Co&lar");
    AppendMenuW(hEditar, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hEditar, MF_STRING, IDM_EDITAR_SELECIONARTD, L"Selecionar &tudo");

    AppendMenuW(hExecutar, MF_STRING, IDM_EXECUTAR_TESTAR, L"&Testar Programa Agora\tF5");
    AppendMenuW(hExecutar, MF_STRING, IDM_EXECUTAR_GERAR_EXE, L"&Gerar Executavel (.exe)\tCtrl+G");
    AppendMenuW(hExecutar, MF_STRING, IDM_EXECUTAR_ABRIR_PASTA, L"&Abrir Pasta do Arquivo");

    AppendMenuW(hFormatar, MF_STRING, IDM_FORMATAR_QUEBRA, L"&Quebra automatica de linha");
    AppendMenuW(hFormatar, MF_STRING, IDM_FORMATAR_FONTE, L"&Fonte...");

    AppendMenuW(hExibir, MF_STRING | MF_CHECKED, IDM_EXIBIR_STATUS, L"&Barra de status");

    AppendMenuW(hAjuda, MF_STRING, IDM_AJUDA_DICIONARIO, L"&Dicionario de Comandos\tF1");
    AppendMenuW(hAjuda, MF_STRING, IDM_AJUDA_SOBRE, L"&Sobre o RungoPad");

    AppendMenuW(hMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(hArquivo), L"&Arquivo");
    AppendMenuW(hMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(hEditar), L"&Editar");
    AppendMenuW(hMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(hExecutar), L"&Executar");
    AppendMenuW(hMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(hFormatar), L"&Formatar");
    AppendMenuW(hMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(hExibir), L"&Exibir");
    AppendMenuW(hMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(hAjuda), L"&Ajuda");

    g_hMain = CreateWindowExW(
        0, wc.lpszClassName, L"*Sem Titulo - RungoPad",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 960, 600,
        nullptr, hMenu, hInstance, nullptr
    );

    if (!g_hMain) return 1;

    ACCEL accels[] = {
        { FVIRTKEY, VK_F1, IDM_AJUDA_DICIONARIO },
        { FVIRTKEY, VK_F5, IDM_EXECUTAR_TESTAR },
        { FVIRTKEY | FCONTROL, 'G', IDM_EXECUTAR_GERAR_EXE }
    };
    HACCEL hAccel = CreateAcceleratorTableW(accels, 3);

    ShowWindow(g_hMain, nCmdShow);
    UpdateWindow(g_hMain);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (!hAccel || !TranslateAcceleratorW(g_hMain, hAccel, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    if (hAccel) DestroyAcceleratorTable(hAccel);
    return static_cast<int>(msg.wParam);
}