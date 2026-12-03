#ifndef UNICODE
#define UNICODE
#endif

#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <richedit.h>
#include <shellapi.h>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <cstdint>
#include <cwctype>
#include <cstring>
#include <algorithm>
#include <iterator>
#include <thread>
#include <utility>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

constexpr char PAYLOAD_MAGIC[] = "RUNGOPAD_EXEC_BUNDLE_2026";
constexpr size_t MAGIC_LEN = sizeof(PAYLOAD_MAGIC) - 1;

constexpr int ID_EDIT = 101;
constexpr int ID_STATUSBAR = 102;
constexpr int IDI_APP_ICON = 301;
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
constexpr int IDM_EDIT_REDO = 40025;
constexpr int IDM_EDIT_REPLACE = 40026;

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
static HMODULE hRichEditModule = nullptr;
static LOGFONTW currentLogFont = { 0 };
static WNDPROC origEditProc = nullptr;
static UINT uFindReplaceMsg = 0;

static FINDREPLACEW fr = { 0 };
static wchar_t szFindWhat[256] = { 0 };
static wchar_t szReplaceWith[256] = { 0 };

static bool isModified = false;
static bool wordWrapEnabled = true;
static bool statusBarVisible = true;
static std::wstring currentFilePath = L"";

static bool HasUnsavedChanges() {
    return isModified || (hEdit && SendMessageW(hEdit, EM_GETMODIFY, 0, 0) != 0);
}

static void SetDocumentModified(bool modified) {
    isModified = modified;
    if (hEdit) SendMessageW(hEdit, EM_SETMODIFY, modified ? TRUE : FALSE, 0);
}

enum class UiLanguage : int { Portuguese, English, Spanish, French, German, Italian, Dutch, Russian, Polish, Turkish, Arabic, Hindi, Japanese, Korean, ChineseSimplified, ChineseTraditional, Indonesian, Ukrainian };
static UiLanguage currentUiLanguage = UiLanguage::Portuguese;
static constexpr UINT ID_LANGUAGE_BASE = 40100;
static HMENU hMainMenu = nullptr, hFileMenu = nullptr, hEditMenu = nullptr, hBuildMenu = nullptr;
static HMENU hFormatMenu = nullptr, hViewMenu = nullptr, hHelpMenu = nullptr, hLanguageMenu = nullptr;

struct UiStrings {
    const wchar_t* name;
    const wchar_t* menus[6];
    const wchar_t* file[5];
    const wchar_t* edit[8];
    const wchar_t* run[3];
    const wchar_t* format[2];
    const wchar_t* view[2];
    const wchar_t* help[2];
    const wchar_t* dictionary[7];
    const wchar_t* messages[10];
    const wchar_t* about;
};

