#ifndef UNICODE
#define UNICODE
#endif

#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <cstdint>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "shell32.lib")

constexpr char PAYLOAD_MAGIC[] = "RUNGOPAD_EXEC_BUNDLE_2026";
constexpr size_t MAGIC_LEN = sizeof(PAYLOAD_MAGIC) - 1;

constexpr int ID_EDIT = 101;
constexpr int ID_STATUSBAR = 102;
constexpr int ID_DICT_LIST = 201;
constexpr int ID_DICT_DESC = 202;
constexpr int ID_DICT_INSERT = 203;

constexpr int IDM_FILE_NEW = 40001;
constexpr int IDM_FILE_OPEN = 40002;
constexpr int IDM_FILE_SAVE = 40003;
constexpr int IDM_FILE_SAVEAS = 40004;
constexpr int IDM_FILE_EXIT = 40005;

constexpr int IDM_EDIT_UNDO = 40006;
constexpr int IDM_EDIT_CUT = 40007;
constexpr int IDM_EDIT_COPY = 40008;
constexpr int IDM_EDIT_PASTE = 40009;
constexpr int IDM_EDIT_SELECTALL = 40010;
constexpr int IDM_EDIT_DATETIME = 40011;
constexpr int IDM_EDIT_FIND = 40020;

constexpr int IDM_BUILD_RUNGO_RUN = 40023;
constexpr int IDM_BUILD_RUNGO_EXE = 40022;
constexpr int IDM_BUILD_OPEN_FOLDER = 40019;

constexpr int IDM_FORMAT_WORDWRAP = 40012;
constexpr int IDM_FORMAT_FONT = 40021;
constexpr int IDM_VIEW_STATUSBAR = 40013;
constexpr int IDM_HELP_DICT = 40024;
constexpr int IDM_HELP_ABOUT = 40014;

static HWND hEdit = nullptr;
static HWND hStatusBar = nullptr;
static HWND hFindDlg = nullptr;
static HFONT hFont = nullptr;
static LOGFONTW currentLogFont = { 0 };
static WNDPROC origEditProc = nullptr;
static UINT uFindReplaceMsg = 0;

static FINDREPLACEW fr = { 0 };
static wchar_t szFindWhat[256] = { 0 };

static bool isModified = false;
static bool wordWrapEnabled = true;
static bool statusBarVisible = true;
static std::wstring currentFilePath = L"";

struct DictEntry {
    std::wstring command;
    std::wstring syntax;
    std::wstring description;
    std::wstring example;
};

static const std::vector<DictEntry> RUNGO_DICTIONARY = {
    { L"var", L"var nome = \"valor\"", L"Declara uma variavel de texto (string) na memoria.", L"var saudacao = \"Ola Mundo!\"" },
    { L"int", L"int numero = 10", L"Declara uma variavel numerica inteira.", L"int vezes = 3" },
    { L"msgbox", L"msgbox \"Titulo\", \"Mensagem\"", L"Exibe uma janela nativa de informacao do Windows.", L"msgbox \"Aviso\", \"Operacao concluida com sucesso!\"" },
    { L"warn", L"warn \"Titulo\", \"Mensagem\"", L"Exibe uma janela de alerta com icone amarelo.", L"warn \"Atencao\", \"Verifique os dados antes de continuar.\"" },
    { L"error", L"error \"Titulo\", \"Mensagem\"", L"Exibe uma janela de erro critico com icone vermelho.", L"error \"Falha\", \"Nao foi possivel acessar o arquivo.\"" },
    { L"ask", L"ask varResposta, \"Titulo\", \"Pergunta\"", L"Faz uma pergunta Sim/Nao e guarda \"YES\" ou \"NO\" na variavel.", L"ask resp, \"Confirmar\", \"Deseja abrir a calculadora?\"" },
    { L"open", L"open \"programa_ou_link\"", L"Abre qualquer programa, arquivo, pasta ou site no Windows.", L"open \"calc.exe\"" },
    { L"writefile", L"writefile \"arquivo.txt\", \"texto\"", L"Cria um arquivo de texto e grava o conteudo nele.", L"writefile \"nota.txt\", \"Gerado pelo meu app Rungo!\"" },
    { L"appendfile", L"appendfile \"arquivo.txt\", \"linha\"", L"Adiciona uma nova linha ao final de um arquivo existente.", L"appendfile \"log.txt\", \"Evento registrado.\"" },
    { L"mkdir", L"mkdir \"NomeDaPasta\"", L"Cria uma nova pasta no diretorio atual.", L"mkdir \"MeusArquivos\"" },
    { L"copyfile", L"copyfile \"origem.txt\", \"destino.txt\"", L"Copia um arquivo de um lugar para outro.", L"copyfile \"nota.txt\", \"MeusArquivos\\\\copia.txt\"" },
    { L"deletefile", L"deletefile \"arquivo.txt\"", L"Apaga um arquivo do disco.", L"deletefile \"temporario.txt\"" },
    { L"exec", L"exec \"comando_cmd\"", L"Executa um comando silencioso no sistema operacional.", L"exec \"echo Executado > status.txt\"" },
    { L"clipboard", L"clipboard \"texto\"", L"Copia um texto diretamente para a Area de Transferencia (Ctrl+C).", L"clipboard \"Texto copiado automaticamente!\"" },
    { L"beep", L"beep frequencia, duracao_ms", L"Emite um som nativo pelo alto-falante do sistema.", L"beep 850, 250" },
    { L"sleep", L"sleep milissegundos", L"Pausa a execucao do programa pelo tempo especificado.", L"sleep 1000" },
    { L"repeat", L"repeat N ... end", L"Repete um bloco de comandos N vezes.", L"repeat 3\r\n    beep 700, 150\r\n    sleep 200\r\nend" },
    { L"exit", L"exit 0", L"Encerra imediatamente a execucao do programa.", L"exit 0" }
};

static std::wstring Trim(const std::wstring& str) {
    size_t first = str.find_first_not_of(L" \t\r\n");
    if (first == std::wstring::npos) return L"";
    size_t last = str.find_last_not_of(L" \t\r\n");
    return str.substr(first, (last - first + 1));
}

