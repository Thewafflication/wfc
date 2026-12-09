# WFC Editor

WFC Editor is a standalone Windows application written as a Visual Basic 6
project and compiled by WFC. Build and start it from the repository:

```powershell
wfc build tools/vb6proj/wfceditor.vbp -o out/wfceditor.exe --gui
.\out\wfceditor.exe
```

You can pass a `.vbp`, `.frm`, or `.bas` path when launching. During
development, run the project directly with `wfc tools/vb6proj/wfceditor.vbp`.

**Open** an existing `.vbp` to browse its project members. Select a member
to edit its source. **Add file…** and **Remove** change the project
membership. You can also open a form or module on its own.

For a form, **Design** shows the layout in twips. Select an object on the
canvas or in the list, drag it to move it, or enter dimensions and a
caption in the inspector and choose **Apply properties**. Select a control
type and choose **Add** to insert it in the selected container. **Undo
layout** reverses the last layout edit. **Save** writes the changed form.
The editor patches the form header and preserves event code and resource
references. The preview draws control bounds and captions.

**Run**, **Build…**, and **Debug** use `wfc.exe` on PATH or the executable
selected next to **WFC exe**. Debug opens WFC's debugger console, where
commands such as `break Module1.bas:12`, `run`, `next`, `step`,
`backtrace`, and `info locals` work as usual.
