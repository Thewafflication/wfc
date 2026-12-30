// What vb6lint, WFC's linter, says about Visual Basic files, as problems of
// VS Code: when a file is opened and each time it is saved.
"use strict";

const { execFile } = require("child_process");
const path = require("path");

// vb6lint is beside wfc in an installation; the setting names another one.
function lintProgram(settings) {
  const chosen = settings.get("lint.path");
  if (chosen) return chosen;
  const wfc = settings.get("path") || "wfc";
  return path.isAbsolute(wfc)
    ? path.join(path.dirname(wfc), "vb6lint.exe")
    : "vb6lint";
}

// The findings in the output of `vb6lint --json`, with places from 0.
function parseFindings(output) {
  let findings;
  try {
    findings = JSON.parse(output);
  } catch {
    return [];
  }
  if (!Array.isArray(findings)) return [];
  return findings.map((finding) => ({
    line: Math.max(0, finding.line - 1),
    from: Math.max(0, finding.column - 1),
    to: Math.max(0, finding.column - 1) + Math.max(1, finding.length || 1),
    severity: finding.severity,
    rule: finding.rule,
    message: finding.message,
  }));
}

class Linter {
  constructor(vscode) {
    this.vscode = vscode;
    this.problems = vscode.languages.createDiagnosticCollection("vb6lint");
    this.told = false;
  }

  start(subscriptions) {
    const { workspace } = this.vscode;
    subscriptions.push(
      this.problems,
      workspace.onDidOpenTextDocument((file) => this.check(file)),
      workspace.onDidSaveTextDocument((file) => this.check(file)),
      workspace.onDidCloseTextDocument((file) => this.problems.delete(file.uri))
    );
    workspace.textDocuments.forEach((file) => this.check(file));
  }

  check(file) {
    const { vscode } = this;
    if (file.languageId !== "vb" || file.uri.scheme !== "file") return;
    if (!/\.(bas|cls|frm|ctl|pag|dob)$/i.test(file.fileName)) return;
    const settings = vscode.workspace.getConfiguration("wfc", file.uri);
    if (!settings.get("lint.enabled")) {
      this.problems.delete(file.uri);
      return;
    }
    const version = file.version;
    execFile(
      lintProgram(settings),
      ["--json", file.fileName],
      { timeout: 30000, windowsHide: true, maxBuffer: 16 * 1024 * 1024 },
      (error, output) => {
        if (error && error.code === "ENOENT") {
          if (!this.told) {
            this.told = true;
            vscode.window.showInformationMessage(
              "vb6lint was not found. Install WFC, or set wfc.lint.path."
            );
          }
          return;
        }
        // The text has changed since: its own check follows.
        if (file.isClosed || file.version !== version) return;
        this.problems.set(file.uri, this.diagnostics(output));
      }
    );
  }

  diagnostics(output) {
    const { vscode } = this;
    const severities = {
      error: vscode.DiagnosticSeverity.Error,
      warning: vscode.DiagnosticSeverity.Warning,
      hint: vscode.DiagnosticSeverity.Hint,
    };
    return parseFindings(output).map((finding) => {
      const problem = new vscode.Diagnostic(
        new vscode.Range(finding.line, finding.from, finding.line, finding.to),
        finding.message,
        severities[finding.severity] ?? vscode.DiagnosticSeverity.Information
      );
      problem.source = "vb6lint";
      problem.code = finding.rule;
      return problem;
    });
  }
}

module.exports = { Linter, lintProgram, parseFindings };