static std::vector<std::wstring> SplitArgs(const std::wstring& text) {
    std::vector<std::wstring> args;
    bool inQuotes = false;
    std::wstring current;
    for (size_t i = 0; i < text.size(); ++i) {
        wchar_t c = text[i];
        if (c == L'"') {
            inQuotes = !inQuotes;
            current += c;
        }
        else if (c == L',' && !inQuotes) {
            args.push_back(Trim(current));
            current.clear();
        }
        else {
            current += c;
        }
    }
    if (!Trim(current).empty()) {
        args.push_back(Trim(current));
    }
    return args;
}

static std::wstring ResolveValue(const std::wstring& raw, const std::map<std::wstring, std::wstring>& strVars, const std::map<std::wstring, int>& intVars) {
    std::wstring val = Trim(raw);
    if (val.size() >= 2 && val.front() == L'"' && val.back() == L'"') {
        std::wstring inner = val.substr(1, val.size() - 2);
        std::wstring out;
        for (size_t i = 0; i < inner.size(); ++i) {
            if (inner[i] == L'\\' && i + 1 < inner.size()) {
                if (inner[i + 1] == L'n') { out += L"\r\n"; i++; continue; }
                if (inner[i + 1] == L'\\') { out += L'\\'; i++; continue; }
            }
            out += inner[i];
        }
        return out;
    }
    auto itStr = strVars.find(val);
    if (itStr != strVars.end()) return itStr->second;
    auto itInt = intVars.find(val);
    if (itInt != intVars.end()) return std::to_wstring(itInt->second);
    return val;
}

static int ResolveInt(const std::wstring& raw, const std::map<std::wstring, int>& intVars) {
    std::wstring val = Trim(raw);
    auto it = intVars.find(val);
    if (it != intVars.end()) return it->second;
    try { return std::stoi(val); }
    catch (...) { return 0; }
}

