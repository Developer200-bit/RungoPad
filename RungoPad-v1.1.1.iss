[Setup]
AppId={{7E8CCBD3-9542-42E7-A940-4C3471D0B111}
AppName=RungoPad
AppVersion=1.1.1
AppVerName=RungoPad 1.1.1
AppPublisher=Developer200-bit
DefaultDirName={localappdata}\Programs\RungoPad
DefaultGroupName=RungoPad
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
LicenseFile=lincese.md
SetupIconFile=RungoPad.ico
WizardImageFile=RungoPadWizard.bmp
WizardSmallImageFile=RungoPadWizardSmall.bmp
OutputDir=.
OutputBaseFilename=RungoPad-Setup-1.1.1
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=classic
ShowLanguageDialog=yes
UninstallDisplayName=RungoPad 1.1.1
UninstallDisplayIcon={app}\RungoPad-v1.1.1.exe
VersionInfoVersion=1.1.1.0
VersionInfoProductName=RungoPad
VersionInfoProductVersion=1.1.1

[Languages]
Name: "pt_BR"; MessagesFile: "Languages\BrazilianPortuguese.isl"
Name: "en"; MessagesFile: "Languages\Default.isl"
Name: "es"; MessagesFile: "Languages\Spanish.isl"
Name: "fr"; MessagesFile: "Languages\French.isl"
Name: "de"; MessagesFile: "Languages\German.isl"
Name: "it"; MessagesFile: "Languages\Italian.isl"
Name: "nl"; MessagesFile: "Languages\Dutch.isl"
Name: "ru"; MessagesFile: "Languages\Russian.isl"
Name: "pl"; MessagesFile: "Languages\Polish.isl"
Name: "tr"; MessagesFile: "Languages\Turkish.isl"
Name: "ar"; MessagesFile: "Languages\Arabic.isl"
Name: "hi"; MessagesFile: "Languages\Hindi.islu"
Name: "ja"; MessagesFile: "Languages\Japanese.isl"
Name: "ko"; MessagesFile: "Languages\Korean.isl"
Name: "zh_CN"; MessagesFile: "Languages\ChineseSimplified.isl"
Name: "zh_TW"; MessagesFile: "Languages\ChineseTraditional.isl"
Name: "id"; MessagesFile: "Languages\Indonesian.isl"
Name: "uk"; MessagesFile: "Languages\Ukrainian.isl"

[Messages]
pt_BR.BeveledLabel=RungoPad
en.BeveledLabel=RungoPad
es.BeveledLabel=RungoPad
fr.BeveledLabel=RungoPad
de.BeveledLabel=RungoPad
it.BeveledLabel=RungoPad
nl.BeveledLabel=RungoPad
ru.BeveledLabel=RungoPad
pl.BeveledLabel=RungoPad
tr.BeveledLabel=RungoPad
ar.BeveledLabel=RungoPad
hi.BeveledLabel=RungoPad
ja.BeveledLabel=RungoPad
ko.BeveledLabel=RungoPad
zh_CN.BeveledLabel=RungoPad
zh_TW.BeveledLabel=RungoPad
id.BeveledLabel=RungoPad
uk.BeveledLabel=RungoPad

[CustomMessages]
pt_BR.DesktopShortcut=Criar atalho na Área de Trabalho
en.DesktopShortcut=Create a desktop shortcut
es.DesktopShortcut=Crear un acceso directo en el escritorio
fr.DesktopShortcut=Créer un raccourci sur le Bureau
de.DesktopShortcut=Desktopverknüpfung erstellen
it.DesktopShortcut=Crea collegamento sul Desktop
nl.DesktopShortcut=Snelkoppeling op bureaublad maken
ru.DesktopShortcut=Создать ярлык на рабочем столе
pl.DesktopShortcut=Utwórz skrót na pulpicie
tr.DesktopShortcut=Masaüstü kısayolu oluştur
ar.DesktopShortcut=إنشاء اختصار على سطح المكتب
hi.DesktopShortcut=डेस्कटॉप शॉर्टकट बनाएँ
ja.DesktopShortcut=デスクトップにショートカットを作成
ko.DesktopShortcut=바탕 화면 바로 가기 만들기
zh_CN.DesktopShortcut=创建桌面快捷方式
zh_TW.DesktopShortcut=建立桌面捷徑
id.DesktopShortcut=Buat pintasan desktop
uk.DesktopShortcut=Створити ярлик на робочому столі

pt_BR.AdditionalTasks=Tarefas adicionais:
en.AdditionalTasks=Additional tasks:
es.AdditionalTasks=Tareas adicionales:
fr.AdditionalTasks=Tâches supplémentaires :
de.AdditionalTasks=Zusätzliche Aufgaben:
it.AdditionalTasks=Attività aggiuntive:
nl.AdditionalTasks=Extra taken:
ru.AdditionalTasks=Дополнительные задачи:
pl.AdditionalTasks=Dodatkowe zadania:
tr.AdditionalTasks=Ek görevler:
ar.AdditionalTasks=مهام إضافية:
hi.AdditionalTasks=अतिरिक्त कार्य:
ja.AdditionalTasks=追加タスク:
ko.AdditionalTasks=추가 작업:
zh_CN.AdditionalTasks=附加任务：
zh_TW.AdditionalTasks=其他工作：
id.AdditionalTasks=Tugas tambahan:
uk.AdditionalTasks=Додаткові завдання:

pt_BR.LaunchApp=Abrir o RungoPad
en.LaunchApp=Launch RungoPad
es.LaunchApp=Abrir RungoPad
fr.LaunchApp=Lancer RungoPad
de.LaunchApp=RungoPad starten
it.LaunchApp=Avvia RungoPad
nl.LaunchApp=RungoPad starten
ru.LaunchApp=Запустить RungoPad
pl.LaunchApp=Uruchom RungoPad
tr.LaunchApp=RungoPad'ı başlat
ar.LaunchApp=تشغيل RungoPad
hi.LaunchApp=RungoPad चलाएँ
ja.LaunchApp=RungoPad を起動
ko.LaunchApp=RungoPad 실행
zh_CN.LaunchApp=启动 RungoPad
zh_TW.LaunchApp=啟動 RungoPad
id.LaunchApp=Jalankan RungoPad
uk.LaunchApp=Запустити RungoPad

[Tasks]
Name: "desktopicon"; Description: "{cm:DesktopShortcut}"; GroupDescription: "{cm:AdditionalTasks}"; Flags: unchecked

[Files]
Source: "RungoPad-v1.1.1.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "README.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "lincese.md"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\RungoPad"; Filename: "{app}\RungoPad-v1.1.1.exe"; WorkingDir: "{app}"
Name: "{autodesktop}\RungoPad"; Filename: "{app}\RungoPad-v1.1.1.exe"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\RungoPad-v1.1.1.exe"; Description: "{cm:LaunchApp}"; Flags: postinstall nowait skipifsilent
