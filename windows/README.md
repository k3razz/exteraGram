# Windows edition

Native Windows desktop client built with C++20 and Qt 6, using CMake and following Telegram Desktop's desktop architecture.

## Source layout

- `src/` — Qt application shell and C++ services.
- `plugins/host/plugin_host.py` — Python plugin process and JSON-lines protocol.
- Root `CMakeLists.txt` — application build target.

The Android exteraGram project remains the feature reference. See [the porting plan](../WINDOWS_PORT.md) for architecture, feature-parity requirements, build instructions, and roadmap.

The current window and plugin host are scaffolding only. Telegram connectivity and production plugin isolation are not implemented yet.