static void ExecuteRungoScript(const std::wstring& code) {
    std::wstringstream ss(code);
    std::wstring rawLine;
    std::vector<std::wstring> lines;
    while (std::getline(ss, rawLine)) {
        lines.push_back(Trim(rawLine));
    }

    std::map<std::wstring, std::wstring> strVars;
    std::map<std::wstring, int> intVars;

    struct LoopState {
        size_t startLine;
        int remaining;
    };
    std::vector<LoopState> loopStack;

    for (size_t i = 0; i < lines.size(); ++i) {
        std::wstring clean = lines[i];
        if (clean.empty() || clean.rfind(L"//", 0) == 0 || clean.rfind(L"#", 0) == 0) continue;

        size_t spacePos = clean.find_first_of(L" \t");
        std::wstring cmd = (spacePos == std::wstring::npos) ? clean : clean.substr(0, spacePos);
        std::wstring rest = (spacePos == std::wstring::npos) ? L"" : Trim(clean.substr(spacePos + 1));
        for (auto& c : cmd) c = towlower(c);

        if (cmd == L"var" || cmd == L"str" || cmd == L"string") {
            size_t eq = rest.find(L'=');
            if (eq != std::wstring::npos) {
                std::wstring name = Trim(rest.substr(0, eq));
                strVars[name] = ResolveValue(rest.substr(eq + 1), strVars, intVars);
            }
        }
        else if (cmd == L"int") {
            size_t eq = rest.find(L'=');
            if (eq != std::wstring::npos) {
                std::wstring name = Trim(rest.substr(0, eq));
                intVars[name] = ResolveInt(rest.substr(eq + 1), intVars);
            }
        }
        else if (cmd == L"msgbox") {
            auto args = SplitArgs(rest);
            std::wstring title = (args.size() >= 2) ? ResolveValue(args[0], strVars, intVars) : L"RungoApp";
            std::wstring msg = (args.size() >= 2) ? ResolveValue(args[1], strVars, intVars) : (args.size() == 1 ? ResolveValue(args[0], strVars, intVars) : L"");
            MessageBoxW(nullptr, msg.c_str(), title.c_str(), MB_OK | MB_ICONINFORMATION);
        }
        else if (cmd == L"warn") {
            auto args = SplitArgs(rest);
            std::wstring title = (args.size() >= 2) ? ResolveValue(args[0], strVars, intVars) : L"Warning";
            std::wstring msg = (args.size() >= 2) ? ResolveValue(args[1], strVars, intVars) : (args.size() == 1 ? ResolveValue(args[0], strVars, intVars) : L"");
            MessageBoxW(nullptr, msg.c_str(), title.c_str(), MB_OK | MB_ICONWARNING);
        }
        else if (cmd == L"error") {
            auto args = SplitArgs(rest);
            std::wstring title = (args.size() >= 2) ? ResolveValue(args[0], strVars, intVars) : L"Error";
            std::wstring msg = (args.size() >= 2) ? ResolveValue(args[1], strVars, intVars) : (args.size() == 1 ? ResolveValue(args[0], strVars, intVars) : L"");
            MessageBoxW(nullptr, msg.c_str(), title.c_str(), MB_OK | MB_ICONERROR);
        }
        else if (cmd == L"ask") {
            auto args = SplitArgs(rest);
            if (args.size() >= 3) {
                std::wstring varName = Trim(args[0]);
                std::wstring title = ResolveValue(args[1], strVars, intVars);
                std::wstring question = ResolveValue(args[2], strVars, intVars);
                int res = MessageBoxW(nullptr, question.c_str(), title.c_str(), MB_YESNO | MB_ICONQUESTION);
                strVars[varName] = (res == IDYES) ? L"YES" : L"NO";
            }
        }
        else if (cmd == L"open") {
            auto args = SplitArgs(rest);
            if (!args.empty()) {
                std::wstring target = ResolveValue(args[0], strVars, intVars);
                ShellExecuteW(nullptr, L"open", target.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            }
        }
        else if (cmd == L"writefile") {
            auto args = SplitArgs(rest);
            if (args.size() >= 2) {
                std::wstring path = ResolveValue(args[0], strVars, intVars);
                std::wstring content = ResolveValue(args[1], strVars, intVars);
                int sz = WideCharToMultiByte(CP_UTF8, 0, content.c_str(), -1, nullptr, 0, nullptr, nullptr);
                std::string utf8(sz, 0);
                WideCharToMultiByte(CP_UTF8, 0, content.c_str(), -1, &utf8[0], sz, nullptr, nullptr);
                std::ofstream f(path, std::ios::binary);
                if (f && sz > 0) f.write(utf8.c_str(), static_cast<std::streamsize>(sz) - 1);
            }
        }
        else if (cmd == L"appendfile") {
            auto args = SplitArgs(rest);
            if (args.size() >= 2) {
                std::wstring path = ResolveValue(args[0], strVars, intVars);
                std::wstring content = ResolveValue(args[1], strVars, intVars) + L"\r\n";
                int sz = WideCharToMultiByte(CP_UTF8, 0, content.c_str(), -1, nullptr, 0, nullptr, nullptr);
                std::string utf8(sz, 0);
                WideCharToMultiByte(CP_UTF8, 0, content.c_str(), -1, &utf8[0], sz, nullptr, nullptr);
                std::ofstream f(path, std::ios::binary | std::ios::app);
                if (f && sz > 0) f.write(utf8.c_str(), static_cast<std::streamsize>(sz) - 1);
            }
        }
        else if (cmd == L"mkdir") {
            auto args = SplitArgs(rest);
            if (!args.empty()) {
                std::wstring dir = ResolveValue(args[0], strVars, intVars);
                CreateDirectoryW(dir.c_str(), nullptr);
            }
        }
        else if (cmd == L"copyfile") {
            auto args = SplitArgs(rest);
            if (args.size() >= 2) {
                std::wstring src = ResolveValue(args[0], strVars, intVars);
                std::wstring dst = ResolveValue(args[1], strVars, intVars);
                CopyFileW(src.c_str(), dst.c_str(), FALSE);
            }
        }
        else if (cmd == L"deletefile") {
            auto args = SplitArgs(rest);
            if (!args.empty()) {
                std::wstring path = ResolveValue(args[0], strVars, intVars);
                DeleteFileW(path.c_str());
            }
        }
        else if (cmd == L"exec") {
            auto args = SplitArgs(rest);
            if (!args.empty()) {
                std::wstring sysCmd = L"cmd.exe /c " + ResolveValue(args[0], strVars, intVars);
                STARTUPINFOW si = { sizeof(si) };
                PROCESS_INFORMATION pi = { 0 };
                if (CreateProcessW(nullptr, &sysCmd[0], nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
                    WaitForSingleObject(pi.hProcess, INFINITE);
                    CloseHandle(pi.hProcess);
                    CloseHandle(pi.hThread);
                }
            }
        }
        else if (cmd == L"clipboard") {
            auto args = SplitArgs(rest);
            if (!args.empty()) {
                std::wstring text = ResolveValue(args[0], strVars, intVars);
                if (OpenClipboard(nullptr)) {
                    EmptyClipboard();
                    size_t bytes = (text.size() + 1) * sizeof(wchar_t);
                    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, bytes);
                    if (hMem) {
                        void* ptr = GlobalLock(hMem);
                        if (ptr) {
                            memcpy(ptr, text.c_str(), bytes);
                            GlobalUnlock(hMem);
                            SetClipboardData(CF_UNICODETEXT, hMem);
                        }
                    }
                    CloseClipboard();
                }
            }
        }
        else if (cmd == L"beep") {
            auto args = SplitArgs(rest);
            if (args.size() >= 2) {
                Beep(static_cast<DWORD>(ResolveInt(args[0], intVars)), static_cast<DWORD>(ResolveInt(args[1], intVars)));
            }
        }
        else if (cmd == L"sleep") {
            if (!rest.empty()) {
                Sleep(static_cast<DWORD>(ResolveInt(rest, intVars)));
            }
        }
        else if (cmd == L"repeat") {
            int count = ResolveInt(rest, intVars);
            if (count > 0) {
                loopStack.push_back({ i, count });
            }
            else {
                int depth = 1;
                while (i + 1 < lines.size() && depth > 0) {
                    i++;
                    std::wstring sub = lines[i];
                    if (sub.rfind(L"repeat", 0) == 0) depth++;
                    else if (sub == L"end") depth--;
                }
            }
        }
        else if (cmd == L"end") {
            if (!loopStack.empty()) {
                loopStack.back().remaining--;
                if (loopStack.back().remaining > 0) {
                    i = loopStack.back().startLine;
                }
                else {
                    loopStack.pop_back();
                }
            }
        }
        else if (cmd == L"exit") {
            break;
        }
    }
}

static bool TryRunEmbeddedPayload(std::wstring& outScript) {
    wchar_t selfPath[MAX_PATH] = { 0 };
    GetModuleFileNameW(nullptr, selfPath, MAX_PATH);

    std::ifstream file(selfPath, std::ios::binary | std::ios::ate);
    if (!file) return false;

    std::streamoff totalSize = static_cast<std::streamoff>(file.tellg());
    std::streamoff footerSize = static_cast<std::streamoff>(MAGIC_LEN + sizeof(uint64_t));
    if (totalSize < footerSize) return false;

    file.seekg(totalSize - static_cast<std::streamoff>(MAGIC_LEN), std::ios::beg);
    char magicBuf[MAGIC_LEN] = { 0 };
    file.read(magicBuf, static_cast<std::streamsize>(MAGIC_LEN));

    if (memcmp(magicBuf, PAYLOAD_MAGIC, MAGIC_LEN) != 0) return false;

    uint64_t scriptBytes = 0;
    file.seekg(totalSize - footerSize, std::ios::beg);
    file.read(reinterpret_cast<char*>(&scriptBytes), sizeof(uint64_t));

    if (scriptBytes == 0 || scriptBytes > 50ULL * 1024ULL * 1024ULL) return false;

    std::streamoff payloadOffset = totalSize - footerSize - static_cast<std::streamoff>(scriptBytes);
    if (payloadOffset < 0) return false;

    std::string utf8Script(static_cast<size_t>(scriptBytes), 0);
    file.seekg(payloadOffset, std::ios::beg);
    file.read(&utf8Script[0], static_cast<std::streamsize>(scriptBytes));

    int wlen = MultiByteToWideChar(CP_UTF8, 0, utf8Script.data(), static_cast<int>(utf8Script.size()), nullptr, 0);
    outScript.resize(wlen);
    MultiByteToWideChar(CP_UTF8, 0, utf8Script.data(), static_cast<int>(utf8Script.size()), &outScript[0], wlen);
    return true;
}

static void BuildStandaloneExecutable(HWND hwnd) {
    int len = GetWindowTextLengthW(hEdit);
    std::wstring scriptText(len + 1, 0);
    GetWindowTextW(hEdit, &scriptText[0], len + 1);
    scriptText.resize(len);

    if (Trim(scriptText).empty()) {
        MessageBoxW(hwnd, L"Escreva algum codigo RungoScript antes de gerar o executavel.", L"RungoPad", MB_OK | MB_ICONWARNING);
        return;
    }

    OPENFILENAMEW ofn = { 0 };
    wchar_t szExePath[MAX_PATH] = L"MeuPrograma.exe";
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFile = szExePath;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = L"Aplicativo Windows (*.exe)\0*.exe\0";
    ofn.lpstrDefExt = L"exe";
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT;

    if (!GetSaveFileNameW(&ofn)) return;

    wchar_t selfPath[MAX_PATH] = { 0 };
    GetModuleFileNameW(nullptr, selfPath, MAX_PATH);

    if (_wcsicmp(selfPath, szExePath) == 0) {
        MessageBoxW(hwnd, L"Escolha um nome diferente do proprio RungoPad.exe.", L"RungoPad", MB_OK | MB_ICONERROR);
        return;
    }

    std::ifstream src(selfPath, std::ios::binary | std::ios::ate);
    if (!src) return;
    std::streamoff baseSize = static_cast<std::streamoff>(src.tellg());
    std::streamoff footerSize = static_cast<std::streamoff>(MAGIC_LEN + sizeof(uint64_t));

    if (baseSize > footerSize) {
        src.seekg(baseSize - static_cast<std::streamoff>(MAGIC_LEN), std::ios::beg);
        char magicCheck[MAGIC_LEN] = { 0 };
        src.read(magicCheck, static_cast<std::streamsize>(MAGIC_LEN));
        if (memcmp(magicCheck, PAYLOAD_MAGIC, MAGIC_LEN) == 0) {
            uint64_t oldLen = 0;
            src.seekg(baseSize - footerSize, std::ios::beg);
            src.read(reinterpret_cast<char*>(&oldLen), sizeof(uint64_t));
            baseSize -= footerSize + static_cast<std::streamoff>(oldLen);
        }
    }

    src.seekg(0, std::ios::beg);
    std::vector<char> exeBuffer(static_cast<size_t>(baseSize));
    src.read(exeBuffer.data(), static_cast<std::streamsize>(baseSize));
    src.close();

    int utf8Len = WideCharToMultiByte(CP_UTF8, 0, scriptText.c_str(), static_cast<int>(scriptText.size()), nullptr, 0, nullptr, nullptr);
    std::string utf8Payload(utf8Len, 0);
    WideCharToMultiByte(CP_UTF8, 0, scriptText.c_str(), static_cast<int>(scriptText.size()), &utf8Payload[0], utf8Len, nullptr, nullptr);

    uint64_t payloadSize = static_cast<uint64_t>(utf8Payload.size());

    std::ofstream dst(szExePath, std::ios::binary);
    if (!dst) {
        MessageBoxW(hwnd, L"Nao foi possivel criar o arquivo .exe.", L"RungoPad", MB_OK | MB_ICONERROR);
        return;
    }

    dst.write(exeBuffer.data(), static_cast<std::streamsize>(exeBuffer.size()));
    dst.write(utf8Payload.data(), static_cast<std::streamsize>(utf8Payload.size()));
    dst.write(reinterpret_cast<const char*>(&payloadSize), sizeof(uint64_t));
    dst.write(PAYLOAD_MAGIC, static_cast<std::streamsize>(MAGIC_LEN));
    dst.close();

    SendMessageW(hStatusBar, SB_SETTEXTW, 0, (LPARAM)L"Executavel Standalone gerado com sucesso!");
    int runNow = MessageBoxW(hwnd, L"Executavel gerado com sucesso!\nEle funciona em qualquer computador sem precisar de Visual Studio.\n\nDeseja executar o programa agora?", L"RungoPad", MB_YESNO | MB_ICONINFORMATION);
    if (runNow == IDYES) {
        ShellExecuteW(hwnd, L"open", szExePath, nullptr, nullptr, SW_SHOWNORMAL);
    }
}

static void UpdateWindowTitle(HWND hwnd) {
    std::wstring title = (currentFilePath.empty() ? L"Sem Titulo" : currentFilePath);
    if (isModified) title = L"*" + title;
    title += L" - RungoPad";
    SetWindowTextW(hwnd, title.c_str());
}

static void UpdateStatusBar(HWND hwndStatus, const std::wstring& customMessage = L"") {
    if (!hEdit || !hwndStatus) return;
    int len = GetWindowTextLengthW(hEdit);
    DWORD selStart = 0;
    SendMessageW(hEdit, EM_GETSEL, (WPARAM)&selStart, 0);
    int lineIndex = static_cast<int>(SendMessageW(hEdit, EM_LINEFROMCHAR, selStart, 0));
    int lineStart = static_cast<int>(SendMessageW(hEdit, EM_LINEINDEX, lineIndex, 0));
    int colIndex = static_cast<int>(selStart) - lineStart;

    std::wstring posInfo = L"Ln " + std::to_wstring(lineIndex + 1) + L", Col " + std::to_wstring(colIndex + 1) + L" | Caracteres: " + std::to_wstring(len);
    std::wstring statusText = (!customMessage.empty() ? customMessage : L"Pronto") + L"  |  " + posInfo;
    SendMessageW(hwndStatus, SB_SETTEXTW, 0, (LPARAM)statusText.c_str());
}

static bool SaveFile(HWND hwnd) {
    if (currentFilePath.empty()) {
        OPENFILENAMEW ofn = { 0 };
        wchar_t szFile[260] = { 0 };
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = hwnd;
        ofn.lpstrFile = szFile;
        ofn.nMaxFile = sizeof(szFile) / sizeof(wchar_t);
        ofn.lpstrFilter = L"RungoScript (*.rungo)\0*.rungo\0Documento de Texto (*.txt)\0*.txt\0Todos os Arquivos (*.*)\0*.*\0";
        ofn.nFilterIndex = 1;
        ofn.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT;

        if (GetSaveFileNameW(&ofn) == TRUE) currentFilePath = szFile;
        else return false;
    }

    int length = GetWindowTextLengthW(hEdit);
    if (length >= 0) {
        std::vector<wchar_t> buffer(length + 1);
        GetWindowTextW(hEdit, buffer.data(), length + 1);
        int size_needed = WideCharToMultiByte(CP_UTF8, 0, buffer.data(), -1, nullptr, 0, nullptr, nullptr);
        std::string strTo(size_needed, 0);
        WideCharToMultiByte(CP_UTF8, 0, buffer.data(), -1, strTo.data(), size_needed, nullptr, nullptr);

        std::ofstream file(currentFilePath, std::ios::binary);
        file.write(strTo.c_str(), static_cast<std::streamsize>(size_needed) - 1);
        file.close();

        isModified = false;
        UpdateWindowTitle(hwnd);
        UpdateStatusBar(hStatusBar, L"Salvo");
        return true;
    }
    return false;
}

static bool CheckSaveBeforeAction(HWND hwnd) {
    if (!isModified) return true;
    int result = MessageBoxW(hwnd, L"O arquivo foi alterado.\nDeseja salvar as alteracoes?", L"RungoPad", MB_YESNOCANCEL | MB_ICONWARNING);
    if (result == IDYES) return SaveFile(hwnd);
    if (result == IDCANCEL) return false;
    return true;
}

static void OpenSpecificFile(HWND hwnd, const std::wstring& filePath) {
    std::ifstream file(filePath, std::ios::binary);
    if (file) {
        std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        int safeSize = static_cast<int>(content.size());
        int size_needed = MultiByteToWideChar(CP_UTF8, 0, content.data(), safeSize, nullptr, 0);
        std::wstring wstrTo(size_needed, 0);
        MultiByteToWideChar(CP_UTF8, 0, content.data(), safeSize, wstrTo.data(), size_needed);

        SetWindowTextW(hEdit, wstrTo.c_str());
        currentFilePath = filePath;
        isModified = false;
        UpdateWindowTitle(hwnd);
        UpdateStatusBar(hStatusBar, L"Arquivo aberto");
    }
}

static void OpenFile(HWND hwnd) {
    if (!CheckSaveBeforeAction(hwnd)) return;
    OPENFILENAMEW ofn = { 0 };
    wchar_t szFile[260] = { 0 };
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile) / sizeof(wchar_t);
    ofn.lpstrFilter = L"RungoScript (*.rungo)\0*.rungo\0Documentos (*.txt)\0*.txt\0Todos os Arquivos (*.*)\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;
    if (GetOpenFileNameW(&ofn) == TRUE) OpenSpecificFile(hwnd, szFile);
}

