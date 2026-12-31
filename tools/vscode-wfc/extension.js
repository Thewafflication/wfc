// WFC in VS Code: the debugger (ADR-0013), which starts `wfc debug --dap` and
// speaks the Debug Adapter Protocol with it on stdin and stdout, the form
// editor, and the linter.
"use strict";

const vscode = require("vscode");
const { adapterCommand } = require("./adapter");
const { FormEditor } = require("./form-editor");
const { Linter } = require("./lint");

class WfcAdapterFactory {
  createDebugAdapterDescriptor(session) {
    const { command, args } = adapterCommand(session.configuration,
      vscode.workspace.getConfiguration("wfc"), process.platform);
    return new vscode.DebugAdapterExecutable(command, args);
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
    if (!config.program && !(config.connect && config.remoteProgram)) {
      return vscode.window
        .showInformationMessage("Name a .vbp or .bas file as the program.")
        .then(() => undefined);
    }
    return config;
  }
}

function activate(context) {
  new Linter(vscode).start(context.subscriptions);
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
