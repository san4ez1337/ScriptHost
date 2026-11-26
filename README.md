# ScriptHost

**Native ActiveX Script Host written in pure C for Windows x64.**

ScriptHost is a native Windows application designed to host the Microsoft JScript engine using the Windows Active Scripting API.

## Features

- COM initialization and management.
- JScript Engine instantiation through `CoCreateInstance`.
- Custom `IActiveScriptSite` implementation.
- `IActiveScriptParse64` interface integration.
- JavaScript expression execution.
- Retrieving execution results through `VARIANT`.
- COM resource lifecycle management.

## Technology Stack

| Component | Technology |
|---|---|
| Language | C |
| Platform | Windows x64 |
| Compiler | LLVM Clang (`clang-cl`) |
| Build environment | Visual Studio Build Tools |
| API | Windows COM / Active Scripting |
| Script Engine | Microsoft JScript |

## Dependencies

### Development tools

- Windows 10/11 SDK
- Visual Studio Build Tools
- LLVM Clang

### Windows libraries

- `Ole32.lib`
- `OleAut32.lib`

### System components

- COM
- Windows Active Scripting API
- Microsoft JScript Engine (`jscript.dll`)

No third-party libraries are currently required.

## Building

Clone the repository:

```powershell
git clone <repository-url>
cd ScriptHost
```

Run the build script:

```powershell
.\build.bat
```

The executable will be generated at:

```text
build/ScriptHost.exe
```

Note: `build.bat` currently contains machine-specific paths to LLVM and Visual Studio Build Tools. Adjust them if your installation differs.

## Running

```powershell
.\build\ScriptHost.exe
```

The current version executes a test JavaScript expression:

```javascript
10 + 20
```

Expected result:

```text
[RESULT] 30
```

## Project Structure

```text
ScriptHost/
├── .vscode/
├── build/
├── include/
├── src/
├── tests/
├── scripts/
├── build.bat
├── README.md
└── .gitignore
```

## Development Status

**Current version: 0.2 — Early Development**

Implemented:

- COM initialization.
- JScript Engine creation.
- Script Site implementation.
- JavaScript expression execution.

Planned:

- Custom `IDispatch` host objects.
- `App.Log()` functionality.
- JavaScript file execution.
- Improved exception handling.
- Portable build configuration.
- Automated tests.

## Limitations

ScriptHost currently uses the legacy Microsoft JScript engine.

It is not a Node.js or modern ECMAScript runtime.

Untrusted scripts should not be executed. The current implementation does not provide a security sandbox.
