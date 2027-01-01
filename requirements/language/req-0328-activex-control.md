# REQ-0328 — `wfc build` makes an ActiveX control

**Content type:** Project requirement

**Status:** Implemented (the limits below)

**Milestone:** MP-0010 — Distribution, Libraries and Command Line

**Source:** The owner's decision of 2026-12-31 that WFC builds `.ocx` files
before the sidebar that shows them;
[ADR-0015](../../architecture/adr-0015-activex-dll.md), and a control of Visual
Basic 6 measured with `evidence/reference/activex-control`.

**Depends on:** REQ-0294, REQ-0323

## Requirement

`wfc build <project.vbp> -o <name>.ocx` of a project with `Type=Control` shall
write a DLL whose public UserControls (`VB_Exposed`) another program can show
as it shows the ones Visual Basic 6 makes. What REQ-0323 says of classes,
types, errors, ids, registration, `--manifest`, linking and `--target` holds
for it too. A project without a public UserControl is refused.

- **Type library.** The coclass of a UserControl is marked as a control; its
  public members and events are those of a class. A private UserControl is not
  in it, and may be used inside the public ones.
- **Life.** `Initialize` runs when the control is made, `InitProperties` or
  `ReadProperties` when the container says so, `Resize`, `Show`, `Hide` and
  `Terminate` in the order of Visual Basic 6. `Ambient` has the container's
  `DisplayName`, `UserMode`, `BackColor` and `ForeColor`, and `AmbientChanged`
  tells of a new one.
- **Window.** The control is active in place as a child window of the
  container, cut off where it says. `UserControl.Size` and the like ask the
  container for the new place. A control that is not active can be drawn into
  any device context (`IViewObject2`).
- **Properties.** `PropertyBag` leads to the container's property bag, or to a
  stream or storage in a format of WFC's own. A value equal to its default is
  left out; the extent is kept as `_ExtentX` and `_ExtentY`. `PropertyChanged`
  tells the container (`IPropertyNotifySink`) and makes the control dirty.
- **Input.** Mouse, keyboard and timer events come from the container's message
  loop; the control has none of its own. `EnterFocus`, `ExitFocus`, `GotFocus`
  and `LostFocus` follow the focus, and the container is told of the
  activation. Tab moves inside the control (`TranslateAccelerator`) and is the
  container's past the last stop.
- **Painting.** `Paint` comes as on a form (`REQ-0290`), and for each `Draw` of
  `IViewObject2`. A `KeyAscii` changed in `KeyPress` is what the control inside
  gets (`REQ-0289`).
- **Several.** A container may hold any number of controls of the file; they
  share its standard modules, as in Visual Basic 6.

A control that a form of WFC hosts (REQ-0293) goes with `Controls.Remove` or
the unload of the form, even when the program still has its extender.

## Known limits

- An error that no handler takes in an event of a control shows the message of
  Visual Basic, and from then on the controls of that file run no more events.
  Visual Basic 6 ends the whole program.
- There are no property pages, no `IDataObject` (linking, clipboard), no
  `IQuickActivate` and no windowless activation; an object or an array cannot
  be a saved property (error 5), which rules out fonts and pictures.
- `Ambient.Font` and the other ambient values are those of a form.
- Access keys and the `Default` button of a container do not reach the control
  (`GetControlInfo` lists none).
- `Paint` follows the message that asked for it: a picture taken with
  `PrintWindow` shows what the control last drew, and its `Paint` comes
  afterwards. (`IViewObject::Draw` waits for it, as in Visual Basic 6.)
- A saved stream of a Visual Basic 6 control cannot be read, nor the other way
  round; property bags (the `.frm` files of Visual Basic 6) can.
- Visual Basic 6 numbers the members without a `VB_UserMemId` differently.
- Not built with Winelib or for Linux.

## Verification

`TC-REQ0328-control-static` and `-dynamic` (a C++ container, also through the
container of ATL; the output was compared with the one recorded with the
control of Visual Basic 6), `-form` (two controls on a form of WFC, by ProgID,
registered for the user and removed) and `TC-REQ0323-refused-ocx`.
