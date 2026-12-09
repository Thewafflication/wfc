"use strict";

const vscode = acquireVsCodeApi();
const byId = (id) => document.getElementById(id);
const palette = byId("type");
const add = byId("add");
const status = byId("status");
const selection = byId("selection");
const inspector = byId("properties");
const form = byId("form");
const canvas = byId("canvas");
const twipsPerPixel = 15;
const pixels = (value) => Number(value) / twipsPerPixel;
let version;
let objects = [];
let selected = 0;
let pending = false;

function showStatus(message) {
  status.textContent = message || "";
  status.hidden = !message;
}

function send(kind, data = {}) {
  if (pending) return;
  pending = true;
  showStatus("");
  vscode.postMessage({ kind, version, ...data });
}

function select(id) {
  selected = id;
  selection.value = String(id);
  for (const node of canvas.children) {
    node.setAttribute("aria-pressed", String(Number(node.dataset.id) === id));
  }
  inspector.replaceChildren();
  const object = objects[id];
  add.disabled = !object || !(object.container || objects[object.parent]?.container);
  if (!object) return;

  for (const [field, value] of Object.entries(object.fields)) {
    const label = document.createElement("label");
    label.textContent = field;
    const input = document.createElement("input");
    input.value = value;
    const numeric = field !== "Caption" && field !== "Text";
    if (numeric) input.inputMode = "numeric";
    input.addEventListener("keydown", (event) => {
      if (event.key === "Enter") input.blur();
      if (event.key === "Escape") {
        input.value = value;
        input.blur();
      }
    });
    input.addEventListener("change", () => {
      send("change", { id, field, value: input.value });
    });
    label.append(input);
    inspector.append(label);
  }
  if (object.resourceLabel) {
    const note = document.createElement("p");
    note.textContent = "Text is stored in the companion .frx file.";
    inspector.append(note);
  }
}

function bindDrag(node, object, x, y) {
  let start;
  node.addEventListener("pointerdown", (event) => {
    if (event.button !== 0 || pending) return;
    start = { x: event.clientX, y: event.clientY };
    node.setPointerCapture(event.pointerId);
  });
  node.addEventListener("pointermove", (event) => {
    if (!start) return;
    const dx = event.clientX - start.x;
    const dy = event.clientY - start.y;
    node.style.left = `${x + dx}px`;
    node.style.top = `${y + dy}px`;
  });
  node.addEventListener("pointercancel", () => {
    start = undefined;
    node.style.left = `${x}px`;
    node.style.top = `${y}px`;
  });
  node.addEventListener("pointerup", (event) => {
    if (!start) return;
    const dx = event.clientX - start.x;
    const dy = event.clientY - start.y;
    start = undefined;
    node.style.left = `${x}px`;
    node.style.top = `${y}px`;
    select(object.id);
    if (Math.abs(dx) + Math.abs(dy) < 3) return;
    const clamp = (value) => Math.max(-32768, Math.min(32767, Math.round(value)));
    send("move", {
      id: object.id,
      left: clamp(Number(object.fields.Left) + dx * twipsPerPixel),
      top: clamp(Number(object.fields.Top) + dy * twipsPerPixel),
    });
  });
}

function renderLayout() {
  selection.replaceChildren();
  canvas.replaceChildren();
  form.hidden = !objects.length;
  const positions = new Map([[0, [0, 0]]]);
  const depths = new Map([[0, 0]]);
  const root = objects[0];
  if (root) {
    canvas.style.width = `${pixels(root.fields.ClientWidth || 4800)}px`;
    canvas.style.height = `${pixels(root.fields.ClientHeight || 3600)}px`;
    byId("title").textContent = root.fields.Caption || root.name;
  }
  for (const object of objects) {
    const { id, name, type, parent, fields } = object;
    const depth = id ? depths.get(parent) + 1 : 0;
    depths.set(id, depth);
    selection.add(new Option(`${"  ".repeat(depth)}${name} · ${type}`, id));
    if (!id) continue;
    const [parentX, parentY] = positions.get(parent);
    const x = parentX + pixels(fields.Left || 0);
    const y = parentY + pixels(fields.Top || 0);
    positions.set(id, [x, y]);
    if (!(Number(fields.Width) > 0 && Number(fields.Height) > 0)) continue;
    const node = document.createElement("button");
    node.type = "button";
    node.className = "control";
    node.dataset.id = id;
    node.dataset.type = type.toLowerCase();
    node.dataset.container = String(object.container);
    node.textContent = fields.Caption || fields.Text || name;
    node.setAttribute("aria-label", name);
    node.title = `${name} · ${type}`;
    node.style.left = `${x}px`;
    node.style.top = `${y}px`;
    node.style.width = `${pixels(fields.Width)}px`;
    node.style.height = `${pixels(fields.Height)}px`;
    node.addEventListener("click", () => {
      if (selected !== id) select(id);
    });
    bindDrag(node, object, x, y);
    canvas.append(node);
  }
  selection.disabled = !root;
  select(objects[selected] ? selected : 0);
}

selection.addEventListener("change", () => select(Number(selection.value)));
canvas.addEventListener("click", (event) => {
  if (event.target === canvas) select(0);
});
add.addEventListener("click", () => {
  const object = objects[selected];
  const id = object.container ? object.id : object.parent;
  send("add", { id, type: palette.value });
});
byId("source").addEventListener("click", () => vscode.postMessage({ kind: "source" }));
window.addEventListener("message", ({ data }) => {
  pending = false;
  showStatus(data.error);
  if (data.kind !== "layout") return;
  version = data.version;
  objects = data.objects;
  selected = data.selection ?? selected;
  if (!palette.options.length) {
    for (const type of data.types) palette.add(new Option(type));
  }
  renderLayout();
});
vscode.postMessage({ kind: "ready" });
