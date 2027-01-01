"use strict";

const assert = require("node:assert/strict");
const { test } = require("node:test");
const { adapterCommand } = require("./adapter");

const settings = (values) => ({ get: (name) => values[name] });

test("a program of this machine", () => {
  assert.deepEqual(adapterCommand({ program: "a.bas" }, settings({}), "linux"),
    { command: "wfc", args: ["debug", "--dap"] });
});

test("a program of another machine", () => {
  const configuration = {
    program: "/p/P.vbp", connect: "127.0.0.1:4711", tokenFile: "/t",
    send: ["data", "x.txt"],
  };
  const rest = ["--dap", "--connect", "127.0.0.1:4711", "--token-file", "/t",
    "--send", "data", "--send", "x.txt", "/p/P.vbp"];
  assert.deepEqual(adapterCommand(configuration, settings({}), "linux"),
    { command: "wfc-remote", args: rest });
  assert.deepEqual(
    adapterCommand(configuration, settings({ path: "C:/wfc.exe" }), "win32"),
    { command: "C:/wfc.exe", args: ["debug", ...rest] });
  assert.deepEqual(
    adapterCommand(configuration, settings({ remotePath: "/r" }), "win32"),
    { command: "/r", args: rest });
});

test("a program that is on the other machine already", () => {
  assert.deepEqual(
    adapterCommand({ connect: "pc:1", remoteProgram: "C:\\p\\P.vbp" },
      settings({}), "darwin").args,
    ["--dap", "--connect", "pc:1", "--remote-program", "C:\\p\\P.vbp"]);
});
