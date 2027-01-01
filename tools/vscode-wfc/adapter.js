// The program that serves the Debug Adapter Protocol for a configuration:
// wfc on this machine, or the client of a `wfc debug --listen` elsewhere
// (ADR-0017).
"use strict";

// `settings` is the "wfc" section of the settings, `platform` process.platform.
function adapterCommand(configuration, settings, platform) {
  const wfc = settings.get("path") || "wfc";
  if (!configuration.connect) {
    return { command: wfc, args: ["debug", "--dap"] };
  }
  // wfc itself is a client too. Where it does not run without Wine, the small
  // program wfc-remote is.
  const remote = settings.get("remotePath");
  const command = remote || (platform === "win32" ? wfc : "wfc-remote");
  const args = command === wfc && !remote ? ["debug"] : [];
  args.push("--dap", "--connect", String(configuration.connect));
  if (configuration.tokenFile) args.push("--token-file", configuration.tokenFile);
  for (const item of configuration.send || []) args.push("--send", item);
  if (configuration.remoteProgram) {
    args.push("--remote-program", configuration.remoteProgram);
  }
  if (configuration.program) args.push(configuration.program);
  return { command, args };
}

module.exports = { adapterCommand };