static const UiStrings UI_LANGUAGES[] = {
    { L"Português (Brasil)", {L"Arquivo",L"Editar",L"Executar",L"Formatar",L"Exibir",L"Ajuda"}, {L"Novo",L"Abrir...",L"Salvar",L"Salvar Como...",L"Sair"}, {L"Desfazer",L"Refazer",L"Recortar",L"Copiar",L"Colar",L"Localizar...",L"Selecionar Tudo",L"Inserir Data/Hora"}, {L"Executar arquivo atual",L"Gerar executavel (.exe)",L"Abrir pasta do arquivo"}, {L"Quebra automatica de linha",L"Fonte..."}, {L"Barra de status",L"Idioma"}, {L"Dicionario de comandos",L"Sobre o RungoPad"}, {L"Dicionario de Comandos - RungoScript",L"Selecione um comando para ver sintaxe e exemplo.",L"Inserir exemplo no editor",L"COMANDO",L"SINTAXE",L"DESCRICAO",L"EXEMPLO PRATICO"}, {L"O arquivo foi alterado. Deseja salvar as alteracoes?",L"Nao foi possivel salvar o arquivo.",L"Escreva um codigo RungoScript antes de gerar o executavel.",L"Texto nao encontrado.",L"Pronto",L"Salvo",L"Novo documento",L"Arquivo aberto",L"Executando...",L"Execucao concluida"}, L"Processador de texto e ambiente leve para RungoScript." },
    { L"English", {L"File",L"Edit",L"Run",L"Format",L"View",L"Help"}, {L"New",L"Open...",L"Save",L"Save As...",L"Exit"}, {L"Undo",L"Redo",L"Cut",L"Copy",L"Paste",L"Find...",L"Select All",L"Insert Date/Time"}, {L"Run current file",L"Build executable (.exe)",L"Open file folder"}, {L"Word wrap",L"Font..."}, {L"Status bar",L"Language"}, {L"Command dictionary",L"About RungoPad"}, {L"RungoScript Command Dictionary",L"Select a command to see its syntax and example.",L"Insert example in editor",L"COMMAND",L"SYNTAX",L"DESCRIPTION",L"PRACTICAL EXAMPLE"}, {L"The file has changed. Save your changes?",L"Could not save the file.",L"Write a RungoScript program before building an executable.",L"Text not found.",L"Ready",L"Saved",L"New document",L"File opened",L"Running...",L"Run finished"}, L"Lightweight text editor and RungoScript environment." },
    { L"Español", {L"Archivo",L"Editar",L"Ejecutar",L"Formato",L"Ver",L"Ayuda"}, {L"Nuevo",L"Abrir...",L"Guardar",L"Guardar como...",L"Salir"}, {L"Deshacer",L"Rehacer",L"Cortar",L"Copiar",L"Pegar",L"Buscar...",L"Seleccionar todo",L"Insertar fecha/hora"}, {L"Ejecutar archivo actual",L"Crear ejecutable (.exe)",L"Abrir carpeta del archivo"}, {L"Ajuste de linea",L"Fuente..."}, {L"Barra de estado",L"Idioma"}, {L"Diccionario de comandos",L"Acerca de RungoPad"}, {L"Diccionario de comandos RungoScript",L"Elija un comando para ver su sintaxis y ejemplo.",L"Insertar ejemplo",L"COMANDO",L"SINTAXIS",L"DESCRIPCION",L"EJEMPLO PRACTICO"}, {L"El archivo cambio. Desea guardar los cambios?",L"No se pudo guardar el archivo.",L"Escriba un programa RungoScript antes de crear el ejecutable.",L"Texto no encontrado.",L"Listo",L"Guardado",L"Documento nuevo",L"Archivo abierto",L"Ejecutando...",L"Ejecucion finalizada"}, L"Editor de texto ligero y entorno RungoScript." },
    { L"Français", {L"Fichier",L"Édition",L"Exécuter",L"Format",L"Affichage",L"Aide"}, {L"Nouveau",L"Ouvrir...",L"Enregistrer",L"Enregistrer sous...",L"Quitter"}, {L"Annuler",L"Rétablir",L"Couper",L"Copier",L"Coller",L"Rechercher...",L"Tout sélectionner",L"Insérer date/heure"}, {L"Exécuter le fichier",L"Créer un exécutable (.exe)",L"Ouvrir le dossier"}, {L"Retour à la ligne",L"Police..."}, {L"Barre d’état",L"Langue"}, {L"Dictionnaire de commandes",L"À propos de RungoPad"}, {L"Dictionnaire RungoScript",L"Choisissez une commande pour voir sa syntaxe et un exemple.",L"Insérer l’exemple",L"COMMANDE",L"SYNTAXE",L"DESCRIPTION",L"EXEMPLE PRATIQUE"}, {L"Le fichier a changé. Enregistrer les modifications ?",L"Impossible d’enregistrer le fichier.",L"Écrivez un script RungoScript avant de créer l’exécutable.",L"Texte introuvable.",L"Prêt",L"Enregistré",L"Nouveau document",L"Fichier ouvert",L"Exécution...",L"Exécution terminée"}, L"Éditeur de texte léger et environnement RungoScript." },
    { L"Deutsch", {L"Datei",L"Bearbeiten",L"Ausführen",L"Format",L"Ansicht",L"Hilfe"}, {L"Neu",L"Öffnen...",L"Speichern",L"Speichern unter...",L"Beenden"}, {L"Rückgängig",L"Wiederholen",L"Ausschneiden",L"Kopieren",L"Einfügen",L"Suchen...",L"Alles auswählen",L"Datum/Uhrzeit einfügen"}, {L"Aktuelle Datei ausführen",L"Programm erstellen (.exe)",L"Dateiordner öffnen"}, {L"Zeilenumbruch",L"Schriftart..."}, {L"Statusleiste",L"Sprache"}, {L"Befehlsverzeichnis",L"Über RungoPad"}, {L"RungoScript-Befehlsverzeichnis",L"Befehl auswählen, um Syntax und Beispiel zu sehen.",L"Beispiel einfügen",L"BEFEHL",L"SYNTAX",L"BESCHREIBUNG",L"PRAKTISCHES BEISPIEL"}, {L"Datei geändert. Änderungen speichern?",L"Datei konnte nicht gespeichert werden.",L"Schreiben Sie ein RungoScript, bevor Sie die EXE erstellen.",L"Text nicht gefunden.",L"Bereit",L"Gespeichert",L"Neues Dokument",L"Datei geöffnet",L"Wird ausgeführt...",L"Ausführung beendet"}, L"Leichter Texteditor und RungoScript-Umgebung." },
    { L"Italiano", {L"File",L"Modifica",L"Esegui",L"Formato",L"Visualizza",L"Aiuto"}, {L"Nuovo",L"Apri...",L"Salva",L"Salva con nome...",L"Esci"}, {L"Annulla",L"Ripeti",L"Taglia",L"Copia",L"Incolla",L"Trova...",L"Seleziona tutto",L"Inserisci data/ora"}, {L"Esegui file corrente",L"Crea eseguibile (.exe)",L"Apri cartella file"}, {L"A capo automatico",L"Carattere..."}, {L"Barra di stato",L"Lingua"}, {L"Dizionario comandi",L"Informazioni su RungoPad"}, {L"Dizionario comandi RungoScript",L"Seleziona un comando per vedere sintassi ed esempio.",L"Inserisci esempio",L"COMANDO",L"SINTASSI",L"DESCRIZIONE",L"ESEMPIO PRATICO"}, {L"Il file è stato modificato. Salvare le modifiche?",L"Impossibile salvare il file.",L"Scrivi uno script RungoScript prima di creare l’eseguibile.",L"Testo non trovato.",L"Pronto",L"Salvato",L"Nuovo documento",L"File aperto",L"Esecuzione...",L"Esecuzione completata"}, L"Editor di testo leggero e ambiente RungoScript." },
    { L"Nederlands", {L"Bestand",L"Bewerken",L"Uitvoeren",L"Opmaak",L"Beeld",L"Help"}, {L"Nieuw",L"Openen...",L"Opslaan",L"Opslaan als...",L"Afsluiten"}, {L"Ongedaan maken",L"Opnieuw",L"Knippen",L"Kopiëren",L"Plakken",L"Zoeken...",L"Alles selecteren",L"Datum/tijd invoegen"}, {L"Huidig bestand uitvoeren",L"Uitvoerbaar bestand maken (.exe)",L"Bestandsmap openen"}, {L"Regelterugloop",L"Lettertype..."}, {L"Statusbalk",L"Taal"}, {L"Opdrachtenwoordenboek",L"Over RungoPad"}, {L"RungoScript-opdrachten",L"Selecteer een opdracht voor syntaxis en voorbeeld.",L"Voorbeeld invoegen",L"OPDRACHT",L"SYNTAXIS",L"BESCHRIJVING",L"PRAKTISCH VOORBEELD"}, {L"Bestand gewijzigd. Wijzigingen opslaan?",L"Bestand kan niet worden opgeslagen.",L"Schrijf eerst een RungoScript-programma.",L"Tekst niet gevonden.",L"Gereed",L"Opgeslagen",L"Nieuw document",L"Bestand geopend",L"Bezig met uitvoeren...",L"Uitvoering voltooid"}, L"Lichte teksteditor en RungoScript-omgeving." },
    { L"Русский", {L"Файл",L"Правка",L"Запуск",L"Формат",L"Вид",L"Справка"}, {L"Создать",L"Открыть...",L"Сохранить",L"Сохранить как...",L"Выход"}, {L"Отменить",L"Повторить",L"Вырезать",L"Копировать",L"Вставить",L"Найти...",L"Выделить всё",L"Вставить дату/время"}, {L"Запустить файл",L"Создать EXE",L"Открыть папку файла"}, {L"Перенос строк",L"Шрифт..."}, {L"Строка состояния",L"Язык"}, {L"Справочник команд",L"О программе"}, {L"Справочник RungoScript",L"Выберите команду, чтобы увидеть синтаксис и пример.",L"Вставить пример",L"КОМАНДА",L"СИНТАКСИС",L"ОПИСАНИЕ",L"ПРИМЕР"}, {L"Файл изменён. Сохранить изменения?",L"Не удалось сохранить файл.",L"Введите код RungoScript перед созданием EXE.",L"Текст не найден.",L"Готово",L"Сохранено",L"Новый документ",L"Файл открыт",L"Выполнение...",L"Выполнение завершено"}, L"Лёгкий текстовый редактор и среда RungoScript." },
    { L"Polski", {L"Plik",L"Edycja",L"Uruchom",L"Format",L"Widok",L"Pomoc"}, {L"Nowy",L"Otwórz...",L"Zapisz",L"Zapisz jako...",L"Wyjdź"}, {L"Cofnij",L"Ponów",L"Wytnij",L"Kopiuj",L"Wklej",L"Znajdź...",L"Zaznacz wszystko",L"Wstaw datę/godzinę"}, {L"Uruchom bieżący plik",L"Utwórz plik EXE",L"Otwórz folder pliku"}, {L"Zawijaj wiersze",L"Czcionka..."}, {L"Pasek stanu",L"Język"}, {L"Słownik poleceń",L"O programie RungoPad"}, {L"Słownik RungoScript",L"Wybierz polecenie, aby zobaczyć składnię i przykład.",L"Wstaw przykład",L"POLECENIE",L"SKŁADNIA",L"OPIS",L"PRZYKŁAD"}, {L"Plik został zmieniony. Zapisać zmiany?",L"Nie można zapisać pliku.",L"Wpisz skrypt RungoScript przed utworzeniem EXE.",L"Nie znaleziono tekstu.",L"Gotowe",L"Zapisano",L"Nowy dokument",L"Plik otwarty",L"Uruchamianie...",L"Uruchamianie zakończone"}, L"Lekki edytor tekstu i środowisko RungoScript." },
    { L"Türkçe", {L"Dosya",L"Düzenle",L"Çalıştır",L"Biçim",L"Görünüm",L"Yardım"}, {L"Yeni",L"Aç...",L"Kaydet",L"Farklı kaydet...",L"Çıkış"}, {L"Geri al",L"Yinele",L"Kes",L"Kopyala",L"Yapıştır",L"Bul...",L"Tümünü seç",L"Tarih/saat ekle"}, {L"Geçerli dosyayı çalıştır",L"EXE oluştur",L"Dosya klasörünü aç"}, {L"Sözcük kaydırma",L"Yazı tipi..."}, {L"Durum çubuğu",L"Dil"}, {L"Komut sözlüğü",L"RungoPad hakkında"}, {L"RungoScript komut sözlüğü",L"Söz dizimi ve örnek için bir komut seçin.",L"Örneği ekle",L"KOMUT",L"SÖZDİZİMİ",L"AÇIKLAMA",L"ÖRNEK"}, {L"Dosya değişti. Değişiklikler kaydedilsin mi?",L"Dosya kaydedilemedi.",L"EXE oluşturmadan önce RungoScript kodu yazın.",L"Metin bulunamadı.",L"Hazır",L"Kaydedildi",L"Yeni belge",L"Dosya açıldı",L"Çalıştırılıyor...",L"Çalıştırma tamamlandı"}, L"Hafif metin düzenleyici ve RungoScript ortamı." },
    { L"العربية", {L"ملف",L"تحرير",L"تشغيل",L"تنسيق",L"عرض",L"مساعدة"}, {L"جديد",L"فتح...",L"حفظ",L"حفظ باسم...",L"خروج"}, {L"تراجع",L"إعادة",L"قص",L"نسخ",L"لصق",L"بحث...",L"تحديد الكل",L"إدراج التاريخ/الوقت"}, {L"تشغيل الملف الحالي",L"إنشاء ملف EXE",L"فتح مجلد الملف"}, {L"التفاف النص",L"الخط..."}, {L"شريط الحالة",L"اللغة"}, {L"قاموس الأوامر",L"حول RungoPad"}, {L"قاموس أوامر RungoScript",L"اختر أمرًا لعرض الصياغة والمثال.",L"إدراج المثال",L"الأمر",L"الصياغة",L"الوصف",L"مثال عملي"}, {L"تم تعديل الملف. هل تريد حفظ التغييرات؟",L"تعذر حفظ الملف.",L"اكتب برنامج RungoScript قبل إنشاء EXE.",L"لم يتم العثور على النص.",L"جاهز",L"تم الحفظ",L"مستند جديد",L"تم فتح الملف",L"جارٍ التشغيل...",L"اكتمل التشغيل"}, L"محرر نصوص خفيف وبيئة RungoScript." },
    { L"हिन्दी", {L"फ़ाइल",L"संपादन",L"चलाएँ",L"स्वरूप",L"दृश्य",L"मदद"}, {L"नया",L"खोलें...",L"सहेजें",L"इस रूप में सहेजें...",L"बाहर जाएँ"}, {L"पूर्ववत",L"फिर से करें",L"काटें",L"कॉपी",L"चिपकाएँ",L"खोजें...",L"सभी चुनें",L"तारीख/समय डालें"}, {L"वर्तमान फ़ाइल चलाएँ",L"EXE बनाएँ",L"फ़ाइल फ़ोल्डर खोलें"}, {L"लाइन लपेटें",L"फ़ॉन्ट..."}, {L"स्थिति पट्टी",L"भाषा"}, {L"कमांड शब्दकोश",L"RungoPad के बारे में"}, {L"RungoScript कमांड शब्दकोश",L"सिंटैक्स और उदाहरण देखने के लिए कमांड चुनें।",L"उदाहरण डालें",L"कमांड",L"सिंटैक्स",L"विवरण",L"व्यावहारिक उदाहरण"}, {L"फ़ाइल बदली गई है। क्या बदलाव सहेजें?",L"फ़ाइल सहेजी नहीं जा सकी।",L"EXE बनाने से पहले RungoScript कोड लिखें।",L"पाठ नहीं मिला।",L"तैयार",L"सहेजा गया",L"नया दस्तावेज़",L"फ़ाइल खुली",L"चल रहा है...",L"चलना पूरा हुआ"}, L"हल्का टेक्स्ट एडिटर और RungoScript वातावरण." },
    { L"日本語", {L"ファイル",L"編集",L"実行",L"書式",L"表示",L"ヘルプ"}, {L"新規",L"開く...",L"保存",L"名前を付けて保存...",L"終了"}, {L"元に戻す",L"やり直し",L"切り取り",L"コピー",L"貼り付け",L"検索...",L"すべて選択",L"日時を挿入"}, {L"現在のファイルを実行",L"EXEを作成",L"ファイルの場所を開く"}, {L"右端で折り返す",L"フォント..."}, {L"ステータスバー",L"言語"}, {L"コマンド辞書",L"RungoPadについて"}, {L"RungoScriptコマンド辞書",L"コマンドを選ぶと構文と例を表示します。",L"例を挿入",L"コマンド",L"構文",L"説明",L"使用例"}, {L"ファイルが変更されています。保存しますか？",L"ファイルを保存できませんでした。",L"EXEを作成する前にRungoScriptを書いてください。",L"テキストが見つかりません。",L"準備完了",L"保存しました",L"新しいドキュメント",L"ファイルを開きました",L"実行中...",L"実行完了"}, L"軽量テキストエディターとRungoScript環境。" },
    { L"한국어", {L"파일",L"편집",L"실행",L"서식",L"보기",L"도움말"}, {L"새로 만들기",L"열기...",L"저장",L"다른 이름으로 저장...",L"종료"}, {L"실행 취소",L"다시 실행",L"잘라내기",L"복사",L"붙여넣기",L"찾기...",L"모두 선택",L"날짜/시간 삽입"}, {L"현재 파일 실행",L"EXE 만들기",L"파일 폴더 열기"}, {L"자동 줄 바꿈",L"글꼴..."}, {L"상태 표시줄",L"언어"}, {L"명령 사전",L"RungoPad 정보"}, {L"RungoScript 명령 사전",L"명령을 선택하면 구문과 예제가 표시됩니다.",L"예제 삽입",L"명령",L"구문",L"설명",L"실용 예제"}, {L"파일이 변경되었습니다. 저장할까요?",L"파일을 저장할 수 없습니다.",L"EXE를 만들기 전에 RungoScript 코드를 작성하세요.",L"텍스트를 찾을 수 없습니다.",L"준비",L"저장됨",L"새 문서",L"파일 열림",L"실행 중...",L"실행 완료"}, L"가벼운 텍스트 편집기 및 RungoScript 환경." },
    { L"简体中文", {L"文件",L"编辑",L"运行",L"格式",L"查看",L"帮助"}, {L"新建",L"打开...",L"保存",L"另存为...",L"退出"}, {L"撤销",L"重做",L"剪切",L"复制",L"粘贴",L"查找...",L"全选",L"插入日期/时间"}, {L"运行当前文件",L"生成 EXE",L"打开文件夹"}, {L"自动换行",L"字体..."}, {L"状态栏",L"语言"}, {L"命令字典",L"关于 RungoPad"}, {L"RungoScript 命令字典",L"选择命令以查看语法和示例。",L"插入示例",L"命令",L"语法",L"说明",L"实用示例"}, {L"文件已更改。要保存更改吗？",L"无法保存文件。",L"生成 EXE 前请先编写 RungoScript。",L"未找到文本。",L"就绪",L"已保存",L"新文档",L"文件已打开",L"正在运行...",L"运行完成"}, L"轻量文本编辑器和 RungoScript 环境。" },
    { L"繁體中文", {L"檔案",L"編輯",L"執行",L"格式",L"檢視",L"說明"}, {L"新增",L"開啟...",L"儲存",L"另存新檔...",L"結束"}, {L"復原",L"重做",L"剪下",L"複製",L"貼上",L"尋找...",L"全選",L"插入日期/時間"}, {L"執行目前檔案",L"建立 EXE",L"開啟檔案資料夾"}, {L"自動換行",L"字型..."}, {L"狀態列",L"語言"}, {L"命令字典",L"關於 RungoPad"}, {L"RungoScript 命令字典",L"選取命令以檢視語法和範例。",L"插入範例",L"命令",L"語法",L"描述",L"實用範例"}, {L"檔案已變更。要儲存變更嗎？",L"無法儲存檔案。",L"建立 EXE 前請先撰寫 RungoScript。",L"找不到文字。",L"就緒",L"已儲存",L"新文件",L"檔案已開啟",L"正在執行...",L"執行完成"}, L"輕量文字編輯器與 RungoScript 環境。" },
    { L"Bahasa Indonesia", {L"Berkas",L"Edit",L"Jalankan",L"Format",L"Tampilan",L"Bantuan"}, {L"Baru",L"Buka...",L"Simpan",L"Simpan sebagai...",L"Keluar"}, {L"Urungkan",L"Ulangi",L"Potong",L"Salin",L"Tempel",L"Cari...",L"Pilih semua",L"Sisipkan tanggal/waktu"}, {L"Jalankan file saat ini",L"Buat EXE",L"Buka folder file"}, {L"Bungkus baris",L"Font..."}, {L"Bilah status",L"Bahasa"}, {L"Kamus perintah",L"Tentang RungoPad"}, {L"Kamus Perintah RungoScript",L"Pilih perintah untuk melihat sintaks dan contoh.",L"Sisipkan contoh",L"PERINTAH",L"SINTAKS",L"DESKRIPSI",L"CONTOH PRAKTIS"}, {L"File berubah. Simpan perubahan?",L"File tidak dapat disimpan.",L"Tulis kode RungoScript sebelum membuat EXE.",L"Teks tidak ditemukan.",L"Siap",L"Tersimpan",L"Dokumen baru",L"File dibuka",L"Menjalankan...",L"Selesai"}, L"Editor teks ringan dan lingkungan RungoScript." },
    { L"Українська", {L"Файл",L"Редагувати",L"Запуск",L"Формат",L"Вигляд",L"Довідка"}, {L"Створити",L"Відкрити...",L"Зберегти",L"Зберегти як...",L"Вийти"}, {L"Скасувати",L"Повторити",L"Вирізати",L"Копіювати",L"Вставити",L"Знайти...",L"Вибрати все",L"Вставити дату/час"}, {L"Запустити поточний файл",L"Створити EXE",L"Відкрити папку файлу"}, {L"Перенесення рядків",L"Шрифт..."}, {L"Рядок стану",L"Мова"}, {L"Словник команд",L"Про RungoPad"}, {L"Словник RungoScript",L"Виберіть команду, щоб побачити синтаксис і приклад.",L"Вставити приклад",L"КОМАНДА",L"СИНТАКСИС",L"ОПИС",L"ПРИКЛАД"}, {L"Файл змінено. Зберегти зміни?",L"Не вдалося зберегти файл.",L"Напишіть код RungoScript перед створенням EXE.",L"Текст не знайдено.",L"Готово",L"Збережено",L"Новий документ",L"Файл відкрито",L"Виконується...",L"Виконання завершено"}, L"Легкий текстовий редактор і середовище RungoScript." }
};

