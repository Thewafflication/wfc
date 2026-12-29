# REQ-0127 — Menu hierarchy and command behavior

**Content type:** Project requirement

**Status:** Implemented

**Source:** Installed `VB6.OLB`; VB6 form/control documentation baseline

## Scope

This requirement applies to `Menu` and forms containing menus on supported Windows targets.

## Requirement

WFC shall reconstruct the design-time menu hierarchy, captions, separators, access keys, shortcuts, checked, enabled, visible, tag, help context, index/control-array, and `WindowList` behavior. Menus shall participate in form layout and MDI window listing as in VB6 and raise the correct `Click` handler for mouse, keyboard, mnemonic, shortcut, and programmatic paths supported by VB6. Run-time property changes shall update native presentation and command routing.

## Rationale

The VB6 type library identifies this behavior as part of the form-runtime surface;
the details affect existing source, persisted forms, user interaction, or compiled
application behavior and therefore require an explicit compatibility contract.

## Verification

**Method:** Test

**References:** menus, popup menus and accelerators in the corpus and `TC-MP0004-gui-*` tests; `WindowList` (the MDI client lists the children under that menu, as Windows does for VB6): `TC-MP0004-win32-host`; the text of a shortcut beside its item (`Shift+Ctrl+F8`, `Ctrl+Ins`), measured in VB6: `TC-MP0010-gui-menu-text-*`; `PopupMenu` in a real window (place, flags, `DefaultMenu`, the order of the Clicks, timers, a second call meanwhile, errors 13, 427, 428 and 490), with a VB6 build of the same program: `TC-MP0010-gui-popup-menu-*`; the menus of a menu bar as they open (the `Click` of each before its items show, timers and their changes while one is open, disabled titles, a modal form, errors 361 and 388 for items of the menu that opens, a loaded item as the first one is now), with a VB6 build of the same program: `TC-MP0010-gui-menu-bar-*`; those of an MDI child, with its `WindowList` and maximized: `TC-MP0010-gui-mdi-menu-*`; the scripted answers of `PopupMenu`: `TC-MP0002-corpus-293-popup-menu`; in text mode: `TC-MP0002-corpus-294-text-popup-menu` and `TC-MP0002-corpus-295-text-popup-choose`.

Exercise nested menus, separators, duplicate mnemonics, shortcuts, checked/disabled/hidden states, menu control arrays, popup menus, dynamic captions, right-to-left forms, MDI window lists, and every activation path.

The probe shall retain inputs, event traces, values, errors, and visual evidence
needed to distinguish the stated cases. WFC shall match the confirmed reference
result unless an approved tailoring decision states otherwise.

## Relationships

- **Derived from:** `evidence/reference/vb-6.0-type-library.json` and
  `evidence/reference/vb6-form-control-documentation.md`
- **Depends on:** Applicable VB class API contracts in `REQ-0037` through `REQ-0068`
- **Conflicts with:** None known

## Tailoring

A documented platform difference may be accepted only through an approved
compatibility-scope or architecture decision that identifies its user impact.

## Implementation Record

Not implemented.
