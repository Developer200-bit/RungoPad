# RungoPad v1.2

RungoPad v1.2 is a lightweight Windows text editor and RungoScript (`.rungo`) environment built in C++ with the native Win32 API. Designed for fast startup, low overhead, and direct script execution, it brings together classic editing tools, language customization, and `.exe` generation in a native Windows interface.

## Overview
Whether you are editing plain text files, working with RungoScript (`.rungo`), or testing custom external language rules, RungoPad v1.2 keeps everyday editing and script workflows close at hand without heavy runtimes or bloated layers.

## Download / Releases
Download the latest build directly from the Releases page:
* **Releases:** https://github.com/Developer200-bit/RungoPad/releases

## Features in RungoPad v1.2
* **File management:**
  * Create a new document, open existing files, and access recent files quickly
  * Save and Save As with support for RungoScript (`*.rungo`), Text Document (`*.txt`), and All Files (`*.*`)
  * Close the active document or exit the editor cleanly
* **Editing and text manipulation tools:**
  * Undo and Redo actions
  * Cut, Copy, Paste, and Select All
  * Find and Find and Replace (`Ctrl+H`)
  * Duplicate line (`Ctrl+D`), Delete line (`Ctrl+Shift+K`), and Select line
  * Jump to the start or end of the line/document
  * Toggle line comments (when a line comment marker is configured for the active language)
  * Trim trailing whitespace from lines
  * Insert current date and time
* **Run and build options (`Run` menu):**
  * Run the current file directly
  * Generate a standalone executable (`.exe`)
  * Open the containing folder of the current file
* **Formatting and visual customization:**
  * Toggle word wrap
  * Customize font family, font style, font size, strikethrough, underline, text color, and access more fonts
* **View options:**
  * Switch the interface language
  * Toggle the status bar (showing status, language mode, line, column, and character count)
  * Switch between classic light appearance and Dark Mode
* **Tools:**
  * Add external languages with custom configuration/rules
  * Open the RungoScript Command Dictionary (`var`, `se`, `senao`, `enquanto`, `para`, `funcao`, `imprimir`, `ler`, `classe`, and more) and insert ready-made examples directly into the editor
* **Help:**
  * View information in About RungoPad

## Getting Started
1. Go to the [Releases page](https://github.com/Developer200-bit/RungoPad/releases) and download **RungoPad v1.2**.
2. Launch RungoPad on Windows, open or write a `.txt` or `.rungo` file, or open the RungoScript Command Dictionary to insert examples and test execution.
