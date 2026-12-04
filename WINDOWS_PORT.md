# exteraGram for Windows

This repository keeps the Android client intact and develops the Windows edition in the separate `windows/` directory.

## Direction

The Windows edition is a native Windows desktop application for Windows 10 and Windows 11. It is not an Android emulator, a web wrapper, or a repackaged APK.

The Android application is the feature reference. Android-only APIs and UI code must not be copied into the Windows target; platform-independent behavior should be reimplemented behind Windows-side interfaces.

## Staged development

Work is intentionally split into mergeable stages:

1. **Foundation (this branch):** isolate the Windows application, establish its build target, startup project, and architecture/porting rules.
2. **Interface:** implement the desktop layout, navigation, chat list, conversation view, responsive sizing, themes, and settings.
3. **Client core:** add account/session management and a Windows-compatible Telegram transport/client layer. Keep credentials and API keys out of source control.
4. **Feature parity:** port exteraGram-specific settings and behavior in small, testable groups.
5. **Plugin system:** design a permissioned Windows plugin host and SDK; do not assume Android's hooking model can be reused.
6. **Packaging and QA:** installer, updates, logging, crash reporting, accessibility, and Windows 10/11 testing.

Each stage should be committed independently to `dev1` until it is ready to merge.

## Technical baseline

- .NET 10
- WPF desktop shell (native Windows desktop UI)
- MVVM for presentation logic
- Separate projects/layers for application services, client transport, and plugins as those stages are implemented
- No dependency on the Android Gradle build for the Windows app

WPF is selected for a practical Windows 10/11 baseline. The UI can later be replaced or expanded without coupling the client core to XAML.

## Build

On a Windows machine with the .NET 10 SDK:

```powershell
dotnet build windows/ExteraGram.Windows/ExteraGram.Windows.csproj
dotnet run --project windows/ExteraGram.Windows/ExteraGram.Windows.csproj
```

## Current scope

This foundation commit is deliberately not presented as a working messenger. It creates a separately buildable Windows application entry point and documents the boundaries for the next stages. No Telegram connection, login flow, message synchronization, or plugin execution is implemented yet.
