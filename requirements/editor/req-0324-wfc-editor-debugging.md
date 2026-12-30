# REQ-0324 — Debugging and tool windows of WFC Editor

**Content type:** Project requirement

**Status:** Implemented

WFC Editor is `tools/wfc-editor/wfceditor.vbp`, a VB6 project compiled by WFC.
It debugs with `wfc debug` (ADR-0013).

## Statement

- **Debug menu.** The Debug menu holds Start or Continue (F5), End, Step Into
  (F8), Step Over (Shift+F8), Step Out (Ctrl+Shift+F8), Run To Cursor
  (Ctrl+F8), Toggle Breakpoint (F9), Clear All Breakpoints (Ctrl+Shift+F9) and
  Show Next Statement, with the names and keys of the VB6 IDE. A command that
  cannot be used is unavailable.
- **Line numbers.** View > Line Numbers shows or hides a margin with the
  numbers of the source's lines. It is on at first and the choice is
  remembered. It takes the place and height of the lines from the text box,
  so it follows scrolling, edits, the font and the resolution. In break mode
  an arrow marks the line where the program stands.
- **Breakpoints.** Double-clicking a line number sets or clears the breakpoint
  of that line, shown by a red dot. F9 does the same for the line of the
  caret; both work on one list, which the debugger is given.
  - Hiding the line numbers keeps the breakpoints, and they still stop the
    program.
  - Lines inserted or deleted above a breakpoint move it with its statement.
    A breakpoint goes away with its line. Edits given up when another file is
    opened move it back.
  - While the program is debugged the source is read-only, so its lines stay
    the ones the debugger knows.
- **Watches.** View > Watches, and Add Watch, Edit Watch (Ctrl+W) and Quick
  Watch (Shift+F9) in the Debug menu, show a pane beside the source with the
  expressions to watch, their values and their types.
  - The values are read again each time the program stops and when a watch is
    added or changed at a stop.
  - An expression without a value shows the reason in angle brackets and the
    type `Error`. While no program stands at a stop, each shows
    `<Out of context>`.
  - The pane can be moved, sized and hidden, and that choice is remembered
    ([REQ-0326](req-0326-wfc-editor-docking.md)).
  - The editor asks with the debugger command `evaluate NAME EXPR`, whose
    answer is one line that a front end can tell from the program's output.
- **Toolbar.** The toolbar behaves as in Word 2003.
  - Its buttons are flat and light up under the pointer. Tooltips have the
    command and its key. A command that cannot be used is grayed.
  - The gripper drags it along an edge, to any edge of the window, or away to
    float in a tool window. Ctrl keeps it from docking. A double click on the
    gripper floats it, and a floating bar moved to an edge docks there.
  - Buttons that do not fit are in the menu of the chevron, which also adds
    and removes buttons.
  - The place, whether it is shown and the buttons removed are remembered.
- **Icons.** The icons come from Windows at run time, at the size they are
  shown: stock icons of the shell, and Segoe Fluent Icons or Segoe MDL2
  Assets. The editor draws those Windows has no picture for, and all of them
  on a Windows without these fonts. No image of Microsoft is in the
  repository.
- **Shell tabs.** The console has a tab for its output and one for each shell
  the user opens. None is opened by itself.
  - Command Prompt, Windows PowerShell, PowerShell 7, Git Bash, WSL, MSYS2 and
    Cygwin are offered when they are installed; WSL only when it has a
    distribution. A Windows without pseudo consoles (before Windows 10 version
    1809) offers none and shows no tabs.
  - A shell starts in the project's folder. Its tab has colors, full-screen
    programs, scrolling back, and copy and paste, and it takes the size of the
    pane.
  - Closing the tab, closing the editor, or an editor that ends in any other
    way leaves no process of the shell: `wfc console-host` keeps them in a job
    that ends with it. A shell that ends by itself closes its tab.
- **Settings.** What the editor remembers is in `%APPDATA%\WFC\wfceditor.ini`,
  or in the file `WFC_EDITOR_SETTINGS` names.

## Verification

`TC-EDITOR-*` drives the editor with UI scripts (`tools/wfc-editor/tests/editor/cases`), each
with its own settings file:

- `editor-margin`: double-clicks, a breakpoint that moves, hidden numbers and
  the remembered choice.
- `editor-run-to-cursor`: Run To Cursor and Show Next Statement.
- `editor-watch`: values at each stop, an expression without a value, adding,
  changing and removing. `TC-ADR0013-debugger-09-evaluate` covers `evaluate`.
- `editor-toolbar`, `editor-toolbar-places`: buttons, tooltips, a narrow
  window, hiding, floating, and a remembered place and choice of buttons.
- `editor-shell`: a Command Prompt opened, used and closed by its tab, by
  `exit` and with the editor, with the programs it started gone.
- `editor-debug`, `editor-debug-end`, `editor-commands`: stepping, End and
  unavailable commands.
- `smoke`: opening, editing and saving without a window; the packages run it
  too.
- `breakpoints-unit`: where breakpoints go for each kind of edit.
