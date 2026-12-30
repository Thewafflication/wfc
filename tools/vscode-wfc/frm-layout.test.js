"use strict";

const assert = require("node:assert/strict");
const { readFileSync } = require("node:fs");
const { join } = require("node:path");
const { test } = require("node:test");
const { readLayout, describe, editLayout } = require("./frm-layout");

const fixture = readFileSync(join(__dirname, "../wfc-editor/tests/vb6proj/fixtures/Form1.frm"), "utf8");

function edit(source, message) {
  const eol = source.includes("\r\n") ? "\r\n" : "\n";
  const ranges = editLayout(readLayout(source), message, eol);
  return ranges.sort((a, b) => b.start - a.start).reduce((text, range) =>
    text.slice(0, range.start) + range.text + text.slice(range.end), source);
}

for (const eol of ["\n", "\r\n"]) {
  test(`moving a nested control preserves all other source (${JSON.stringify(eol)})`, () => {
    const source = fixture.replace(/\r?\n/g, eol);
    const objects = describe(readLayout(source));
    const list = objects.find((object) => object.name === "List1");
    assert.equal(objects[list.parent].name, "Frame1");
    assert.equal(objects.filter(({ name }) => /^Option1\([01]\)$/.test(name)).length, 2);
    const result = edit(source, { kind: "move", id: list.id, left: 150, top: 210 });
    const listStart = source.indexOf("Begin VB.ListBox");
    const listEnd = source.indexOf("End", listStart);
    const layout = source.slice(listStart, listEnd)
      .replace(/(Left\s*=\s*)120/, "$1150")
      .replace(/(Top\s*=\s*)240/, "$1210");
    assert.equal(result, source.slice(0, listStart) + layout + source.slice(listEnd));
  });
}

test("editing the form preserves inline comments and updates its default scale", () => {
  const source = fixture.replace(/("Sample")/, "$1  'caption");
  const caption = edit(source, { kind: "change", id: 0, field: "Caption", value: 'A "quote"' });
  assert.equal(caption, source.replace('"Sample"', '"A ""quote"""'));
  const result = edit(caption, { kind: "change", id: 0, field: "ClientWidth", value: "4800" });
  assert.equal(result, caption.replace(/((?:Client|Scale)Width\s*=\s*)4680/g, "$14800"));
});

test("adding inside a frame keeps resource-backed properties and event code", () => {
  const frame = readLayout(fixture).find(({ name }) => name === "Frame1");
  const result = edit(fixture, { kind: "add", id: frame.id, type: "Label" });
  const newObjects = describe(readLayout(result));
  const label = newObjects.find(({ name }) => name === "Label2");
  assert.equal(label.parent, frame.id);
  assert.equal(label.fields.Caption, "Label2");
  const resource = newObjects.find(({ name }) => name === "Label1");
  assert.equal(resource.resourceLabel, true);
  assert.equal(edit(result, { kind: "change", id: resource.id, field: "Caption", value: "new" }),
    result);
  assert.equal(result.slice(result.indexOf("Attribute VB_Name")),
    fixture.slice(fixture.indexOf("Attribute VB_Name")));
});

test("rejects incomplete headers and invalid dimensions", () => {
  assert.throws(() => readLayout("VERSION 5.00\nBegin VB.Form F\n"));
  assert.equal(edit(fixture, { kind: "change", id: 0, field: "ClientWidth", value: "-1" }),
    fixture);
});
