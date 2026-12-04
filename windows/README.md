# Windows edition

Native Windows desktop client built with C++20 and Qt 6, using CMake and following Telegram Desktop's desktop architecture.

## Source layout

- `src/` — Qt application shell and C++ services, including persistent appearance settings and the account metadata store.
- `tests/AccountStoreTests.cpp` — account persistence, validation, and switching tests.
- `plugins/host/plugin_host.py` — Python plugin process and JSON-lines protocol.
- `plugins/tests/` — unit tests for plugin manifest validation and loading.
- `src/MapPolicy.*` and `src/LocationPreviewWidget.*` — location coordinates without loading map content.
- Root `CMakeLists.txt` — application build target and CTest registration.

The Android exteraGram project remains the feature reference. See [the porting plan](../WINDOWS_PORT.md) for architecture, feature-parity requirements, build instructions, and roadmap.

The Windows edition intentionally does not load map tiles, Google Maps, static map images, or embedded map pages. Location messages can still display coordinates and an optional text address. The current window and plugin host are scaffolding only; Telegram connectivity and production plugin isolation are not implemented yet. The account store persists account IDs, display names, phone labels, Telegram user IDs, and the active-account selection; it deliberately does not store authentication keys or tokens.

## Plugin host checks

Plugin manifests are validated before import: plugin IDs and entrypoint paths are checked, permission declarations must be a list of known permission names, and entrypoints must resolve to files inside the plugin's own directory. A broken plugin is reported without preventing other plugin folders from loading.

Run the Python tests from the repository root:

```powershell
$env:PYTHONPATH = "windows/plugins/host"
python -m unittest discover -s windows/plugins/tests -p "test_plugin_host.py" -v
```

When Python 3 is found by CMake, the same suite is registered as `PythonPluginHostTests` and can be run with `ctest --test-dir build -C Release --output-on-failure`.

## Account metadata store

`AccountStore` saves account metadata as versioned JSON using `QSaveFile` for atomic replacement. It validates entries, rejects duplicate IDs and invalid active-account references, and supports adding, removing, and switching accounts. The storage currently contains metadata only: Telegram authorization keys and tokens are intentionally excluded until a Windows-protected credential backend is implemented.

The Windows CI workflow builds the Qt application and runs the C++ tests with CTest.

**Security note:** this validation prevents malformed manifests and path traversal through the declared entrypoint. It does not sandbox Python code. Loaded plugins still execute with the current user's OS permissions; only install plugins you trust.