static const UiStrings& UI() { return UI_LANGUAGES[static_cast<int>(currentUiLanguage)]; }

static const wchar_t* REPLACE_MENU_LABELS[] = {
    L"Localizar e substituir...\tCtrl+H", L"Find and Replace...\tCtrl+H", L"Buscar y reemplazar...\tCtrl+H",
    L"Rechercher et remplacer...\tCtrl+H", L"Suchen und ersetzen...\tCtrl+H", L"Trova e sostituisci...\tCtrl+H",
    L"Zoeken en vervangen...\tCtrl+H", L"Найти и заменить...\tCtrl+H", L"Znajdź i zamień...\tCtrl+H",
    L"Bul ve Değiştir...\tCtrl+H", L"بحث واستبدال...\tCtrl+H", L"ढूँढ़ें और बदलें...\tCtrl+H",
    L"検索と置換...\tCtrl+H", L"찾기 및 바꾸기...\tCtrl+H", L"查找和替换...\tCtrl+H",
    L"尋找與取代...\tCtrl+H", L"Cari dan Ganti...\tCtrl+H", L"Знайти й замінити...\tCtrl+H"
};

static void ChangeMenuText(HMENU menu, UINT id, const wchar_t* text) {
    ModifyMenuW(menu, id, MF_BYCOMMAND | MF_STRING, id, text);
}

static void ApplyUiLanguage(HWND hwnd) {
    const UiStrings& ui = UI();
    ChangeMenuText(hFileMenu, IDM_FILE_NEW, ui.file[0]);
    ChangeMenuText(hFileMenu, IDM_FILE_OPEN, ui.file[1]);
    ChangeMenuText(hFileMenu, IDM_FILE_SAVE, ui.file[2]);
    ChangeMenuText(hFileMenu, IDM_FILE_SAVEAS, ui.file[3]);
    ChangeMenuText(hFileMenu, IDM_FILE_EXIT, ui.file[4]);
    ChangeMenuText(hEditMenu, IDM_EDIT_UNDO, ui.edit[0]);
    ChangeMenuText(hEditMenu, IDM_EDIT_REDO, ui.edit[1]);
    ChangeMenuText(hEditMenu, IDM_EDIT_CUT, ui.edit[2]);
    ChangeMenuText(hEditMenu, IDM_EDIT_COPY, ui.edit[3]);
    ChangeMenuText(hEditMenu, IDM_EDIT_PASTE, ui.edit[4]);
    ChangeMenuText(hEditMenu, IDM_EDIT_FIND, ui.edit[5]);
    ChangeMenuText(hEditMenu, IDM_EDIT_REPLACE, REPLACE_MENU_LABELS[static_cast<int>(currentUiLanguage)]);
    ChangeMenuText(hEditMenu, IDM_EDIT_SELECTALL, ui.edit[6]);
    ChangeMenuText(hEditMenu, IDM_EDIT_DATETIME, ui.edit[7]);
    ChangeMenuText(hBuildMenu, IDM_BUILD_RUNGO_RUN, ui.run[0]);
    ChangeMenuText(hBuildMenu, IDM_BUILD_RUNGO_EXE, ui.run[1]);
    ChangeMenuText(hBuildMenu, IDM_BUILD_OPEN_FOLDER, ui.run[2]);
    ChangeMenuText(hFormatMenu, IDM_FORMAT_WORDWRAP, ui.format[0]);
    ChangeMenuText(hFormatMenu, IDM_FORMAT_FONT, ui.format[1]);
    ChangeMenuText(hViewMenu, IDM_VIEW_STATUSBAR, ui.view[0]);
    ChangeMenuText(hHelpMenu, IDM_HELP_DICT, ui.help[0]);
    ChangeMenuText(hHelpMenu, IDM_HELP_ABOUT, ui.help[1]);

    for (UINT i = 0; i < 6; ++i) {
        MENUITEMINFOW item = { sizeof(item) };
        item.fMask = MIIM_STRING;
        item.dwTypeData = const_cast<LPWSTR>(ui.menus[i]);
        SetMenuItemInfoW(hMainMenu, i, TRUE, &item);
    }
    ModifyMenuW(hViewMenu, 0, MF_BYPOSITION | MF_POPUP | MF_STRING, reinterpret_cast<UINT_PTR>(hLanguageMenu), ui.view[1]);
    for (int i = 0; i < static_cast<int>(std::size(UI_LANGUAGES)); ++i) {
        CheckMenuItem(hLanguageMenu, ID_LANGUAGE_BASE + i, MF_BYCOMMAND | (i == static_cast<int>(currentUiLanguage) ? MF_CHECKED : MF_UNCHECKED));
    }
    if (hwnd) {
        SetMenu(hwnd, hMainMenu);
        DrawMenuBar(hwnd);
    }
}

