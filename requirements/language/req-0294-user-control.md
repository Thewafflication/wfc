# REQ-0294 — `UserControl` modules hosted by forms of the project

**Content type:** Project requirement

**Status:** Accepted (first increment; ActiveX exposure of a UserControl is a later MP-0005 increment)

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
- **`Ambient`.** One `AmbientProperties` object that is always up to date:
  `BackColor`, `ForeColor` and `Font` of the form, `ScaleUnits` of the direct
  container, `DisplayName` (`Name` or `Name(index)`), `UserMode` True and
  locale 1033. `AmbientChanged(PropertyName)` reaches every UserControl of the
  form, in creation order, when the form's `BackColor`, `ForeColor`, `Font` or
  scale changes.
- **`PropertyChanged`** is accepted and does nothing.
- **Form and MDI form `Initialize`.** `Form_Initialize` and `MDIForm_Initialize`
  run when the form instance is created (before `Load`).

## Known limits

`Paint`, `EnterFocus`, `ExitFocus`, `AccessKeys`, `AsyncRead`,
`PropertyBag.WriteProperty` with a control as the value, windowless and `Public` constituent controls, design-time property
pages and exposure of a UserControl as an ActiveX control to other containers
are not implemented. Custom property values come from plain lines in the form
file, not from an `.frx` blob. VB6 raises `Resize` before `ReadProperties` when
`Initialize` touched `Ambient` or `Extender` and the form file has `_ExtentX`,
reports a size of 0 in `ReadProperties`, and sometimes raises a last `Resize`
with a size of 0 while a control is destroyed; WFC does none of these.

## Verification

`TC-MP0002-corpus-180-form-usercontrol`, `TC-MP0005-gui-usercontrol`, and
corpus 266 and 268 (the traces VB6 gives for the same projects), interpreted
and compiled.
