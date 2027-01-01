# REQ-0294 — `UserControl` modules hosted by forms of the project

**Content type:** Project requirement

**Status:** Implemented

## Statement

- **Project item.** `UserControl=File.ctl` loads a control module: `VERSION`,
  `Begin VB.UserControl Name` with constituent controls, `Attribute VB_Name`,
  and code. It has no default instance.
- **Hosting.** A form block `Begin Library.Name Control1` (the library prefix is
  not checked) hosts the UserControl `Name` in a child window. The form
  variable is a container extender (`ADR-0006`): the extender members of
  `REQ-0293` belong to the container and every other member goes to the
  control's own public properties, methods and fields by name; `.Object` is the
  control. `TypeName` is the control's class name.
- **Events.** A `Public Event` of the control is raised with `RaiseEvent` and
  reaches `Control1_Event` handlers of the form, with the `Index` of a control
  array element first, and then the handlers of `WithEvents` variables. Events
  raised while the control is created or the form unloads reach nobody;
  `EventsFrozen` is True then, and until the form is displayed (corpus 268).
- **Lifecycle** (measured from VB6, corpus 266). Before `Form_Load`, for each
  control in form-file order: `Initialize`,
  `ReadProperties(PropBag As PropertyBag)` with a bag holding the form-file
  properties the container does not own, then `Resize`. `Controls.Add("Project.Control", name)`
  gives `Initialize`, `InitProperties`, `Resize`, and a hidden control of the
  size it was designed with. `Load Arr(n)` raises `WriteProperties` on the first
  element and gives the new one `Initialize`, `ReadProperties` with that bag,
  and `Resize`.
- **Size and visibility.** `Resize` follows a real change of size, once for a
  `Move`. `Show` comes after `Form_Resize` and before `Form_Activate` at the
  first display of the form; later, when the program returns to the event loop.
  `Hide` runs at once, and only after a `Show`. Hiding the container raises
  neither.
- **End.** `Unload Arr(n)`, `Controls.Remove` and the unload of the form raise
  `Hide` (when shown) and `Terminate` for each control in creation order.
- **Inside the control** `Extender` returns the host's extender,
  `Width`/`Height` are its size, and the constituent controls behave as on a
  form. In `Initialize` and `Terminate`, `Extender` and `Ambient` raise
  error 398.
- **`Size`, `Width` and `Height` inside the control** (corpus 341) set the size
  in twips, whatever the `ScaleMode` of the control or its container, rounded to
  whole pixels (0 is allowed). The extender has the new size before the one
  `Resize`; no change raises none, and it makes no difference whether the form
  is visible. A `Size` in a `Resize` handler raises a second `Resize`, and the
  extender follows after it. A negative `Size` raises 5, a negative `Width` or
  `Height` 380. A size given in `Initialize` holds until the control gets the
  one of the form file, after `ReadProperties` (without it the size is 0
  there). The extender keeps a size between two pixels as given, at least 30.
- **`Paint`** comes as on a form (`REQ-0290`), and after each `Paint` of the
  surface the control is right on.
- **`Parent`** is the form the control is on, also from inside a `Frame` or
  `PictureBox` (that is `Extender.Container`), and the UserControl for one
  inside another. In `Initialize` and `Terminate` it raises error 398.
- **`Count`** of a form, an MDIForm or a UserControl is `Controls.Count` as an
  Integer: menus, timers, nested controls and each element of a control array
  count. Assigning it raises 383.
- **`Ambient`.** One `AmbientProperties` object that is always up to date:
  `BackColor`, `ForeColor` and `Font` of the form, `ScaleUnits` of the direct
  container, `DisplayName` (`Name` or `Name(index)`), `UserMode` True and
  locale 1033. `AmbientChanged(PropertyName)` reaches every UserControl of the
  form, in creation order, when the form's `BackColor`, `ForeColor`, `Font` or
  scale changes.
- **Focus** (corpus 269). A UserControl gives the focus to the first of its own
  controls, or takes it itself (`UserControl_GotFocus`) when it has none. The
  order is `Validate` of the control and then of the UserControl that is left
  (only when the user moves the focus), `EnterFocus` of the new UserControl,
  `LostFocus` of the old control, `ExitFocus` of the old UserControl and
  `LostFocus` of its extender, `GotFocus` of the new extender, then `GotFocus`
  inside. Tab goes through the controls of a UserControl and on to the next
  control of the form. `CanGetFocus` False takes a control out of the tab
  order. `ActiveControl` of a form is the extender; of a UserControl, the
  control inside.
- **Access keys.** Alt and a letter of `AccessKeys` moves the focus to the
  control after `AccessKeyPress`; a control that takes no focus gives it to the
  next one. With `DefaultCancel`, `Default` and `Cancel` of the extender make
  Enter and Esc raise `AccessKeyPress` 13 and 27, and
  `Ambient.DisplayAsDefault` says whether the control is the default button
  now, with `AmbientChanged`.
- **`AsyncRead` and `CancelAsyncRead`** (corpus 271) read a local file or
  `file:` URL. As in VB6 the events come inside the call:
  `AsyncReadProgress` with `StatusCode` 11, 13, 14 and 6, then
  `AsyncReadComplete`. `Value` is a Byte array, the path of a copy of the file,
  or a picture, by `AsyncType`. A missing file raises 53 after the first event.
  Cancelling a read that does not run raises -2147024882.
- **`UserControl`** in the code of a control names the control itself
  (`UserControl.Width`), after `Is` too when a member follows.
- **`PropertyChanged`** is accepted and does nothing on a form of the project.
- **Form and MDI form `Initialize`.** `Form_Initialize` and `MDIForm_Initialize`
  run when the form instance is created (before `Load`).

## Known limits

For a UserControl inside another one, VB6 gives `Parent` only the public members
of the outer control (`Parent.Name` raises 438); WFC gives its name. The
`BorderStyle` of a UserControl does not make its `ScaleWidth` smaller in WFC.
`ParentControls` is not implemented.

`AsyncRead` from a web address (53 is raised),
`PropertyBag.WriteProperty` with a control as the value, windowless and `Public` constituent controls, design-time property
pages are not implemented. Other programs show a UserControl when its project
is built as an ActiveX control (`REQ-0328`). Custom property values come from plain lines in the form
file, not from an `.frx` blob. VB6 raises `Resize` before `ReadProperties` when
`Initialize` touched `Ambient` or `Extender` and the form file has `_ExtentX`,
and sometimes raises a last `Resize`
with a size of 0, or a `LostFocus`, while a control is destroyed; WFC does none
of these. VB6 delivers the events of `SetFocus` after the procedure that called
it; WFC raises them at once, for every control.

## Verification

`TC-MP0002-corpus-180-form-usercontrol`, `TC-MP0005-gui-usercontrol`, and
corpus 266, 268, 269, 271 and 341 (the traces VB6 gives for the same projects), interpreted
and compiled.
