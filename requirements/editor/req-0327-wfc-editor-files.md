# REQ-0327 — Project tree, open files and options of WFC Editor

**Content type:** Project requirement

**Status:** Implemented

## Statement

- **Project tree.** **Project files** shows the project as a tree, as VB6's
  Project Explorer does: the project, a folder for each kind of file it has,
  and in it the files, each by its object's name and its file name. Files
  changed on the tree change the project file. Opening a project opens none of
  its files. A double click, Enter, or the context menu opens one: a form in
  Design view, everything else as source.
- **Open files.** Every open file is a tab in the middle of the window, with
  its own source or Design view, undo and caret. Opening an open file brings its
  tab forward. A tab can be moved among the others, dragged beside, above or
  below them, or out of the window, where it floats. `*` marks unsaved changes.
- **Saving.** **Save All** saves every open file; Run, Build and Debug do so
  first. Closing a file, all files, the project or the editor asks for each file
  with unsaved changes, and Cancel keeps everything open.
- **Debugging.** When the program stops, the file it stopped in is opened or
  comes forward, with the line selected.
- **Options.** **Tools > Options** chooses the `wfc.exe` that runs, builds and
  debugs. The editor remembers it. Without a choice it uses the one beside it
  or on the `PATH`. A file that does not exist cannot be chosen.

The tabs are documents of `WfcDockHost` in the UI library (`tools/wfc-ui`).
Documents share tabs only with documents, and the saved layout leaves them out.

## Verification

- `TC-EDITOR-editor-tree`: the folders and files, opening by double click,
  Enter and the context menu, and removing a file.
- `TC-EDITOR-editor-tabs`: several files, unsaved marks, the Window menu, a tab
  beside the others and back, Cancel and No when closing, Save All, closing by
  the middle button, and Close All.
- `TC-EDITOR-editor-debug-files`: stepping into a class whose file is not open,
  and back.
- `TC-EDITOR-editor-options`: a missing file, a chosen one, and the setting.
- `TC-EDITOR-dock-tree-unit`: documents in the places of the docking library.
- `TC-EDITOR-smoke`: adding a file and new projects, without real windows.