struct DictEntry {
    std::wstring command;
    std::wstring syntax;
    std::wstring description;
    std::wstring example;
};

static const std::vector<DictEntry> RUNGO_DICTIONARY = {
    { L"var", L"var nome = \"valor\"", L"Declara uma variavel de texto (string) na memoria.", L"var saudacao = \"Ola Mundo!\"" },
    { L"str", L"str nome = \"valor\"", L"Alias de var para declarar uma variavel de texto.", L"str saudacao = \"Ola Mundo!\"" },
    { L"string", L"string nome = \"valor\"", L"Alias de var para declarar uma variavel de texto.", L"string saudacao = \"Ola Mundo!\"" },
    { L"int", L"int numero = 10", L"Declara uma variavel numerica inteira.", L"int vezes = 3" },
    { L"msgbox", L"msgbox \"Titulo\", \"Mensagem\"", L"Exibe uma janela nativa de informacao do Windows.", L"msgbox \"Aviso\", \"Operacao concluida com sucesso!\"" },
    { L"warn", L"warn \"Titulo\", \"Mensagem\"", L"Exibe uma janela de alerta com icone amarelo.", L"warn \"Atencao\", \"Verifique os dados antes de continuar.\"" },
    { L"error", L"error \"Titulo\", \"Mensagem\"", L"Exibe uma janela de erro critico com icone vermelho.", L"error \"Falha\", \"Nao foi possivel acessar o arquivo.\"" },
    { L"ask", L"ask varResposta, \"Titulo\", \"Pergunta\"", L"Faz uma pergunta Sim/Nao e guarda \"YES\" ou \"NO\" na variavel.", L"ask resp, \"Confirmar\", \"Deseja abrir a calculadora?\"" },
    { L"open", L"open \"programa_ou_link\"", L"Abre qualquer programa, arquivo, pasta ou site no Windows.", L"open \"calc.exe\"" },
    { L"writefile", L"writefile \"arquivo.txt\", \"texto\"", L"Cria um arquivo de texto e grava o conteudo nele.", L"writefile \"nota.txt\", \"Gerado pelo meu app Rungo!\"" },
    { L"readfile", L"readfile variavel, \"arquivo.txt\"", L"Le o conteudo de um arquivo UTF-8 para uma variavel de texto.", L"readfile conteudo, \"nota.txt\"\nmsgbox \"Arquivo\", conteudo" },
    { L"appendfile", L"appendfile \"arquivo.txt\", \"linha\"", L"Adiciona uma nova linha ao final de um arquivo existente.", L"appendfile \"log.txt\", \"Evento registrado.\"" },
    { L"mkdir", L"mkdir \"NomeDaPasta\"", L"Cria uma nova pasta no diretorio atual.", L"mkdir \"MeusArquivos\"" },
    { L"copyfile", L"copyfile \"origem.txt\", \"destino.txt\"", L"Copia um arquivo de um lugar para outro.", L"copyfile \"nota.txt\", \"MeusArquivos\\\\copia.txt\"" },
    { L"deletefile", L"deletefile \"arquivo.txt\"", L"Apaga um arquivo do disco.", L"deletefile \"temporario.txt\"" },
    { L"exec", L"exec \"comando_cmd\"", L"Executa um comando silencioso no sistema operacional.", L"exec \"echo Executado > status.txt\"" },
    { L"clipboard", L"clipboard \"texto\"", L"Copia um texto diretamente para a Area de Transferencia (Ctrl+C).", L"clipboard \"Texto copiado automaticamente!\"" },
    { L"beep", L"beep frequencia, duracao_ms", L"Emite um som nativo pelo alto-falante do sistema.", L"beep 850, 250" },
    { L"sleep", L"sleep milissegundos", L"Pausa a execucao do programa pelo tempo especificado.", L"sleep 1000" },
    { L"repeat", L"repeat N ... end", L"Repete um bloco de comandos N vezes.", L"repeat 3\r\n    beep 700, 150\r\n    sleep 200\r\nend" },
    { L"end", L"end", L"Fecha um bloco repeat.", L"repeat 3\\r\\n    beep 700, 150\\r\\nend" },
    { L"exit", L"exit 0", L"Encerra imediatamente a execucao do programa.", L"exit 0" }
};

static std::wstring Trim(const std::wstring& str) {
    size_t first = str.find_first_not_of(L" \t\r\n");
    if (first == std::wstring::npos) return L"";
    size_t last = str.find_last_not_of(L" \t\r\n");
    return str.substr(first, (last - first + 1));
}

enum class SyntaxLanguage { RungoScript, C, Cpp, CSharp, Java, Python, JavaScript, TypeScript, Html, Css, Json, Xml, Sql, Php, Ruby, Go, Rust, Swift, Kotlin, Lua, PowerShell, PlainText };

static SyntaxLanguage DetectSyntaxLanguage() {
    std::wstring path = currentFilePath;
    const size_t dot = path.find_last_of(L'.');
    const size_t slash = path.find_last_of(L"\\/");
    if (dot != std::wstring::npos && slash != std::wstring::npos && dot < slash) return SyntaxLanguage::RungoScript;
    std::wstring ext = dot == std::wstring::npos ? L"" : path.substr(dot);
    for (auto& ch : ext) ch = static_cast<wchar_t>(towlower(ch));
    if (ext.empty()) return SyntaxLanguage::RungoScript;
    if (ext == L".c") return SyntaxLanguage::C;
    if (ext == L".h" || ext == L".cc" || ext == L".cpp" || ext == L".cxx" || ext == L".hpp" || ext == L".hh") return SyntaxLanguage::Cpp;
    if (ext == L".cs") return SyntaxLanguage::CSharp;
    if (ext == L".java") return SyntaxLanguage::Java;
    if (ext == L".py") return SyntaxLanguage::Python;
    if (ext == L".js" || ext == L".jsx" || ext == L".mjs" || ext == L".cjs") return SyntaxLanguage::JavaScript;
    if (ext == L".ts" || ext == L".tsx") return SyntaxLanguage::TypeScript;
    if (ext == L".json") return SyntaxLanguage::Json;
    if (ext == L".html" || ext == L".htm" || ext == L".xhtml" || ext == L".svg") return SyntaxLanguage::Html;
    if (ext == L".xml") return SyntaxLanguage::Xml;
    if (ext == L".css" || ext == L".scss") return SyntaxLanguage::Css;
    if (ext == L".sql") return SyntaxLanguage::Sql;
    if (ext == L".php") return SyntaxLanguage::Php;
    if (ext == L".rb") return SyntaxLanguage::Ruby;
    if (ext == L".go") return SyntaxLanguage::Go;
    if (ext == L".rs") return SyntaxLanguage::Rust;
    if (ext == L".swift") return SyntaxLanguage::Swift;
    if (ext == L".kt" || ext == L".kts") return SyntaxLanguage::Kotlin;
    if (ext == L".lua") return SyntaxLanguage::Lua;
    if (ext == L".ps1" || ext == L".psm1") return SyntaxLanguage::PowerShell;
    if (ext == L".txt" || ext == L".log" || ext == L".md" || ext == L".markdown" || ext == L".csv" || ext == L".tsv") return SyntaxLanguage::PlainText;
    return SyntaxLanguage::RungoScript;
}

static const wchar_t* SyntaxLanguageName(SyntaxLanguage language) {
    switch (language) {
    case SyntaxLanguage::C: return L"C";
    case SyntaxLanguage::Cpp: return L"C++";
    case SyntaxLanguage::CSharp: return L"C#";
    case SyntaxLanguage::Java: return L"Java";
    case SyntaxLanguage::Python: return L"Python";
    case SyntaxLanguage::JavaScript: return L"JavaScript";
    case SyntaxLanguage::TypeScript: return L"TypeScript";
    case SyntaxLanguage::Json: return L"JSON";
    case SyntaxLanguage::Html: return L"HTML";
    case SyntaxLanguage::Xml: return L"XML";
    case SyntaxLanguage::Css: return L"CSS";
    case SyntaxLanguage::Sql: return L"SQL";
    case SyntaxLanguage::Php: return L"PHP";
    case SyntaxLanguage::Ruby: return L"Ruby";
    case SyntaxLanguage::Go: return L"Go";
    case SyntaxLanguage::Rust: return L"Rust";
    case SyntaxLanguage::Swift: return L"Swift";
    case SyntaxLanguage::Kotlin: return L"Kotlin";
    case SyntaxLanguage::Lua: return L"Lua";
    case SyntaxLanguage::PowerShell: return L"PowerShell";
    case SyntaxLanguage::PlainText: return L"Texto";
    default: return L"RungoScript";
    }
}

