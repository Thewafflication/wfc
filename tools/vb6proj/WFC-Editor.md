# WFC Editor

WFC Editor is a standalone Windows application written as a Visual Basic 6
project and compiled by WFC. Build and start it from the repository:

```powershell
wfc build tools/vb6proj/wfceditor.vbp -o out/wfceditor.exe --gui
.\out\wfceditor.exe
```

![WFC Editor with a form in Design view](../../evidence/screenshots/wfc-editor-design.png)

You can pass the full path of a `.vbp`, `.frm`, or `.bas` file when
launching. The Windows
install opens the Visual Basic file types this way, with an icon for each; a
type that another program already has stays with it and lists the editor
under **Open with**.

During development, run the project directly with `wfc tools/vb6proj/wfceditor.vbp`.

Choose **File → Open…** or press Ctrl+O to open an existing `.vbp`
and browse its project members. Select a member
to edit its source. **Add file…** and **Remove** change the project
membership. You can also open a form or module on its own.

**File → New Project…** writes a project and its startup form beside it, then
opens the form in Design view. Choose a location where both names are unused.
**File → New Form…** writes a new form and adds it to the open project.
**Window → New Window** opens a second editor on the current project. The
first window keeps its unsaved edits. The project name appears in the title.

Use **File → Save** or Ctrl+S to save the active file. The status bar
shows the latest editor message and whether you are in Design or Source view.

For a form, **Design** shows the layout in twips. Select an object on the
canvas or in the list, drag it to move it, or enter dimensions and a
caption in the inspector and choose **Apply properties**. Select a control
type and choose **Add** to insert it in the selected container. **Undo
layout** reverses the last layout edit. **Save** writes the changed form.

The form appears in the window it has when it runs: title bar, icon, buttons,
border and menu bar, as its properties set them and as Windows draws them.
Click the frame to select the form. Drag its right edge, bottom edge or corner
to size it. Click a menu to open it; choosing an item goes to its `Click`
procedure in the source, and writes an empty one when there is none. The two
lists under **Apply properties** change properties at once: `BorderStyle` and
the title bar's buttons of a form, `Checked`, `Enabled` and `Visible` of a
menu. An MDI child shows its menus on itself here; when the program runs they
are on the MDI form.

The editor patches the form header and preserves event code and resource
references. The toolbox includes the standard VB widgets. The designer uses
Windows controls for buttons, text boxes, lists, scrollbars, and selected
common controls. It draws shapes and lines and loads supported pictures, text,
and list data from the companion `.frx`. Nonvisual components appear below the
form. Unsupported controls show their name and class without loading the
component. Preview content added by application code only appears at run time.

The toolbar works as in Word 2003. Its buttons light up under the pointer and
their tooltips name the keys. Drag the dotted grip along an edge of the window,
to another edge, or away from the edges to float it; hold Ctrl to keep it from
docking. Double-click the grip to float it. When the window is too narrow, the
chevron at its end lists the buttons that do not fit, and **Add or Remove
Buttons** there chooses which buttons the toolbar has. The icons come from
Windows.

Drag the gap between two panels to size them; a line shows the new place until
you let go. Drag a panel's header to move the panel: to a side of the window,
beside another panel, or onto a panel's middle or header to share its place as a
tab. A see-through sheet shows where it will land, and Esc cancels. Let go in
the middle of the source, or outside the window, and the panel floats; so it
does anywhere while you hold Ctrl.
Double-click the header to switch between floating and docked.

A panel's close box hides it. The **View** menu, or a right click on the menu
bar or a header, brings it back. **View → Collapse Side**, or a double click on
the gap beside the source, puts a whole side away and back. **View → Reset
Layout** restores the first arrangement. The editor remembers the arrangement
and its other choices in `%APPDATA%\WFC\wfceditor.ini`. The docking is part of
the [WFC UI source library](wfc-ui/README.md), for use in other projects.

![Properties beside the files, the console in a tab](../../evidence/screenshots/wfc-editor-docking.png)

The console records editor activity and streams standard output and errors from
builds.

**Run**, **Build…**, **Debug**, and **End** use the installed `wfc.exe` or the
executable selected next to **WFC exe**, as the VB6 IDE's Start, Make, and
End do. Each saves the open file first. While a program runs, the title shows
`[run]`, Run, Build, and Debug are unavailable, and its output and run-time
errors appear in the console. **End** stops it. When it ends, the title shows
the project again and the console reports the exit code.

**Build…** writes the program beside the project, named by the project's
`ExeName32`, or after the project when there is none. The console shows the
compiler's output. When WFC cannot compile the project to machine code, the
program it builds runs in the interpreter. The warning names the file and
line that stopped the compiler.

The **Debug** menu has the commands and keys of the VB6 IDE. **Start** (F5)
runs the project under WFC's debugger inside the editor. At a breakpoint or a
run-time error, the title shows `[break]` and the source selects the line.
**Continue** (F5), **Step Into** (F8), **Step Over** (Shift+F8), **Step Out**
(Ctrl+Shift+F8), and **Run To Cursor** (Ctrl+F8) move on, and **End** stops
the program. **Show Next Statement** goes back to the line where the program
stands. The source is read-only until the program ends.

Double-click a line number to set a breakpoint on that line, or to clear it.
A red dot marks it, and a yellow arrow marks the line where the program
stands. **Toggle Breakpoint** (F9) does the same for the line of the caret,
and **Clear All Breakpoints** (Ctrl+Shift+F9) clears them all. Breakpoints
move with their lines while you edit. **View → Line Numbers** hides or shows
the numbers; breakpoints stay set either way.

**Debug → Add Watch…** opens the **Watches** pane with the name at the caret.
Type any expression and choose **Add**. The pane shows each value and type
when the program stops. An expression that has no value shows why in angle
brackets, such as `<Division by zero>`. **Edit Watch…** (Ctrl+W) changes the
selected one, and **Quick Watch** (Shift+F9) prints the value of the selected
text or the name at the caret in the console. **View → Watches** hides or
shows the pane.

The console's **Output** tab shows what the editor and the debugger print.
**View → New Shell Tab**, or **+** beside the tabs, opens a Command Prompt,
Windows PowerShell, PowerShell 7, Git Bash, WSL, MSYS2, or Cygwin in a tab of
its own, in the folder of the project. Only the installed ones are listed. The
tabs need Windows 10 version 1809 or later and are left out on an older
Windows. Drag to select text and right-click to copy it; right-click without a
selection, or press Ctrl+V, to paste. Shift+Page Up scrolls back. **View →
Close Shell Tab**, **x**, or `exit` closes a tab. Closing a tab or the editor
ends the shell and every program it started.

![WFC Editor in break mode](../../evidence/screenshots/wfc-editor-debug.png)

Type debugger commands such as `print total`, `info locals`, or
`backtrace` in the line below the console and press Enter.
