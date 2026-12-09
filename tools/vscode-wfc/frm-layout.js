"use strict";

const sizes = {
  CommandButton: [1440, 420],
  Label: [1440, 300],
  TextBox: [1800, 360],
  CheckBox: [1440, 360],
  OptionButton: [1440, 360],
  Frame: [2400, 1440],
  PictureBox: [2400, 1440],
};

const bounds = ["Left", "Top", "Width", "Height"];
const clientSize = ["ClientWidth", "ClientHeight"];
const labelTypes = /^(?:(?:MDI)?Form|CommandButton|Label|TextBox|CheckBox|OptionButton|Frame)$/i;
const integer = /^-?\d+$/;
const quoted = /^"(?:[^"]|"")*"$/;
const assignment = /^(\s*\w+\s*=\s*)((?:"(?:[^"]|"")*"|[^"'])+)?/;

// Record source ranges so changes do not serialize the rest of the header.
function readLayout(source) {
  const objects = [];
  const stack = [];
  let groupDepth = 0;
  let offset = 0;
  for (const raw of source.split("\n")) {
    const line = raw.replace(/\r$/, "");
    const trimmed = line.trim();
    const begin = /^Begin\s+(\S+)\s+(\w+)\s*$/i.exec(trimmed);
    const object = stack.at(-1);
    if (groupDepth) {
      if (/^BeginProperty\b/i.test(trimmed)) groupDepth++;
      if (/^EndProperty\s*$/i.test(trimmed)) groupDepth--;
    } else if (begin) {
      const child = {
        id: objects.length,
        type: begin[1],
        name: begin[2],
        parent: object?.id,
        indent: line.match(/^\s*/)[0],
        afterBegin: offset + raw.length + 1,
        properties: new Map(),
      };
      objects.push(child);
      stack.push(child);
    } else if (object && /^BeginProperty\b/i.test(trimmed)) {
      groupDepth++;
    } else if (object && /^End\s*$/i.test(trimmed)) {
      object.end = offset;
      stack.pop();
      if (!stack.length) {
        if (!/^VB\.(?:MDI)?Form$/i.test(object.type)) {
          throw new Error("Open a VB6 Form or MDIForm.");
        }
        return objects;
      }
    } else if (object) {
      const match = assignment.exec(line);
      if (match) {
        const start = offset + match[1].length;
        const value = (match[2] || "").trimEnd();
        const name = match[1].split("=")[0].trim().toLowerCase();
        object.properties.set(name, { start, end: start + value.length, value });
      }
    } else if (trimmed && !/^(?:VERSION\s|Object\s*=|')/i.test(trimmed)) {
      break;
    }
    offset += raw.length + 1;
  }
  throw new Error("The form header is incomplete or could not be read.");
}

function get(object, name) {
  return object.properties.get(name.toLowerCase())?.value;
}

function canContain(object) {
  return /^VB\.(?:Form|MDIForm|Frame|PictureBox)$/i.test(object.type);
}

function describe(objects) {
  return objects.map((object) => {
    const fields = {};
    const names = object.id ? bounds : clientSize;
    const hasBounds = names.some((name) => get(object, name) !== undefined);
    for (const name of names) {
      const value = get(object, name);
      if ((!object.id || hasBounds) && (value === undefined || integer.test(value))) {
        fields[name] = value ?? "";
      }
    }
    const label = /^VB\.TextBox$/i.test(object.type) ? "Text" : "Caption";
    const value = get(object, label);
    const supportsLabel = labelTypes.test(object.type.split(".")[1]);
    if (quoted.test(value) || (value === undefined && supportsLabel)) {
      fields[label] = value?.slice(1, -1).replaceAll('""', '"') ?? "";
    }
    const index = get(object, "Index");
    return {
      id: object.id,
      parent: object.parent,
      type: object.type,
      name: index === undefined ? object.name : `${object.name}(${index})`,
      fields,
      container: canContain(object),
      resourceLabel: /^\$?"/.test(value) && /":/.test(value) && !quoted.test(value),
    };
  });
}

function propertyEdits(object, values, eol) {
  const edits = [];
  let inserted = "";
  for (const [name, value] of Object.entries(values)) {
    const previous = object.properties.get(name.toLowerCase());
    if (previous) {
      edits.push({ start: previous.start, end: previous.end, text: value });
    } else {
      inserted += `${object.indent}   ${name.padEnd(16)}=   ${value}${eol}`;
    }
  }
  if (inserted) {
    const start = object.afterBegin;
    edits.push({ start, end: start, text: inserted });
  }
  return edits;
}

function editLayout(objects, message, eol) {
  const object = objects[message.id];
  if (!object) return [];
  if (message.kind === "add") return addControl(objects, object, message, eol);

  const fields = describe([object])[0].fields;
  const changes = message.kind === "move"
    ? { Left: message.left, Top: message.top }
    : { [message.field]: message.value };
  const values = {};
  for (const [name, value] of Object.entries(changes)) {
    if (!Object.hasOwn(fields, name)) return [];
    if (name === "Caption" || name === "Text") {
      if (typeof value !== "string" || /[\u0000-\u001f]/.test(value)) return [];
      values[name] = `"${value.replaceAll('"', '""')}"`;
    } else {
      const min = /(?:Width|Height)$/.test(name) ? 1 : -32768;
      if (!integer.test(value) || Number(value) < min || Number(value) > 32767) {
        return [];
      }
      values[name] = String(Number(value));
      // VB saves both fields together when the form uses default twip scaling.
      if (clientSize.includes(name) && (get(object, "ScaleMode") ?? "1") === "1") {
        const scale = name.replace("Client", "Scale");
        const scaleValue = get(object, scale);
        if (scaleValue !== undefined && scaleValue === get(object, name)) {
          values[scale] = values[name];
        }
      }
    }
  }
  return propertyEdits(object, values, eol);
}

function addControl(objects, parent, { type }, eol) {
  if (!canContain(parent) || !Object.hasOwn(sizes, type)) return [];
  const names = new Set(objects.map((object) => object.name.toLowerCase()));
  let suffix = 1;
  while (names.has(`${type}${suffix}`.toLowerCase())) suffix++;
  const name = `${type}${suffix}`;
  const [width, height] = sizes[type];
  const indent = parent.indent + "   ";
  const siblings = objects.filter((object) => object.parent === parent.id);
  const position = 120 * (1 + siblings.length % 8);
  const indexes = objects.map((object) => Number(get(object, "TabIndex")));
  const tabIndex = Math.max(-1, ...indexes.filter(Number.isInteger)) + 1;
  const lines = [`Begin VB.${type} ${name}`];
  const properties = {
    Height: height, Left: position, TabIndex: tabIndex, Top: position, Width: width,
  };
  if (type === "TextBox") properties.Text = '""';
  if (!["TextBox", "PictureBox"].includes(type)) properties.Caption = `"${name}"`;
  for (const [key, value] of Object.entries(properties)) {
    lines.push(`   ${key.padEnd(16)}=   ${value}`);
  }
  lines.push("End");
  const start = parent.end;
  return [{ start, end: start, text: lines.map((line) => indent + line + eol).join("") }];
}

module.exports = { readLayout, describe, editLayout, types: Object.keys(sizes) };
