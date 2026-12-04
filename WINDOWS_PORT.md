# exteraGram for Windows

The Windows edition is a native C++ desktop client for Windows 10/11. It is developed in the separate `windows/` directory; the Android application remains intact and is the feature reference.

## Source projects and implementation rules

- [Telegram Desktop](https://github.com/telegramdesktop/tdesktop) is the desktop architecture and UX reference. Follow its CMake-based C++/Qt structure, native desktop interaction patterns, account/chat navigation, theming, media handling, and platform abstractions.
- [exteraGram Android](https://github.com/exteraSquad/exteraGram) is the feature-parity reference. Preserve exteraGram-specific behavior instead of silently dropping it during the port.
- [exteraGram Python SDK](https://github.com/exteraSquad/exteraGram/tree/main/plugins-pysdk) is the plugin API reference. Reimplement its useful plugin lifecycle and SDK concepts for desktop; Android/Chaquopy-specific glue is not portable.
- Keep upstream copyright notices, license texts, and attribution. Review GPL-3.0 and the additional exteraGram terms before redistributing binaries or modified source.

## Technology

- **C++20 + Qt 6 Widgets** for the Windows desktop application.
- **TDLib JSON interface** as the Telegram networking and authorization engine, loaded dynamically as `tdjson` so its runtime binary can be packaged separately.
- **CMake** for configuration and builds, following Telegram Desktop's build-system approach.
- **Python 3** for the plugin runtime, launched as a separate process via newline-delimited JSON messages.
- The C++ client owns UI, Telegram networking/session state, storage, and OS integration. Python plugins interact through a versioned, documented API rather than direct C++ memory access or Android method hooks. Location features must not load map tiles, static-map images, embedded web maps, Google Maps SDKs, or any other map provider. Keep coordinate sharing and textual address details; render a local placeholder instead of map imagery.

The initial Python host is a protocol scaffold. Its permission declarations are API-level checks, not a security sandbox: Python plugins currently execute with the host user's operating-system permissions. Do not load untrusted plugins. A hardened isolated worker and explicit user-consent UI are required before third-party plugin distribution.

## Feature parity principles

The Android client is not being replaced. Its feature set must be inventoried and mapped to desktop implementations. Preserve at least these exteraGram feature groups:

- Python plugins, plugin SDK, plugin settings, and lifecycle.
- Extra chat and interface customization.
- Material You-inspired themes, icon packs, and alternate app icons where desktop equivalents make sense.
- Existing Telegram client behavior inherited from the Android base, reimplemented using the desktop client core.

Android-only APIs, Java/Kotlin UI code, and Chaquopy-specific integration must not be copied as-is. Recreate their behavior behind platform-independent C++ interfaces. Every feature should have a parity status (not started, in progress, implemented, tested) and a regression test where practical.

## Current Windows source layout

- `CMakeLists.txt` — root CMake project and Qt target.
- `windows/src/` — C++/Qt application, account metadata store, TDLib client, DPAPI secret store, Telegram login dialog, saved-session startup, Python process bridge, and map-free location presentation.
- `windows/plugins/host/plugin_host.py` — Python JSON-lines plugin host.
- `windows/plugins/` — Python plugin host, example plugin, and host tests.

## Build

Requirements: Windows 10/11, CMake 3.25+, a C++20 compiler (Visual Studio 2022 recommended), Qt 6.5+ Widgets, and Python 3 for the plugin host.

```powershell
cmake -S . -B build -DCMAKE_PREFIX_PATH="C:/Qt/6.x.x/msvc2022_64"
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

The Qt path must match the Qt version and compiler kit installed on the machine. The Windows target intentionally links only Qt Widgets; do not add Qt WebEngine, Google Maps SDKs, map tile clients, or static-map APIs.

## Staged roadmap

1. **Desktop foundation:** C++20, Qt 6, CMake, app entry point, and desktop window shell — scaffold in place.
2. **Client core:** TDLib JSON transport, authorization-state handling, local Telegram login dialog, DPAPI-protected API credentials/database key, and startup restoration for saved account sessions are implemented in source. Live main chat-list loading, recent chat history, incoming message updates, plain-text sending, local photo/document uploads, and incoming photo-preview downloads are wired to the Qt UI. Message history pagination and main-chat ordering based on TDLib positions are now wired. Video/audio files use native TDLib message content types and can be downloaded/opened on demand. Next: verify against a real TDLib runtime, add account removal, inline media playback, contacts, groups, channels, and chat-list pagination.
3. **Desktop UX:** replace placeholder chat list and conversation with live Telegram data; add message composer, context menus, notifications, keyboard shortcuts, themes, and settings.
4. **exteraGram parity:** inventory Android features and port them in small tested groups, including all plugin-related capabilities that can be safely expressed through the desktop API.
5. **Plugin ecosystem:** stable Python SDK, manifests, permissions, settings UI, lifecycle, logging, compatibility checks, and process isolation.
6. **Packaging and QA:** Windows 10/11 CI, installer/portable package, updates, crash reporting, accessibility, and regression testing.

Each stage is committed independently to `dev1`. The login UI, per-account DPAPI protection, and startup session restoration are implemented in source but have not yet been tested against a real TDLib runtime or Telegram account. The live chat, text, and basic media flows are implemented in source but have not yet been compiled or tested against a real TDLib runtime/account. Inline video/audio playback, chat-list pagination, contacts/groups/channels, and the production plugin sandbox remain outstanding. Documents and received audio/video files are downloaded on explicit user request and opened through the OS default handler.

## CI behavior

`.github/workflows/windows-build.yml` is configured with only `workflow_dispatch`. Pushes and pull requests do not trigger the Windows build; start it manually from GitHub Actions.