static bool IsLanguageKeyword(const std::wstring& token, SyntaxLanguage language) {
    if (language == SyntaxLanguage::RungoScript) {
        if (token == L"str" || token == L"string") return true;
        for (const auto& entry : RUNGO_DICTIONARY) {
            if (entry.command == token) return true;
        }
        return false;
    }
    const wchar_t* keywords = nullptr;
    switch (language) {
    case SyntaxLanguage::C:
    case SyntaxLanguage::Cpp:
        keywords = L" alignas auto bool break case char const continue default do double else enum extern false float for if inline int long register restrict return short signed sizeof static struct switch typedef union unsigned void volatile while _Bool _Complex _Imaginary ";
        break;
    case SyntaxLanguage::CSharp:
        keywords = L" abstract as base bool break byte case catch char checked class const continue decimal default delegate do double else enum event explicit extern false finally fixed float for foreach goto if implicit in int interface internal is lock long namespace new null object operator out override params private protected public readonly ref return sbyte sealed short sizeof stackalloc static string struct switch this throw true try typeof uint ulong unchecked unsafe ushort using virtual void volatile while async await var record init get set yield ";
        break;
    case SyntaxLanguage::Java:
        keywords = L" abstract assert boolean break byte case catch char class const continue default do double else enum exports extends final finally float for if implements import instanceof int interface long module native new non-sealed package permits private protected provides public record requires return sealed short static strictfp super switch synchronized this throw throws to transient transitive try uses var void volatile while with yield true false null ";
        break;
    case SyntaxLanguage::Python:
        keywords = L" and as assert async await break class continue def del elif else except false finally for from global if import in is lambda none nonlocal not or pass raise return true try while with yield ";
        break;
    case SyntaxLanguage::JavaScript:
    case SyntaxLanguage::TypeScript:
        keywords = L" async await break case catch class const continue debugger default delete do else export extends false finally for function if import in instanceof let new null return static super switch this throw true try typeof undefined var void while yield interface type enum implements private protected public readonly abstract declare namespace module keyof never unknown any number boolean string symbol ";
        break;
    case SyntaxLanguage::Json:
        keywords = L" false null true ";
        break;
    case SyntaxLanguage::Sql:
        keywords = L" add all alter and as asc between by case check column constraint create cross current_date current_time database default delete desc distinct drop else end exists foreign from full group having in index inner insert into is join key left like limit not null offset on or order outer primary references right select set table then top true union unique update values view when where with ";
        break;
    case SyntaxLanguage::Php:
        keywords = L" abstract and array as break callable case catch class clone const continue declare default die do echo else elseif empty enddeclare endfor endforeach endif endswitch endwhile eval exit extends false final finally fn for foreach function global if implements include include_once instanceof insteadof interface isset list match namespace new null or print private protected public readonly require require_once return static switch throw trait true try unset use var while xor yield ";
        break;
    case SyntaxLanguage::Ruby:
        keywords = L" alias and begin BEGIN break case class def defined do else elsif end END ensure false for if in module next nil not or redo rescue retry return self super then true undef unless until when while yield ";
        break;
    case SyntaxLanguage::Go:
        keywords = L" break case chan const continue default defer else fallthrough for func go goto if import interface map package range return select struct switch type var true false iota nil ";
        break;
    case SyntaxLanguage::Rust:
        keywords = L" as async await break const continue crate dyn else enum extern false fn for if impl in let loop match mod move mut pub ref return self static struct super trait true type unsafe use where while abstract become box do final macro override priv typeof unsized virtual yield ";
        break;
    case SyntaxLanguage::Swift:
        keywords = L" associatedtype break case catch class continue default defer do else enum extension fallthrough false for func guard if import in init inout internal let nil operator private protocol public repeat rethrows return self static struct subscript super switch throw throws true try typealias var where while async await actor some any ";
        break;
    case SyntaxLanguage::Kotlin:
        keywords = L" as break class continue do else false for fun if in interface is null object package return super this throw true try typealias typeof val var when while suspend data sealed companion inline infix operator override private protected public internal open abstract final enum annotation ";
        break;
    case SyntaxLanguage::Lua:
        keywords = L" and break do else elseif end false for function goto if in local nil not or repeat return then true until while ";
        break;
    case SyntaxLanguage::PowerShell:
        keywords = L" begin break catch class continue data define do dynamicparam else elseif end enum exit filter finally for foreach from function if in param process return switch throw trap try until using var while workflow ";
        break;
    default:
        return false;
    }
    const std::wstring haystack = std::wstring(L" ") + token + L" ";
    return std::wstring(keywords).find(haystack) != std::wstring::npos;
}

static void SetEditorRangeColor(LONG start, LONG end, COLORREF color, bool bold = false) {
    if (!hEdit || end <= start) return;
    CHARRANGE range = { start, end };
    SendMessageW(hEdit, EM_EXSETSEL, 0, reinterpret_cast<LPARAM>(&range));

    CHARFORMAT2W format = {};
    format.cbSize = sizeof(format);
    format.dwMask = CFM_COLOR | CFM_BOLD;
    format.dwEffects = bold ? CFE_BOLD : 0;
    format.crTextColor = color;
    SendMessageW(hEdit, EM_SETCHARFORMAT, SCF_SELECTION, reinterpret_cast<LPARAM>(&format));
}

