# Security

## Report a vulnerability

Please use GitHub Security Advisories (private vulnerability reporting) on the
repository. Do not open a public issue for:

- memory-safety bugs in the TSF/bridge DLLs;
- installer privilege or path issues;
- API key exposure;
- chat/IRC injection or privacy issues.

Include the version, Windows build, reproduction steps, and whether the issue
affects the desktop app, `meow-tsf.dll`, `meow-bridge.dll`, or the installer.

## Scope

- The app is local-first; API calls only happen after a user configures an
  endpoint and clicks a suggestion/reminder action.
- Chat messages are sent only after the user connects to Libera and sends.
- Libera SASL passwords are held in memory for the current connection only and
  are not written to settings, logs, or the installer. Guest mode is available
  when the network allows it.
- API keys are stored in the WebView local profile on the user's machine.