static LRESULT CALLBACK DictWndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    static HWND hList = nullptr;
    static HWND hDesc = nullptr;
    static HWND hBtnInsert = nullptr;

    switch (uMsg) {
    case WM_CREATE: {
        HFONT hUiFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);

        hList = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", nullptr,
            WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY,
            12, 12, 180, 320, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_DICT_LIST)), GetModuleHandle(nullptr), nullptr);
        SendMessageW(hList, WM_SETFONT, (WPARAM)hUiFont, TRUE);

        for (const auto& entry : RUNGO_DICTIONARY) {
            SendMessageW(hList, LB_ADDSTRING, 0, (LPARAM)entry.command.c_str());
        }

        hDesc = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"Selecione um comando na lista ao lado para ver a sintaxe e um exemplo pratico.",
            WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_READONLY,
            204, 12, 360, 275, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_DICT_DESC)), GetModuleHandle(nullptr), nullptr);
        SendMessageW(hDesc, WM_SETFONT, (WPARAM)hUiFont, TRUE);

        hBtnInsert = CreateWindowExW(0, L"BUTTON", L"Inserir Exemplo no Editor",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            204, 298, 200, 34, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_DICT_INSERT)), GetModuleHandle(nullptr), nullptr);
        SendMessageW(hBtnInsert, WM_SETFONT, (WPARAM)hUiFont, TRUE);

        SendMessageW(hList, LB_SETCURSEL, 0, 0);
        SendMessageW(hwnd, WM_COMMAND, MAKEWPARAM(ID_DICT_LIST, LBN_SELCHANGE), (LPARAM)hList);
        break;
    }
    case WM_COMMAND: {
        if (LOWORD(wParam) == ID_DICT_LIST && HIWORD(wParam) == LBN_SELCHANGE) {
            int idx = (int)SendMessageW(hList, LB_GETCURSEL, 0, 0);
            if (idx >= 0 && idx < (int)RUNGO_DICTIONARY.size()) {
                const auto& e = RUNGO_DICTIONARY[idx];
                std::wstring info =
                    L"COMANDO: " + e.command + L"\r\n\r\n"
                    L"SINTAXE:\r\n" + e.syntax + L"\r\n\r\n"
                    L"DESCRICAO:\r\n" + e.description + L"\r\n\r\n"
                    L"EXEMPLO PRATICO:\r\n" + e.example;
                SetWindowTextW(hDesc, info.c_str());
            }
        }
        else if (LOWORD(wParam) == ID_DICT_INSERT) {
            int idx = (int)SendMessageW(hList, LB_GETCURSEL, 0, 0);
            if (idx >= 0 && idx < (int)RUNGO_DICTIONARY.size() && hEdit) {
                std::wstring snippet = RUNGO_DICTIONARY[idx].example + L"\r\n";
                SendMessageW(hEdit, EM_REPLACESEL, TRUE, (LPARAM)snippet.c_str());
                SetFocus(hEdit);
            }
        }
        break;
    }
    case WM_CLOSE:
        DestroyWindow(hwnd);
        break;
    default:
        return DefWindowProcW(hwnd, uMsg, wParam, lParam);
    }
    return 0;
}

