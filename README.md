# RungoPad

**RungoPad** is a lightweight, native Windows text editor, scripting environment, and standalone `.exe` builder built from scratch in **C++** using the **Win32 API**. Designed to combine the simplicity and classic native light-mode feel of a traditional text editor with scripting and automation features, it aims to replace everyday **Notepad** and **Notepad++** workflows without Electron or heavy external frameworks.

Currently at **v1.1**, RungoPad compiles to a tiny binary (**under 500 KB**) with static linking (`/MT`), instant startup, zero external runtime/DLL requirements, and no background processes left running after exit.

---

## Standard Notepad & Text Editor Features
RungoPad covers all the everyday basics expected from a classic Windows text editor:
* **File & Editing Basics:** Create, open, edit, and save text and `.rungo` script files with familiar Windows menus and keyboard shortcuts (`Ctrl+N`, `Ctrl+O`, `Ctrl+S`, `Ctrl+F` search).
* **Font Customization:** Change editor fonts to match your preference.
* **Live Status Bar:** Displays real-time line, column, and character count information.
* **Classic Native UI:** Built with pure Win32 controls in a clean, traditional light interface.

---

## What's New & Advanced Features (v1.1)
Beyond standard text editing, RungoPad includes dedicated tools for scripting, automation, and building executables:
* **Real-Time Syntax Highlighting (New in v1.1):** Instant syntax highlighting directly in the editor while you type.
* **Multi-Language Interface Support (New in v1.1):** Switch UI languages using `.isl` localization files (including 18 language files in the repository).
* **RungoScript (`.rungo`) & Built-in Command Dictionary:** Write scripts in RungoPad's custom scripting syntax and use the integrated command dictionary window (featuring commands like `var`, `criarfile`, `msgbox`, and `open`) with syntax details, descriptions, examples, and one-click insertion into your code.
* **Program & Shortcut Launching (`open`):** Launch Windows programs and `.lnk` shortcuts directly from scripts, making it easy to automate app startups.
* **Run & Compile to Standalone `.exe`:** Execute `.rungo` scripts directly from the editor or compile them into independent Windows `.exe` executables that run on their own without needing an IDE or external runtimes.

---

## Screenshots

### Native Editor Interface
![RungoPad Editor Interface](images/editor-interface.png)

### RungoScript & Editor Overview
![RungoPad Overview](images/Rungo.png)

### Built-in Command Dictionary
![RungoPad Command Dictionary](images/command-dictionary.png)

### Multi-Language Selector
![RungoPad Language Selector](images/language-selector.png)

---

## Technical Highlights
* **Language & API:** Pure **C++** with direct **Win32 API** calls.
* **Small Footprint:** Executable under **500 KB** with static compilation (`/MT`).
* **Zero Bloat:** No Electron, no heavy frameworks, and zero background processes after closing.

---

## Installation
1. Go to the [Releases](../../releases) page.
2. Download the latest release (portable `.exe` or installer).
3. Run RungoPad and start editing text or writing `.rungo` scripts.

---

## Author
Developed by **Developer200-bit** ([GitHub](https://github.com/Developer200-bit)).
