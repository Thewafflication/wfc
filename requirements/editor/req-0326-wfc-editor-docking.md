# REQ-0326 — Docking of panels and toolbars

**Content type:** Project requirement

**Status:** Implemented

## Statement

The user of WFC Editor arranges its panels (project files, properties, watches,
console) and its toolbar with the mouse.

- **Sizes.** A splitter lies between a panel and what is beside it, with a
  resize cursor. While it is dragged a line shows its new place, and letting go
  sizes both. Neither gets smaller than its least size, and Esc cancels.
- **Places.** A panel's header can be dragged to a side of the window, beside,
  above or below another panel, beside the source, or onto a panel to share its
  place as a tab. A see-through sheet shows where the panel would land. Esc
  cancels. Elsewhere the panel floats in a tool window; Ctrl keeps it from
  docking.
- **Tabs.** Panels that share a place show their titles in one header. A click
  brings one forward, a drag takes one out or gives it another position.
- **Hiding.** The close box hides a panel, and the View menu brings it back at
  its place. A side can be collapsed as a whole, by the View menu or a double
  click on its splitter, and restored.
- **Toolbars.** Toolbars dock at the four edges around the panels. Several can
  share a row, change their order in it, or have rows of their own.
- **Memory.** The next start has the same sizes, places, tabs, floating windows
  and toolbars. A floating window whose screen is gone comes back over the
  editor. A saved layout that is damaged is ignored. **Reset Layout** in the
  View menu restores the first layout.

Everything but the list of panels is in the UI library
(`tools/vb6proj/wfc-ui`), which has nothing of the editor in it, so that other
Visual Basic projects can use it. `WfcDockTree` computes the places without
windows.

## Verification

- `TC-EDITOR-dock-tree-unit`: the tree alone, with splits, tabs, moves,
  closing, collapsing, least sizes, small windows, drop targets, saving,
  restoring and damaged texts.
- `TC-EDITOR-editor-docking`: splitters, a panel moved to another side, tabs,
  Esc, a restart that keeps the layout, a collapsed side and Reset Layout.
- `TC-EDITOR-editor-docking-float`: a floating panel saved on a screen that is
  gone, docking and floating it, and its close box.
- `TC-EDITOR-editor-docking-damaged`: a damaged layout in the settings.
- `TC-EDITOR-docking-library`: the same library in its example project, with
  two toolbars, and a restart.