static void OpenDictionaryWindow(HWND hwndOwner) {
    static bool registered = false;
    const wchar_t DICT_CLASS[] = L"RungoDictClass";
    if (!registered) {
        WNDCLASSEXW wc = { sizeof(wc) };
        wc.lpfnWndProc = DictWndProc;
        wc.hInstance = GetModuleHandle(nullptr);
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        wc.lpszClassName = DICT_CLASS;
        RegisterClassExW(&wc);
        registered = true;
    }

    HWND hDict = CreateWindowExW(WS_EX_TOOLWINDOW, DICT_CLASS, L"Dicionario de Comandos - RungoScript",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
        CW_USEDEFAULT, CW_USEDEFAULT, 592, 385,
        hwndOwner, nullptr, GetModuleHandle(nullptr), nullptr);
    ShowWindow(hDict, SW_SHOW);
}

static void OpenFindDialog(HWND hwnd) {
    if (hFindDlg) { SetFocus(hFindDlg); return; }
    ZeroMemory(&fr, sizeof(fr));
    fr.lStructSize = sizeof(fr);
    fr.hwndOwner = hwnd;
    fr.lpstrFindWhat = szFindWhat;
    fr.wFindWhatLen = sizeof(szFindWhat) / sizeof(wchar_t);
    fr.Flags = FR_DOWN;
    hFindDlg = FindTextW(&fr);
}

