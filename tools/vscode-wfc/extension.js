// The WFC debugger for VS Code (ADR-0013): starts `wfc debug --dap`, which
// speaks the Debug Adapter Protocol on stdin and stdout.
"use strict";

const vscode = require("vscode");
const { FormEditor } = require("./form-editor");

class WfcAdapterFactory {
  createDebugAdapterDescriptor() {
    const wfc = vscode.workspace.getConfiguration("wfc").get("path") || "wfc";
    return new vscode.DebugAdapterExecutable(wfc, ["debug", "--dap"]);
  }
}

class WfcConfigurationProvider {
  // F5 with no launch.json debugs the open .vbp/.bas file.
  resolveDebugConfiguration(folder, config) {
    if (!config.type && !config.request && !config.name) {
      const editor = vscode.window.activeTextEditor;
      if (editor) {
        config.type = "wfc";
        config.name = "Debug with wfc";
        config.request = "launch";
        config.program = editor.document.fileName;
      }
    }
    if (!config.program) {
      return vscode.window
        .showInformationMessage("Name a .vbp or .bas file as the program.")
        .then(() => undefined);
    }
    return config;
  }
}

function activate(context) {
  context.subscriptions.push(
    vscode.window.registerCustomEditorProvider(
      "wfc.formEditor",
      new FormEditor(context.extensionUri)
    ),
    vscode.debug.registerDebugAdapterDescriptorFactory(
      "wfc",
      new WfcAdapterFactory()
    ),
    vscode.debug.registerDebugConfigurationProvider(
      "wfc",
      new WfcConfigurationProvider()
    )
  );
}

function deactivate() {}

module.exports = { activate, deactivate };