static void HighlightRungoSyntax() {
    if (!hEdit || !hRichEditModule) return;
    const int length = GetWindowTextLengthW(hEdit);
    if (length <= 0) return;

    std::wstring text(static_cast<size_t>(length) + 1, L'\0');
    GetWindowTextW(hEdit, text.data(), length + 1);
    text.resize(length);

    CHARRANGE oldSelection = {};
    SendMessageW(hEdit, EM_EXGETSEL, 0, reinterpret_cast<LPARAM>(&oldSelection));
    POINT oldScroll = {};
    SendMessageW(hEdit, EM_GETSCROLLPOS, 0, reinterpret_cast<LPARAM>(&oldScroll));
    SendMessageW(hEdit, WM_SETREDRAW, FALSE, 0);

    const SyntaxLanguage language = DetectSyntaxLanguage();
    SetEditorRangeColor(0, length, RGB(35, 39, 46));

    if (language == SyntaxLanguage::PlainText) {
        SendMessageW(hEdit, EM_EXSETSEL, 0, reinterpret_cast<LPARAM>(&oldSelection));
        SendMessageW(hEdit, EM_SETSCROLLPOS, 0, reinterpret_cast<LPARAM>(&oldScroll));
        SendMessageW(hEdit, WM_SETREDRAW, TRUE, 0);
        InvalidateRect(hEdit, nullptr, FALSE);
        return;
    }

    size_t i = 0;
    bool insideHtmlTag = false;
    bool htmlTagName = false;
    while (i < text.size()) {
        const bool markupLanguage = language == SyntaxLanguage::Html || language == SyntaxLanguage::Xml;
        if (markupLanguage && i + 3 < text.size() && text.compare(i, 4, L"<!--") == 0) {
            const size_t start = i;
            const size_t close = text.find(L"-->", i + 4);
            i = close == std::wstring::npos ? text.size() : close + 3;
            SetEditorRangeColor(static_cast<LONG>(start), static_cast<LONG>(i), RGB(120, 128, 140));
            continue;
        }

        const bool slashComment = i + 1 < text.size() && text[i] == L'/' && text[i + 1] == L'/' &&
            (language == SyntaxLanguage::RungoScript || language == SyntaxLanguage::C || language == SyntaxLanguage::Cpp ||
             language == SyntaxLanguage::CSharp || language == SyntaxLanguage::Java || language == SyntaxLanguage::JavaScript ||
             language == SyntaxLanguage::TypeScript || language == SyntaxLanguage::Go || language == SyntaxLanguage::Rust ||
             language == SyntaxLanguage::Swift || language == SyntaxLanguage::Kotlin || language == SyntaxLanguage::Php);
        const bool hashComment = text[i] == L'#' &&
            (language == SyntaxLanguage::RungoScript || language == SyntaxLanguage::Python || language == SyntaxLanguage::Ruby ||
             language == SyntaxLanguage::PowerShell || language == SyntaxLanguage::Php);
        const bool dashComment = i + 1 < text.size() && text[i] == L'-' && text[i + 1] == L'-' &&
            (language == SyntaxLanguage::Sql || language == SyntaxLanguage::Lua);
        if (slashComment || hashComment || dashComment) {
            const size_t start = i;
            const size_t newline = text.find_first_of(L"\r\n", i);
            i = (newline == std::wstring::npos) ? text.size() : newline;
            SetEditorRangeColor(static_cast<LONG>(start), static_cast<LONG>(i), RGB(120, 128, 140));
            continue;
        }

        const bool blockComment = i + 1 < text.size() && text[i] == L'/' && text[i + 1] == L'*' &&
            (language == SyntaxLanguage::C || language == SyntaxLanguage::Cpp || language == SyntaxLanguage::CSharp ||
             language == SyntaxLanguage::Java || language == SyntaxLanguage::JavaScript || language == SyntaxLanguage::TypeScript ||
             language == SyntaxLanguage::Css || language == SyntaxLanguage::Sql || language == SyntaxLanguage::Php);
        if (blockComment) {
            const size_t start = i;
            const size_t close = text.find(L"*/", i + 2);
            i = close == std::wstring::npos ? text.size() : close + 2;
            SetEditorRangeColor(static_cast<LONG>(start), static_cast<LONG>(i), RGB(120, 128, 140));
            continue;
        }

        if ((language == SyntaxLanguage::C || language == SyntaxLanguage::Cpp || language == SyntaxLanguage::CSharp) && text[i] == L'#') {
            const size_t start = i;
            const size_t newline = text.find_first_of(L"\r\n", i);
            i = newline == std::wstring::npos ? text.size() : newline;
            SetEditorRangeColor(static_cast<LONG>(start), static_cast<LONG>(i), RGB(150, 70, 130), true);
            continue;
        }

        const bool quoteAllowed = text[i] == L'\"' ||
            (language != SyntaxLanguage::Json && language != SyntaxLanguage::RungoScript && text[i] == L'\'') ||
            ((language == SyntaxLanguage::JavaScript || language == SyntaxLanguage::TypeScript) && text[i] == L'`');
        if (quoteAllowed) {
            const wchar_t quote = text[i];
            const size_t start = i++;
            const bool triplePython = language == SyntaxLanguage::Python && i + 1 < text.size() && text[i] == quote && text[i + 1] == quote;
            if (triplePython) i += 2;
            while (i < text.size()) {
                if (text[i] == L'\\' && i + 1 < text.size()) { i += 2; continue; }
                if (triplePython && i + 2 < text.size() && text[i] == quote && text[i + 1] == quote && text[i + 2] == quote) { i += 3; break; }
                if (triplePython) { ++i; continue; }
                if (text[i++] == quote) break;
            }
            SetEditorRangeColor(static_cast<LONG>(start), static_cast<LONG>(i), RGB(35, 125, 72));
            continue;
        }

        if (markupLanguage && text[i] == L'<') {
            insideHtmlTag = true;
            htmlTagName = true;
            ++i;
            continue;
        }
        if (markupLanguage && text[i] == L'>') {
            insideHtmlTag = false;
            htmlTagName = false;
            ++i;
            continue;
        }

        const bool dollarIdentifiers = language == SyntaxLanguage::JavaScript || language == SyntaxLanguage::TypeScript ||
            language == SyntaxLanguage::Php || language == SyntaxLanguage::PowerShell;
        if (iswalpha(text[i]) || text[i] == L'_' || (dollarIdentifiers && text[i] == L'$')) {
            const size_t start = i++;
            while (i < text.size() && (iswalnum(text[i]) || text[i] == L'_' || (dollarIdentifiers && text[i] == L'$'))) ++i;
            std::wstring token = text.substr(start, i - start);
            for (auto& ch : token) ch = static_cast<wchar_t>(towlower(ch));
            if (markupLanguage && insideHtmlTag && htmlTagName) {
                SetEditorRangeColor(static_cast<LONG>(start), static_cast<LONG>(i), RGB(35, 84, 170), true);
                htmlTagName = false;
            }
            else if (IsLanguageKeyword(token, language)) {
                SetEditorRangeColor(static_cast<LONG>(start), static_cast<LONG>(i), RGB(35, 84, 170), true);
            }
            else {
                SetEditorRangeColor(static_cast<LONG>(start), static_cast<LONG>(i), RGB(128, 62, 150));
            }
            continue;
        }

        if (iswdigit(text[i])) {
            const size_t start = i++;
            while (i < text.size() && (iswdigit(text[i]) || text[i] == L'.')) ++i;
            SetEditorRangeColor(static_cast<LONG>(start), static_cast<LONG>(i), RGB(172, 93, 20));
            continue;
        }
        ++i;
    }

    SendMessageW(hEdit, EM_EXSETSEL, 0, reinterpret_cast<LPARAM>(&oldSelection));
    SendMessageW(hEdit, EM_SETSCROLLPOS, 0, reinterpret_cast<LPARAM>(&oldScroll));
    SendMessageW(hEdit, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(hEdit, nullptr, FALSE);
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
        else if (cmd == L"readfile") {
            auto args = SplitArgs(rest);
            if (args.size() >= 2) {
                const std::wstring variableName = Trim(args[0]);
                const std::wstring path = ResolveValue(args[1], strVars, intVars);
                std::ifstream input(path, std::ios::binary);
                if (input) {
                    std::string bytes((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
                    if (bytes.size() >= 3 && static_cast<unsigned char>(bytes[0]) == 0xEF &&
                        static_cast<unsigned char>(bytes[1]) == 0xBB && static_cast<unsigned char>(bytes[2]) == 0xBF) {
                        bytes.erase(0, 3);
                    }
                    int count = bytes.empty() ? 0 : MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                        bytes.data(), static_cast<int>(bytes.size()), nullptr, 0);
                    UINT codePage = CP_UTF8;
                    DWORD flags = MB_ERR_INVALID_CHARS;
                    if (!bytes.empty() && count == 0) {
                        codePage = CP_ACP;
                        flags = 0;
                        count = MultiByteToWideChar(codePage, flags, bytes.data(), static_cast<int>(bytes.size()), nullptr, 0);
                    }
                    std::wstring content(static_cast<size_t>(count), L'\0');
                    if (count > 0) MultiByteToWideChar(codePage, flags, bytes.data(), static_cast<int>(bytes.size()), content.data(), count);
                    strVars[variableName] = std::move(content);
                }
                else {
                    MessageBoxW(nullptr, L"Nao foi possivel ler o arquivo solicitado.", L"RungoScript", MB_OK | MB_ICONWARNING);
                }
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

static bool SaveFile(HWND hwnd, bool saveAs);
static void UpdateStatusBar(HWND hwndStatus, const std::wstring& customMessage);

static std::wstring FileExtension(const std::wstring& path) {
    const size_t slash = path.find_last_of(L"\\/");
    const size_t dot = path.find_last_of(L'.');
    if (dot == std::wstring::npos || (slash != std::wstring::npos && dot < slash)) return L"";
    std::wstring ext = path.substr(dot);
    for (auto& ch : ext) ch = static_cast<wchar_t>(towlower(ch));
    return ext;
}

static std::wstring FileDirectory(const std::wstring& path) {
    const size_t slash = path.find_last_of(L"\\/");
    return slash == std::wstring::npos ? L"." : path.substr(0, slash);
}

static std::wstring FileStem(const std::wstring& path) {
    const size_t slash = path.find_last_of(L"\\/");
    const size_t dot = path.find_last_of(L'.');
    const size_t start = slash == std::wstring::npos ? 0 : slash + 1;
    const size_t end = dot == std::wstring::npos || dot < start ? path.size() : dot;
    return path.substr(start, end - start);
}

static std::wstring QuoteArgument(const std::wstring& value) {
    std::wstring quoted = L"\"";
    for (wchar_t ch : value) {
        if (ch == L'\"') quoted += L'\\';
        quoted += ch;
    }
    quoted += L'\"';
    return quoted;
}

static bool LaunchTool(HWND hwnd, const std::wstring& tool, const std::wstring& arguments,
    const std::wstring& workingDirectory, const std::wstring& runAfter = L"") {
    std::wstring commandLine = QuoteArgument(tool);
    if (!arguments.empty()) commandLine += L" " + arguments;
    std::vector<wchar_t> mutableCommand(commandLine.begin(), commandLine.end());
    mutableCommand.push_back(L'\0');

    STARTUPINFOW startup = { sizeof(startup) };
    PROCESS_INFORMATION process = {};
    if (!CreateProcessW(tool.c_str(), mutableCommand.data(), nullptr, nullptr, FALSE, CREATE_NEW_CONSOLE,
        nullptr, workingDirectory.empty() ? nullptr : workingDirectory.c_str(), &startup, &process)) {
        std::wstring message = L"Required compiler or runtime was not found: " + tool +
            L"\nInstall it and add it to PATH, then try again.";
        MessageBoxW(hwnd, message.c_str(), L"RungoPad", MB_OK | MB_ICONWARNING);
        return false;
    }

    if (!runAfter.empty()) {
        const HANDLE processHandle = process.hProcess;
        const HANDLE threadHandle = process.hThread;
        std::thread([processHandle, threadHandle, runAfter, workingDirectory]() {
            WaitForSingleObject(processHandle, INFINITE);
            DWORD exitCode = 1;
            GetExitCodeProcess(processHandle, &exitCode);
            CloseHandle(processHandle);
            CloseHandle(threadHandle);
            if (exitCode == 0) {
                ShellExecuteW(nullptr, L"open", runAfter.c_str(), nullptr,
                    workingDirectory.empty() ? nullptr : workingDirectory.c_str(), SW_SHOWNORMAL);
            }
        }).detach();
    }
    else {
        CloseHandle(process.hProcess);
        CloseHandle(process.hThread);
    }
    return true;
}

static bool EnsureSavedSource(HWND hwnd) {
    if (currentFilePath.empty() || isModified) return SaveFile(hwnd, false);
    return true;
}

static void RunCurrentSource(HWND hwnd) {
    const std::wstring ext = FileExtension(currentFilePath);
    if (ext.empty() || ext == L".rungo") {
        const int length = GetWindowTextLengthW(hEdit);
        std::wstring script(static_cast<size_t>(length) + 1, L'\0');
        GetWindowTextW(hEdit, script.data(), length + 1);
        script.resize(length);
        UpdateStatusBar(hStatusBar, UI().messages[8]);
        ExecuteRungoScript(script);
        UpdateStatusBar(hStatusBar, UI().messages[9]);
        return;
    }
    if (ext == L".html" || ext == L".htm" || ext == L".xhtml" || ext == L".svg") {
        if (EnsureSavedSource(hwnd)) ShellExecuteW(hwnd, L"open", currentFilePath.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        return;
    }
    if (!EnsureSavedSource(hwnd)) return;

    const std::wstring source = QuoteArgument(currentFilePath);
    const std::wstring folder = FileDirectory(currentFilePath);
    if (ext == L".py") LaunchTool(hwnd, L"python.exe", source, folder);
    else if (ext == L".js" || ext == L".jsx" || ext == L".mjs" || ext == L".cjs") LaunchTool(hwnd, L"node.exe", source, folder);
    else if (ext == L".ts" || ext == L".tsx") LaunchTool(hwnd, L"ts-node.exe", source, folder);
    else if (ext == L".php") LaunchTool(hwnd, L"php.exe", source, folder);
    else if (ext == L".rb") LaunchTool(hwnd, L"ruby.exe", source, folder);
    else if (ext == L".go") LaunchTool(hwnd, L"go.exe", L"run " + source, folder);
    else if (ext == L".java") LaunchTool(hwnd, L"java.exe", source, folder);
    else if (ext == L".swift") LaunchTool(hwnd, L"swift.exe", source, folder);
    else if (ext == L".kt" || ext == L".kts") LaunchTool(hwnd, L"kotlin.exe", source, folder);
    else if (ext == L".lua") LaunchTool(hwnd, L"lua.exe", source, folder);
    else if (ext == L".ps1" || ext == L".psm1") LaunchTool(hwnd, L"powershell.exe", L"-NoProfile -File " + source, folder);
    else MessageBoxW(hwnd, L"This file type is supported for editing and syntax coloring, but it has no generic run action.", L"RungoPad", MB_OK | MB_ICONINFORMATION);
}

static void CompileCurrentSource(HWND hwnd) {
    const std::wstring ext = FileExtension(currentFilePath);
    if (ext.empty() || ext == L".rungo") { BuildStandaloneExecutable(hwnd); return; }
    if (!EnsureSavedSource(hwnd)) return;

    const std::wstring source = QuoteArgument(currentFilePath);
    const std::wstring folder = FileDirectory(currentFilePath);
    const std::wstring executable = folder + L"\\" + FileStem(currentFilePath) + L".exe";
    const std::wstring outExe = QuoteArgument(executable);

    if (ext == L".c") LaunchTool(hwnd, L"cl.exe", L"/nologo /TC /Fe:" + outExe + L" " + source, folder, executable);
    else if (ext == L".cpp" || ext == L".cc" || ext == L".cxx")
        LaunchTool(hwnd, L"cl.exe", L"/nologo /EHsc /std:c++17 /Fe:" + outExe + L" " + source, folder, executable);
    else if (ext == L".cs") LaunchTool(hwnd, L"csc.exe", L"/nologo /out:" + outExe + L" " + source, folder, executable);
    else if (ext == L".java") LaunchTool(hwnd, L"javac.exe", L"-d " + QuoteArgument(folder) + L" " + source, folder);
    else if (ext == L".ts" || ext == L".tsx") LaunchTool(hwnd, L"tsc.exe", L"--target ES2020 " + source, folder);
    else if (ext == L".go") LaunchTool(hwnd, L"go.exe", L"build -o " + outExe + L" " + source, folder, executable);
    else if (ext == L".rs") LaunchTool(hwnd, L"rustc.exe", source + L" -o " + outExe, folder, executable);
    else if (ext == L".swift") LaunchTool(hwnd, L"swiftc.exe", L"-o " + outExe + L" " + source, folder, executable);
    else if (ext == L".kt" || ext == L".kts") LaunchTool(hwnd, L"kotlinc.exe", source + L" -include-runtime -d " + QuoteArgument(folder + L"\\" + FileStem(currentFilePath) + L".jar"), folder);
    else MessageBoxW(hwnd, L"This language has no native generic compiler action here. Editing and syntax coloring are available; run its toolchain from the Run menu or terminal.", L"RungoPad", MB_OK | MB_ICONINFORMATION);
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

    const int lineCount = static_cast<int>(SendMessageW(hEdit, EM_GETLINECOUNT, 0, 0));
    std::wstring posInfo = std::wstring(SyntaxLanguageName(DetectSyntaxLanguage())) + L" | Ln " + std::to_wstring(lineIndex + 1) + L"/" + std::to_wstring(lineCount) +
        L", Col " + std::to_wstring(colIndex + 1) + L" | Caracteres: " + std::to_wstring(len);
    std::wstring statusText = (!customMessage.empty() ? customMessage : UI().messages[4]) + L"  |  " + posInfo;
    SendMessageW(hwndStatus, SB_SETTEXTW, 0, (LPARAM)statusText.c_str());
}

static bool SaveFile(HWND hwnd, bool saveAs = false) {
    std::wstring targetPath = saveAs ? L"" : currentFilePath;
    if (targetPath.empty()) {
        OPENFILENAMEW ofn = { 0 };
        wchar_t szFile[260] = { 0 };
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = hwnd;
        ofn.lpstrFile = szFile;
        ofn.nMaxFile = sizeof(szFile) / sizeof(wchar_t);
        ofn.lpstrFilter = L"RungoScript (*.rungo)\0*.rungo\0Documento de Texto (*.txt)\0*.txt\0Todos os Arquivos (*.*)\0*.*\0";
        ofn.nFilterIndex = 1;
        ofn.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT;

        if (GetSaveFileNameW(&ofn) == TRUE) targetPath = szFile;
        else return false;
    }

    int length = GetWindowTextLengthW(hEdit);
    if (length >= 0) {
        std::vector<wchar_t> buffer(length + 1);
        GetWindowTextW(hEdit, buffer.data(), length + 1);
        int size_needed = WideCharToMultiByte(CP_UTF8, 0, buffer.data(), -1, nullptr, 0, nullptr, nullptr);
        std::string strTo(size_needed, 0);
        WideCharToMultiByte(CP_UTF8, 0, buffer.data(), -1, strTo.data(), size_needed, nullptr, nullptr);

        std::ofstream file(targetPath, std::ios::binary);
        if (!file) {
            MessageBoxW(hwnd, UI().messages[1], L"RungoPad", MB_OK | MB_ICONERROR);
            return false;
        }
        file.write(strTo.c_str(), static_cast<std::streamsize>(size_needed) - 1);
        file.close();
        if (file.fail()) {
            MessageBoxW(hwnd, UI().messages[1], L"RungoPad", MB_OK | MB_ICONERROR);
            return false;
        }

        currentFilePath = targetPath;
        SetDocumentModified(false);
        UpdateWindowTitle(hwnd);
        HighlightRungoSyntax();
        UpdateStatusBar(hStatusBar, UI().messages[5]);
        return true;
    }
    return false;
}

static bool CheckSaveBeforeAction(HWND hwnd) {
    if (!HasUnsavedChanges()) return true;
    int result = MessageBoxW(hwnd, UI().messages[0], L"RungoPad", MB_YESNOCANCEL | MB_ICONWARNING);
    if (result == IDYES) return SaveFile(hwnd);
    if (result == IDCANCEL) return false;
    return true;
}

static void OpenSpecificFile(HWND hwnd, const std::wstring& filePath) {
    std::ifstream file(filePath, std::ios::binary);
    if (file) {
        std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        if (content.size() >= 3 && static_cast<unsigned char>(content[0]) == 0xEF &&
            static_cast<unsigned char>(content[1]) == 0xBB && static_cast<unsigned char>(content[2]) == 0xBF) {
            content.erase(0, 3);
        }
        int safeSize = static_cast<int>(content.size());
        int size_needed = safeSize == 0 ? 0 : MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, content.data(), safeSize, nullptr, 0);
        UINT codePage = CP_UTF8;
        DWORD flags = MB_ERR_INVALID_CHARS;
        if (safeSize > 0 && size_needed == 0) {
            codePage = CP_ACP;
            flags = 0;
            size_needed = MultiByteToWideChar(codePage, flags, content.data(), safeSize, nullptr, 0);
        }
        std::wstring wstrTo(size_needed, 0);
        if (size_needed > 0) MultiByteToWideChar(codePage, flags, content.data(), safeSize, wstrTo.data(), size_needed);

        SetWindowTextW(hEdit, wstrTo.c_str());
        currentFilePath = filePath;
        SetDocumentModified(false);
        UpdateWindowTitle(hwnd);
        UpdateStatusBar(hStatusBar, UI().messages[7]);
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

        hDesc = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", UI().dictionary[1],
            WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_READONLY,
            204, 12, 360, 275, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_DICT_DESC)), GetModuleHandle(nullptr), nullptr);
        SendMessageW(hDesc, WM_SETFONT, (WPARAM)hUiFont, TRUE);

        hBtnInsert = CreateWindowExW(0, L"BUTTON", UI().dictionary[2],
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
                std::wstring info = std::wstring(UI().dictionary[3]) + L": " + e.command + L"\r\n\r\n" +
                    UI().dictionary[4] + L":\r\n" + e.syntax + L"\r\n\r\n" +
                    UI().dictionary[5] + L":\r\n" + e.description + L"\r\n\r\n" +
                    UI().dictionary[6] + L":\r\n" + e.example;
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

    HWND hDict = CreateWindowExW(WS_EX_TOOLWINDOW, DICT_CLASS, UI().dictionary[0],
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

static void OpenReplaceDialog(HWND hwnd) {
    if (hFindDlg) { SetFocus(hFindDlg); return; }
    ZeroMemory(&fr, sizeof(fr));
    fr.lStructSize = sizeof(fr);
    fr.hwndOwner = hwnd;
    fr.lpstrFindWhat = szFindWhat;
    fr.wFindWhatLen = sizeof(szFindWhat) / sizeof(wchar_t);
    fr.lpstrReplaceWith = szReplaceWith;
    fr.wReplaceWithLen = sizeof(szReplaceWith) / sizeof(wchar_t);
    fr.Flags = FR_DOWN;
    hFindDlg = ReplaceTextW(&fr);
}

static void ReplaceAllText(HWND hwnd, LPFINDREPLACEW lpfr) {
    const std::wstring query = lpfr->lpstrFindWhat ? lpfr->lpstrFindWhat : L"";
    const std::wstring replacement = lpfr->lpstrReplaceWith ? lpfr->lpstrReplaceWith : L"";
    const int length = GetWindowTextLengthW(hEdit);
    if (query.empty() || length <= 0) return;

    std::wstring text(static_cast<size_t>(length) + 1, L'\0');
    GetWindowTextW(hEdit, text.data(), length + 1);
    text.resize(length);
    std::wstring searchable = text;
    std::wstring needle = query;
    if (!(lpfr->Flags & FR_MATCHCASE)) {
        for (auto& ch : searchable) ch = static_cast<wchar_t>(towlower(ch));
        for (auto& ch : needle) ch = static_cast<wchar_t>(towlower(ch));
    }

    std::vector<size_t> matches;
    size_t position = 0;
    while ((position = searchable.find(needle, position)) != std::wstring::npos) {
        matches.push_back(position);
        position += needle.size();
    }
    if (matches.empty()) {
        MessageBoxW(hwnd, UI().messages[3], L"RungoPad", MB_OK | MB_ICONINFORMATION);
        return;
    }

    for (auto it = matches.rbegin(); it != matches.rend(); ++it) {
        CHARRANGE range = { static_cast<LONG>(*it), static_cast<LONG>(*it + query.size()) };
        if (hRichEditModule) SendMessageW(hEdit, EM_EXSETSEL, 0, reinterpret_cast<LPARAM>(&range));
        else SendMessageW(hEdit, EM_SETSEL, range.cpMin, range.cpMax);
        SendMessageW(hEdit, EM_REPLACESEL, TRUE, reinterpret_cast<LPARAM>(replacement.c_str()));
    }
    UpdateWindowTitle(hwnd);
    UpdateStatusBar(hStatusBar);
    if (hRichEditModule) SetTimer(hwnd, 1, 140, nullptr);
}

static void HandleFindNext(HWND hwnd, LPFINDREPLACEW lpfr) {
    if (lpfr->Flags & FR_DIALOGTERM) { hFindDlg = nullptr; return; }
    if (lpfr->Flags & FR_REPLACEALL) {
        ReplaceAllText(hwnd, lpfr);
        return;
    }
    if (lpfr->Flags & FR_REPLACE) {
        const std::wstring query = lpfr->lpstrFindWhat ? lpfr->lpstrFindWhat : L"";
        const std::wstring replacement = lpfr->lpstrReplaceWith ? lpfr->lpstrReplaceWith : L"";
        DWORD start = 0, end = 0;
        SendMessageW(hEdit, EM_GETSEL, reinterpret_cast<WPARAM>(&start), reinterpret_cast<LPARAM>(&end));
        const int length = GetWindowTextLengthW(hEdit);
        std::wstring fullText(static_cast<size_t>(length) + 1, L'\0');
        GetWindowTextW(hEdit, fullText.data(), length + 1);
        fullText.resize(length);
        const std::wstring selected = end >= start && end <= static_cast<DWORD>(length)
            ? fullText.substr(start, end - start) : L"";
        std::wstring lhs = selected, rhs = query;
        if (!(lpfr->Flags & FR_MATCHCASE)) {
            for (auto& ch : lhs) ch = static_cast<wchar_t>(towlower(ch));
            for (auto& ch : rhs) ch = static_cast<wchar_t>(towlower(ch));
        }
        if (!query.empty() && lhs == rhs) {
            SendMessageW(hEdit, EM_REPLACESEL, TRUE, reinterpret_cast<LPARAM>(replacement.c_str()));
        }
        else {
            lpfr->Flags &= ~FR_REPLACE;
            lpfr->Flags |= FR_FINDNEXT;
        }
    }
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
            MessageBoxW(hwnd, UI().messages[3], L"RungoPad", MB_OK | MB_ICONINFORMATION);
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

    hEdit = CreateWindowExW(0, hRichEditModule ? MSFTEDIT_CLASS : L"EDIT", currentText.c_str(), editStyle,
        0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_EDIT)), GetModuleHandle(nullptr), nullptr);

    if (hEdit) {
        if (hRichEditModule) SendMessageW(hEdit, EM_EXLIMITTEXT, 0, 0x7FFFFFFE);
        if (hFont) SendMessageW(hEdit, WM_SETFONT, (WPARAM)hFont, TRUE);
        origEditProc = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(hEdit, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(EditSubclassProc)));
        SetDocumentModified(isModified);
        SendMessageW(hEdit, EM_SETSEL, selStart, selEnd);
        SetFocus(hEdit);
        HighlightRungoSyntax();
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
    SetDocumentModified(true);
    UpdateWindowTitle(hwnd);
    UpdateStatusBar(hStatusBar);
}

static void ShowAboutDialog(HWND hwnd) {
    MessageBoxW(hwnd,
        UI().about,
        UI().help[1],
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
        hEdit = CreateWindowExW(0, hRichEditModule ? MSFTEDIT_CLASS : L"EDIT", L"", editStyle,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_EDIT)), GetModuleHandle(nullptr), nullptr);

        if (hEdit) {
            if (hRichEditModule) SendMessageW(hEdit, EM_EXLIMITTEXT, 0, 0x7FFFFFFE);
            if (hFont) SendMessageW(hEdit, WM_SETFONT, (WPARAM)hFont, TRUE);
            origEditProc = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(hEdit, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(EditSubclassProc)));
            HighlightRungoSyntax();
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
        const UINT commandId = LOWORD(wParam);
        if (commandId >= ID_LANGUAGE_BASE && commandId < ID_LANGUAGE_BASE + std::size(UI_LANGUAGES)) {
            currentUiLanguage = static_cast<UiLanguage>(commandId - ID_LANGUAGE_BASE);
            ApplyUiLanguage(hwnd);
            UpdateStatusBar(hStatusBar);
            break;
        }
        if (HIWORD(wParam) == EN_CHANGE && LOWORD(wParam) == ID_EDIT) {
            SetDocumentModified(true);
            UpdateWindowTitle(hwnd);
            UpdateStatusBar(hStatusBar);
            if (hRichEditModule) SetTimer(hwnd, 1, 140, nullptr);
        }

        switch (LOWORD(wParam)) {
        case IDM_FILE_NEW:
            if (CheckSaveBeforeAction(hwnd)) {
                SetWindowTextW(hEdit, L"");
                currentFilePath = L"";
                SetDocumentModified(false);
                UpdateWindowTitle(hwnd);
                UpdateStatusBar(hStatusBar, L"Novo documento");
            }
            break;
        case IDM_FILE_OPEN: OpenFile(hwnd); break;
        case IDM_FILE_SAVE: SaveFile(hwnd); break;
        case IDM_FILE_SAVEAS: SaveFile(hwnd, true); break;
        case IDM_FILE_EXIT: PostMessageW(hwnd, WM_CLOSE, 0, 0); break;
        case IDM_EDIT_UNDO: SendMessageW(hEdit, EM_UNDO, 0, 0); break;
        case IDM_EDIT_REDO: SendMessageW(hEdit, EM_REDO, 0, 0); break;
        case IDM_EDIT_CUT: SendMessageW(hEdit, WM_CUT, 0, 0); break;
        case IDM_EDIT_COPY: SendMessageW(hEdit, WM_COPY, 0, 0); break;
        case IDM_EDIT_PASTE: SendMessageW(hEdit, WM_PASTE, 0, 0); break;
        case IDM_EDIT_FIND: OpenFindDialog(hwnd); break;
        case IDM_EDIT_REPLACE: OpenReplaceDialog(hwnd); break;
        case IDM_EDIT_SELECTALL: SendMessageW(hEdit, EM_SETSEL, 0, -1); break;
        case IDM_EDIT_DATETIME: InsertDateTime(hwnd); break;

        case IDM_BUILD_RUNGO_RUN:
            RunCurrentSource(hwnd);
            break;
        case IDM_BUILD_RUNGO_EXE:
            CompileCurrentSource(hwnd);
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

    case WM_TIMER:
        if (wParam == 1) {
            KillTimer(hwnd, 1);
            HighlightRungoSyntax();
            return 0;
        }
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

    hRichEditModule = LoadLibraryW(L"Msftedit.dll");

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
    wc.hIcon = LoadIconW(hInstance, MAKEINTRESOURCEW(IDI_APP_ICON));
    if (!wc.hIcon) wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    wc.hIconSm = wc.hIcon;

    hMainMenu = CreateMenu();
    hFileMenu = CreatePopupMenu();
    hEditMenu = CreatePopupMenu();
    hBuildMenu = CreatePopupMenu();
    hFormatMenu = CreatePopupMenu();
    hViewMenu = CreatePopupMenu();
    hHelpMenu = CreatePopupMenu();
    hLanguageMenu = CreatePopupMenu();
    for (UINT i = 0; i < std::size(UI_LANGUAGES); ++i) {
        AppendMenuW(hLanguageMenu, MF_STRING | (i == 0 ? MF_CHECKED : MF_UNCHECKED), ID_LANGUAGE_BASE + i, UI_LANGUAGES[i].name);
    }

    AppendMenuW(hFileMenu, MF_STRING, IDM_FILE_NEW, L"Novo\tCtrl+N");
    AppendMenuW(hFileMenu, MF_STRING, IDM_FILE_OPEN, L"Abrir...\tCtrl+O");
    AppendMenuW(hFileMenu, MF_STRING, IDM_FILE_SAVE, L"Salvar\tCtrl+S");
    AppendMenuW(hFileMenu, MF_STRING, IDM_FILE_SAVEAS, L"Salvar Como...");
    AppendMenuW(hFileMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hFileMenu, MF_STRING, IDM_FILE_EXIT, L"Sair");

    AppendMenuW(hEditMenu, MF_STRING, IDM_EDIT_UNDO, L"Desfazer\tCtrl+Z");
    AppendMenuW(hEditMenu, MF_STRING, IDM_EDIT_REDO, L"Refazer\tCtrl+Y");
    AppendMenuW(hEditMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hEditMenu, MF_STRING, IDM_EDIT_CUT, L"Recortar\tCtrl+X");
    AppendMenuW(hEditMenu, MF_STRING, IDM_EDIT_COPY, L"Copiar\tCtrl+C");
    AppendMenuW(hEditMenu, MF_STRING, IDM_EDIT_PASTE, L"Colar\tCtrl+V");
    AppendMenuW(hEditMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hEditMenu, MF_STRING, IDM_EDIT_FIND, L"Localizar...\tCtrl+F");
    AppendMenuW(hEditMenu, MF_STRING, IDM_EDIT_REPLACE, REPLACE_MENU_LABELS[0]);
    AppendMenuW(hEditMenu, MF_STRING, IDM_EDIT_SELECTALL, L"Selecionar Tudo\tCtrl+A");
    AppendMenuW(hEditMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hEditMenu, MF_STRING, IDM_EDIT_DATETIME, L"Inserir Data/Hora");

    AppendMenuW(hBuildMenu, MF_STRING, IDM_BUILD_RUNGO_RUN, L"Testar Programa Agora\tF5");
    AppendMenuW(hBuildMenu, MF_STRING, IDM_BUILD_RUNGO_EXE, L"Gerar Executavel (.exe)\tCtrl+B");
    AppendMenuW(hBuildMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hBuildMenu, MF_STRING, IDM_BUILD_OPEN_FOLDER, L"Abrir Pasta do Arquivo");

    AppendMenuW(hFormatMenu, MF_STRING, IDM_FORMAT_WORDWRAP, L"Quebra automatica de linha");
    AppendMenuW(hFormatMenu, MF_STRING, IDM_FORMAT_FONT, L"Fonte...");
    AppendMenuW(hViewMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(hLanguageMenu), L"Idioma");
    AppendMenuW(hViewMenu, MF_STRING, IDM_VIEW_STATUSBAR, L"Barra de status");
    AppendMenuW(hHelpMenu, MF_STRING, IDM_HELP_DICT, L"Dicionario de Comandos\tF1");
    AppendMenuW(hHelpMenu, MF_STRING, IDM_HELP_ABOUT, L"Sobre o RungoPad");

    AppendMenuW(hMainMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(hFileMenu), L"Arquivo");
    AppendMenuW(hMainMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(hEditMenu), L"Editar");
    AppendMenuW(hMainMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(hBuildMenu), L"Executar");
    AppendMenuW(hMainMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(hFormatMenu), L"Formatar");
    AppendMenuW(hMainMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(hViewMenu), L"Exibir");
    AppendMenuW(hMainMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(hHelpMenu), L"Ajuda");

    RegisterClassExW(&wc);

    HWND hwnd = CreateWindowExW(
        0, CLASS_NAME, L"RungoPad", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 950, 680,
        nullptr, hMainMenu, hInstance, nullptr
    );

    if (hwnd == nullptr) return 0;

    ApplyUiLanguage(hwnd);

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
        { FCONTROL | FVIRTKEY, 'H', IDM_EDIT_REPLACE },
        { FCONTROL | FVIRTKEY, 'Y', IDM_EDIT_REDO },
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
    if (hRichEditModule) FreeLibrary(hRichEditModule);
    return 0;
}