static void HandleFindNext(HWND hwnd, LPFINDREPLACEW lpfr) {
    if (lpfr->Flags & FR_DIALOGTERM) { hFindDlg = nullptr; return; }
    if (lpfr->Flags & FR_FINDNEXT) {
        int len = GetWindowTextLengthW(hEdit);
        if (len <= 0) return;
        std::wstring text(len + 1, 0);
        GetWindowTextW(hEdit, &text[0], len + 1);
        text.resize(len);

        std::wstring query = lpfr->lpstrFindWhat;
        if (query.empty()) return;

        DWORD selStart = 0, selEnd = 0;
        SendMessageW(hEdit, EM_GETSEL, (WPARAM)&selStart, (LPARAM)&selEnd);

        std::wstring searchText = text;
        std::wstring searchQuery = query;
        if (!(lpfr->Flags & FR_MATCHCASE)) {
            for (auto& c : searchText) c = towlower(c);
            for (auto& c : searchQuery) c = towlower(c);
        }

        size_t pos = searchText.find(searchQuery, selEnd);
        if (pos == std::wstring::npos) pos = searchText.find(searchQuery, 0);

        if (pos != std::wstring::npos) {
            SendMessageW(hEdit, EM_SETSEL, pos, pos + query.length());
            SendMessageW(hEdit, EM_SCROLLCARET, 0, 0);
            SetFocus(hEdit);
        }
        else {
            MessageBoxW(hwnd, L"Texto nao encontrado.", L"RungoPad", MB_OK | MB_ICONINFORMATION);
        }
    }
}

static void SelectEditorFont(HWND hwnd) {
    CHOOSEFONTW cf = { sizeof(cf) };
    cf.hwndOwner = hwnd;
    cf.lpLogFont = &currentLogFont;
    cf.Flags = CF_SCREENFONTS | CF_INITTOLOGFONTSTRUCT;

    if (ChooseFontW(&cf)) {
        HFONT hNewFont = CreateFontIndirectW(&currentLogFont);
        if (hNewFont) {
            if (hFont) DeleteObject(hFont);
            hFont = hNewFont;
            SendMessageW(hEdit, WM_SETFONT, (WPARAM)hFont, TRUE);
        }
    }
}

static LRESULT CALLBACK EditSubclassProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

static void ToggleWordWrap(HWND hwnd) {
    wordWrapEnabled = !wordWrapEnabled;
    int len = GetWindowTextLengthW(hEdit);
    std::wstring currentText(len + 1, 0);
    GetWindowTextW(hEdit, &currentText[0], len + 1);

    DWORD selStart = 0, selEnd = 0;
    SendMessageW(hEdit, EM_GETSEL, (WPARAM)&selStart, (LPARAM)&selEnd);
    DestroyWindow(hEdit);

    DWORD editStyle = WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_WANTRETURN | ES_AUTOVSCROLL;
    if (!wordWrapEnabled) editStyle |= WS_HSCROLL | ES_AUTOHSCROLL;

    hEdit = CreateWindowExW(0, L"EDIT", currentText.c_str(), editStyle,
        0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_EDIT)), GetModuleHandle(nullptr), nullptr);

    if (hEdit) {
        if (hFont) SendMessageW(hEdit, WM_SETFONT, (WPARAM)hFont, TRUE);
        origEditProc = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(hEdit, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(EditSubclassProc)));
        SendMessageW(hEdit, EM_SETSEL, selStart, selEnd);
        SetFocus(hEdit);
    }
    SendMessageW(hwnd, WM_SIZE, 0, 0);
}

static void OpenExeFolder(HWND hwnd) {
    if (currentFilePath.empty()) {
        ShellExecuteW(hwnd, L"open", L"explorer.exe", L".", nullptr, SW_SHOWNORMAL);
        return;
    }
    std::wstring param = L"/select,\"" + currentFilePath + L"\"";
    ShellExecuteW(hwnd, L"open", L"explorer.exe", param.c_str(), nullptr, SW_SHOWNORMAL);
}

static void InsertDateTime(HWND hwnd) {
    SYSTEMTIME st;
    GetLocalTime(&st);
    wchar_t buffer[64];
    swprintf_s(buffer, L"%02d:%02d %02d/%02d/%04d", st.wHour, st.wMinute, st.wDay, st.wMonth, st.wYear);
    SendMessageW(hEdit, EM_REPLACESEL, TRUE, (LPARAM)buffer);
    isModified = true;
    UpdateWindowTitle(hwnd);
    UpdateStatusBar(hStatusBar);
}

static void ShowAboutDialog(HWND hwnd) {
    MessageBoxW(hwnd,
        L"RungoPad\n\nProcessador de Texto, Dicionario e Gerador de Executaveis Standalone.\nFunciona em qualquer Windows sem dependencias externas.",
        L"Sobre o RungoPad",
        MB_OK | MB_ICONINFORMATION);
}

