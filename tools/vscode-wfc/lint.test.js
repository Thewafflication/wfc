"use strict";

const assert = require("node:assert/strict");
const path = require("node:path");
const { test } = require("node:test");
const { Linter, lintProgram, parseFindings } = require("./lint");

const settings = (values) => ({ get: (name) => values[name] });
const output = JSON.stringify([
  { file: "A.bas", line: 6, column: 9, length: 6, severity: "warning",
    rule: "unused-variable", message: "The variable 'x' is never used." },
  { file: "A.bas", line: 1, column: 1, length: 0, severity: "error",
    rule: "syntax", message: "Broken." },
]);

test("vb6lint is found by the setting, beside wfc, or on PATH", () => {
  assert.equal(lintProgram(settings({ "lint.path": "D:/l.exe" })), "D:/l.exe");
  const wfc = path.resolve("bin", "wfc.exe");
  assert.equal(lintProgram(settings({ path: wfc })),
    path.join(path.dirname(wfc), "vb6lint.exe"));
  assert.equal(lintProgram(settings({ path: "wfc" })), "vb6lint");
});

test("places count from 0 and have a width", () => {
  const found = parseFindings(output);
  assert.deepEqual([found[0].line, found[0].from, found[0].to], [5, 8, 14]);
  assert.deepEqual([found[1].line, found[1].from, found[1].to], [0, 0, 1]);
});

test("output that is not JSON gives no problems", () => {
  assert.deepEqual(parseFindings("vb6lint: cannot read A.bas"), []);
});

test("findings become diagnostics with their rule", () => {
  const vscode = {
    languages: { createDiagnosticCollection: () => ({}) },
    DiagnosticSeverity: { Error: 0, Warning: 1, Information: 2, Hint: 3 },
    Range: class { constructor(...at) { this.at = at; } },
    Diagnostic: class {
      constructor(range, message, severity) {
        Object.assign(this, { range, message, severity });
      }
    },
  };
  const found = new Linter(vscode).diagnostics(output);
  assert.equal(found[0].code, "unused-variable");
  assert.equal(found[0].severity, 1);
  assert.deepEqual(found[0].range.at, [5, 8, 5, 14]);
  assert.equal(found[1].severity, 0);
});
