"use strict";

const vscode = require("vscode");
const { readLayout, describe, editLayout, types } = require("./frm-layout");

class FormEditor {
  constructor(extensionUri) {
    this.assets = vscode.Uri.joinPath(extensionUri, "form-editor");
  }

  resolveCustomTextEditor(document, panel) {
    const { webview } = panel;
    webview.options = { enableScripts: true, localResourceRoots: [this.assets] };
    const asset = (name) => webview.asWebviewUri(vscode.Uri.joinPath(this.assets, name));
    webview.html = `<!doctype html>
      <html lang="en"><head>
      <meta charset="utf-8">
      <meta name="viewport" content="width=device-width, initial-scale=1">
      <meta http-equiv="Content-Security-Policy" content="default-src 'none';
        style-src ${webview.cspSource}; script-src ${webview.cspSource}">
      <link rel="stylesheet" href="${asset("editor.css")}">
      <script src="${asset("editor.js")}" defer></script>
      <title>WFC Form Editor</title></head><body>
        <header>
          <label>Control <select id="type"></select></label>
          <button id="add" type="button">Add control</button>
          <button id="source" type="button">Open source</button>
        </header>
        <p id="status" role="status" hidden></p>
        <main>
          <section id="workspace" aria-label="Form layout">
            <div id="form"><div id="title"></div><div id="canvas"></div></div>
          </section>
          <aside>
            <label for="selection">Form and controls</label>
            <select id="selection"></select>
            <h2>Properties <small>(twips)</small></h2>
            <div id="properties"></div>
          </aside>
        </main>
      </body></html>`;

    const refresh = (selection) => {
      const version = document.version;
      let objects = [];
      let error;
      try {
        objects = describe(readLayout(document.getText()));
      } catch (failure) {
        error = failure.message;
      }
      return webview.postMessage({
        kind: "layout", version, objects, types, error, selection,
      });
    };
    let applying = false;
    const messages = webview.onDidReceiveMessage(async (message) => {
      if (message.kind === "ready") {
        await refresh();
        return;
      }
      if (message.kind === "source") {
        await vscode.commands.executeCommand("vscode.openWith", document.uri,
          "default", vscode.ViewColumn.Beside);
        return;
      }
      if (applying) return;
      if (message.version !== document.version) {
        await refresh();
        return;
      }
      if (!["change", "move", "add"].includes(message.kind)) return;
      applying = true;
      try {
        const eol = document.eol === vscode.EndOfLine.CRLF ? "\r\n" : "\n";
        const objects = readLayout(document.getText());
        const edits = editLayout(objects, message, eol);
        if (!edits.length) throw new Error("Enter a supported value for this property.");
        const edit = new vscode.WorkspaceEdit();
        for (const { start, end, text } of edits) {
          const range = new vscode.Range(document.positionAt(start), document.positionAt(end));
          edit.replace(document.uri, range, text);
        }
        if (!await vscode.workspace.applyEdit(edit)) {
          throw new Error("VS Code could not apply the form edit.");
        }
        const selection = message.kind === "add"
          ? objects.filter((object) => object.afterBegin <= edits[0].start).length
          : message.id;
        await refresh(selection);
      } catch (failure) {
        await refresh();
        await webview.postMessage({ kind: "error", error: failure.message });
      } finally {
        applying = false;
      }
    });
    const changes = vscode.workspace.onDidChangeTextDocument((event) => {
      if (event.document === document && event.contentChanges.length && !applying) {
        void refresh();
      }
    });
    panel.onDidDispose(() => {
      changes.dispose();
      messages.dispose();
    });
  }
}

module.exports = { FormEditor };