static LRESULT CALLBACK EditSubclassProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    if (uMsg == WM_KEYDOWN) {
        if (wParam == VK_TAB) {
            SendMessageW(hwnd, EM_REPLACESEL, TRUE, (LPARAM)L"    ");
            return 0;
        }
        if (wParam == VK_RETURN) {
            DWORD selStart = 0;
            SendMessageW(hwnd, EM_GETSEL, (WPARAM)&selStart, 0);
            int lineIndex = static_cast<int>(SendMessageW(hwnd, EM_LINEFROMCHAR, selStart, 0));
            int lineLen = static_cast<int>(SendMessageW(hwnd, EM_LINELENGTH, selStart, 0));

            if (lineLen > 0 && lineLen < 512) {
                wchar_t lineBuf[514] = { 0 };
                *(WORD*)lineBuf = 512;
                int copied = static_cast<int>(SendMessageW(hwnd, EM_GETLINE, lineIndex, (LPARAM)lineBuf));
                lineBuf[copied] = L'\0';

                std::wstring indent = L"\r\n";
                for (int i = 0; i < copied; ++i) {
                    if (lineBuf[i] == L' ') indent += L' ';
                    else if (lineBuf[i] == L'\t') indent += L"    ";
                    else break;
                }
                if (Trim(lineBuf).rfind(L"repeat", 0) == 0) {
                    indent += L"    ";
                }
                SendMessageW(hwnd, EM_REPLACESEL, TRUE, (LPARAM)indent.c_str());
                return 0;
            }
        }
    }
    LRESULT res = CallWindowProcW(origEditProc, hwnd, uMsg, wParam, lParam);
    if (uMsg == WM_KEYUP || uMsg == WM_LBUTTONUP) {
        UpdateStatusBar(hStatusBar);
    }
    return res;
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    if (uMsg == uFindReplaceMsg && uFindReplaceMsg != 0) {
        HandleFindNext(hwnd, reinterpret_cast<LPFINDREPLACEW>(lParam));
        return 0;
    }

    switch (uMsg) {
    case WM_CREATE: {
        uFindReplaceMsg = RegisterWindowMessageW(FINDMSGSTRINGW);

        hStatusBar = CreateWindowExW(0, STATUSCLASSNAMEW, nullptr, WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_STATUSBAR)), GetModuleHandle(nullptr), nullptr);
        if (hStatusBar) UpdateStatusBar(hStatusBar);

        currentLogFont.lfHeight = 16;
        currentLogFont.lfWeight = FW_NORMAL;
        currentLogFont.lfCharSet = DEFAULT_CHARSET;
        currentLogFont.lfOutPrecision = OUT_OUTLINE_PRECIS;
        currentLogFont.lfClipPrecision = CLIP_DEFAULT_PRECIS;
        currentLogFont.lfQuality = CLEARTYPE_QUALITY;
        currentLogFont.lfPitchAndFamily = FIXED_PITCH | FF_MODERN;
        wcscpy_s(currentLogFont.lfFaceName, L"Consolas");

        hFont = CreateFontIndirectW(&currentLogFont);

        DWORD editStyle = WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_WANTRETURN | ES_AUTOVSCROLL;
        hEdit = CreateWindowExW(0, L"EDIT", L"", editStyle,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_EDIT)), GetModuleHandle(nullptr), nullptr);

        if (hEdit) {
            if (hFont) SendMessageW(hEdit, WM_SETFONT, (WPARAM)hFont, TRUE);
            origEditProc = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(hEdit, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(EditSubclassProc)));
        }
        UpdateWindowTitle(hwnd);
        break;
    }

    case WM_SIZE: {
        RECT rcClient;
        GetClientRect(hwnd, &rcClient);
        int statusHeight = 0;
        if (statusBarVisible && hStatusBar) {
            ShowWindow(hStatusBar, SW_SHOW);
            SendMessageW(hStatusBar, WM_SIZE, 0, 0);
            RECT rcStatus;
            GetWindowRect(hStatusBar, &rcStatus);
            statusHeight = rcStatus.bottom - rcStatus.top;
        }
        else if (hStatusBar) {
            ShowWindow(hStatusBar, SW_HIDE);
        }
        if (hEdit) MoveWindow(hEdit, 0, 0, rcClient.right, rcClient.bottom - statusHeight, TRUE);
        break;
    }

    case WM_COMMAND: {
        if (HIWORD(wParam) == EN_CHANGE && LOWORD(wParam) == ID_EDIT) {
            isModified = true;
            UpdateWindowTitle(hwnd);
            UpdateStatusBar(hStatusBar);
        }

        switch (LOWORD(wParam)) {
        case IDM_FILE_NEW:
            if (CheckSaveBeforeAction(hwnd)) {
                SetWindowTextW(hEdit, L"");
                currentFilePath = L"";
                isModified = false;
                UpdateWindowTitle(hwnd);
                UpdateStatusBar(hStatusBar, L"Novo documento");
            }
            break;
        case IDM_FILE_OPEN: OpenFile(hwnd); break;
        case IDM_FILE_SAVE: SaveFile(hwnd); break;
        case IDM_FILE_SAVEAS: currentFilePath = L""; SaveFile(hwnd); break;
        case IDM_FILE_EXIT: if (CheckSaveBeforeAction(hwnd)) PostMessageW(hwnd, WM_CLOSE, 0, 0); break;
        case IDM_EDIT_UNDO: SendMessageW(hEdit, EM_UNDO, 0, 0); break;
        case IDM_EDIT_CUT: SendMessageW(hEdit, WM_CUT, 0, 0); break;
        case IDM_EDIT_COPY: SendMessageW(hEdit, WM_COPY, 0, 0); break;
        case IDM_EDIT_PASTE: SendMessageW(hEdit, WM_PASTE, 0, 0); break;
        case IDM_EDIT_FIND: OpenFindDialog(hwnd); break;
        case IDM_EDIT_SELECTALL: SendMessageW(hEdit, EM_SETSEL, 0, -1); break;
        case IDM_EDIT_DATETIME: InsertDateTime(hwnd); break;

        case IDM_BUILD_RUNGO_RUN: {
            int len = GetWindowTextLengthW(hEdit);
            std::wstring script(len + 1, 0);
            GetWindowTextW(hEdit, &script[0], len + 1);
            script.resize(len);
            UpdateStatusBar(hStatusBar, L"Executando script...");
            ExecuteRungoScript(script);
            UpdateStatusBar(hStatusBar, L"Execucao concluida");
            break;
        }
        case IDM_BUILD_RUNGO_EXE:
            BuildStandaloneExecutable(hwnd);
            break;
        case IDM_BUILD_OPEN_FOLDER:
            OpenExeFolder(hwnd);
            break;

        case IDM_FORMAT_WORDWRAP: ToggleWordWrap(hwnd); break;
        case IDM_FORMAT_FONT: SelectEditorFont(hwnd); break;
        case IDM_VIEW_STATUSBAR: statusBarVisible = !statusBarVisible; SendMessageW(hwnd, WM_SIZE, 0, 0); break;
        case IDM_HELP_DICT: OpenDictionaryWindow(hwnd); break;
        case IDM_HELP_ABOUT: ShowAboutDialog(hwnd); break;
        }
        break;
    }

    case WM_CLOSE:
        if (CheckSaveBeforeAction(hwnd)) DestroyWindow(hwnd);
        break;

    case WM_DESTROY:
        if (hFont) DeleteObject(hFont);
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProcW(hwnd, uMsg, wParam, lParam);
    }
    return 0;
}

#pragma warning(disable: 28251)
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    std::wstring embeddedScript;
    if (TryRunEmbeddedPayload(embeddedScript)) {
        ExecuteRungoScript(embeddedScript);
        return 0;
    }

    INITCOMMONCONTROLSEX iccex = { sizeof(iccex), ICC_BAR_CLASSES };
    InitCommonControlsEx(&iccex);

    const wchar_t CLASS_NAME[] = L"RungoPadClass";

    WNDCLASSEXW wc = { 0 };
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = CLASS_NAME;
    wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    wc.hIconSm = LoadIcon(nullptr, IDI_APPLICATION);

    HMENU hMenu = CreateMenu();
    HMENU hFileMenu = CreatePopupMenu();
    HMENU hEditMenu = CreatePopupMenu();
    HMENU hBuildMenu = CreatePopupMenu();
    HMENU hFormatMenu = CreatePopupMenu();
    HMENU hViewMenu = CreatePopupMenu();
    HMENU hHelpMenu = CreatePopupMenu();

    AppendMenuW(hFileMenu, MF_STRING, IDM_FILE_NEW, L"Novo\tCtrl+N");
    AppendMenuW(hFileMenu, MF_STRING, IDM_FILE_OPEN, L"Abrir...\tCtrl+O");
    AppendMenuW(hFileMenu, MF_STRING, IDM_FILE_SAVE, L"Salvar\tCtrl+S");
    AppendMenuW(hFileMenu, MF_STRING, IDM_FILE_SAVEAS, L"Salvar Como...");
    AppendMenuW(hFileMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hFileMenu, MF_STRING, IDM_FILE_EXIT, L"Sair");

    AppendMenuW(hEditMenu, MF_STRING, IDM_EDIT_UNDO, L"Desfazer\tCtrl+Z");
    AppendMenuW(hEditMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hEditMenu, MF_STRING, IDM_EDIT_CUT, L"Recortar\tCtrl+X");
    AppendMenuW(hEditMenu, MF_STRING, IDM_EDIT_COPY, L"Copiar\tCtrl+C");
    AppendMenuW(hEditMenu, MF_STRING, IDM_EDIT_PASTE, L"Colar\tCtrl+V");
    AppendMenuW(hEditMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hEditMenu, MF_STRING, IDM_EDIT_FIND, L"Localizar...\tCtrl+F");
    AppendMenuW(hEditMenu, MF_STRING, IDM_EDIT_SELECTALL, L"Selecionar Tudo\tCtrl+A");
    AppendMenuW(hEditMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hEditMenu, MF_STRING, IDM_EDIT_DATETIME, L"Inserir Data/Hora");

    AppendMenuW(hBuildMenu, MF_STRING, IDM_BUILD_RUNGO_RUN, L"Testar Programa Agora\tF5");
    AppendMenuW(hBuildMenu, MF_STRING, IDM_BUILD_RUNGO_EXE, L"Gerar Executavel (.exe)\tCtrl+B");
    AppendMenuW(hBuildMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hBuildMenu, MF_STRING, IDM_BUILD_OPEN_FOLDER, L"Abrir Pasta do Arquivo");

    AppendMenuW(hFormatMenu, MF_STRING, IDM_FORMAT_WORDWRAP, L"Quebra automatica de linha");
    AppendMenuW(hFormatMenu, MF_STRING, IDM_FORMAT_FONT, L"Fonte...");
    AppendMenuW(hViewMenu, MF_STRING, IDM_VIEW_STATUSBAR, L"Barra de status");
    AppendMenuW(hHelpMenu, MF_STRING, IDM_HELP_DICT, L"Dicionario de Comandos\tF1");
    AppendMenuW(hHelpMenu, MF_STRING, IDM_HELP_ABOUT, L"Sobre o RungoPad");

    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hFileMenu, L"Arquivo");
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hEditMenu, L"Editar");
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hBuildMenu, L"Executar");
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hFormatMenu, L"Formatar");
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hViewMenu, L"Exibir");
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hHelpMenu, L"Ajuda");

    RegisterClassExW(&wc);

    HWND hwnd = CreateWindowExW(
        0, CLASS_NAME, L"RungoPad", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 950, 680,
        nullptr, hMenu, hInstance, nullptr
    );

    if (hwnd == nullptr) return 0;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argv != nullptr && argc > 1) OpenSpecificFile(hwnd, argv[1]);
    if (argv != nullptr) LocalFree(argv);

    ACCEL accels[] = {
        { FCONTROL | FVIRTKEY, 'N', IDM_FILE_NEW },
        { FCONTROL | FVIRTKEY, 'O', IDM_FILE_OPEN },
        { FCONTROL | FVIRTKEY, 'S', IDM_FILE_SAVE },
        { FCONTROL | FVIRTKEY, 'F', IDM_EDIT_FIND },
        { FCONTROL | FVIRTKEY, 'B', IDM_BUILD_RUNGO_EXE },
        { FVIRTKEY, VK_F5, IDM_BUILD_RUNGO_RUN },
        { FVIRTKEY, VK_F1, IDM_HELP_DICT }
    };
    HACCEL hAccel = CreateAcceleratorTableW(accels, sizeof(accels) / sizeof(ACCEL));

    MSG msg = { 0 };
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        if (hFindDlg && IsDialogMessageW(hFindDlg, &msg)) continue;
        if (!TranslateAcceleratorW(hwnd, hAccel, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    DestroyAcceleratorTable(hAccel);
    return 0;
}