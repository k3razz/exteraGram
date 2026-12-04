# Windows edition

Native Windows desktop client built with C++20 and Qt 6, using CMake and following Telegram Desktop's desktop architecture.

## Source layout

- `src/` — Qt application shell and C++ services, including persistent appearance settings, account metadata storage, asynchronous TDLib JSON client, and Windows DPAPI secret storage.
- `tests/WindowsSecretStoreTests.cpp` — per-user protected-secret roundtrip test.
- `tests/TdLibClientTests.cpp` — login input validation tests.
- `tests/AccountStoreTests.cpp` — account persistence, validation, and switching tests.
- `plugins/host/plugin_host.py` — Python plugin process and JSON-lines protocol.
- `plugins/tests/` — unit tests for plugin manifest validation and loading.
- `src/MapPolicy.*` and `src/LocationPreviewWidget.*` — location coordinates without loading map content.
- Root `CMakeLists.txt` — application build target and CTest registration.

The Android exteraGram project remains the feature reference. See [the porting plan](../WINDOWS_PORT.md) for architecture, feature-parity requirements, build instructions, and roadmap.

The Windows edition intentionally does not load map tiles, Google Maps, static map images, or embedded map pages. Location messages can still display coordinates and an optional text address. The TDLib transport is implemented as a runtime-loaded `tdjson` client, but it is not yet connected to the visible login UI or chat views. A matching `tdjson.dll`, your own Telegram API ID/hash, and a protected database key are required at runtime. `WindowsSecretStore` protects small per-account secrets with Windows DPAPI and stores only the encrypted blob in an atomically replaced file. Secret filenames are derived from SHA-256 account-ID hashes; plaintext keys are not written to the account metadata JSON. The store is not yet wired into an account-session manager or the login UI. The current window and plugin host remain scaffolding, and production plugin isolation is not implemented. The account store persists account IDs, display names, phone labels, Telegram user IDs, and the active-account selection; it deliberately does not store authentication keys or tokens.

## Telegram client core

`TdLibClient` wraps TDLib's asynchronous JSON C interface in a dedicated `QThread`. It loads `tdjson` at runtime and handles authorization states for initial parameters, phone number, code, email address/code, two-step verification password, registration, and ready/closed states. It also exposes logout and client shutdown requests. Incoming TDLib updates and errors are surfaced as Qt signals.

To use it, provide a `TdLibConfiguration` with a valid API ID/hash, per-account database and files directories, a database encryption key, and the path/name of the TDLib JSON library. Obtain application credentials through Telegram's official developer portal; never commit them to source control. TDLib's database key must come from a future Windows DPAPI-backed credential provider; the current account metadata JSON is not a place to store it. TDLib is distributed under the Boost Software License, and its license/attribution must accompany any bundled binary.

The adapter has unit coverage for phone-number and authentication-code input validation. It has not yet been exercised against a real TDLib binary or Telegram account.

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

The Windows CI workflow builds the Qt application and runs the C++ tests with CTest, including a DPAPI roundtrip test on the Windows runner. TDLib is loaded dynamically, so CI can compile the adapter without bundling the TDLib binary.

**Security note:** this validation prevents malformed manifests and path traversal through the declared entrypoint. It does not sandbox Python code. Loaded plugins still execute with the current user's OS permissions; only install plugins you trust.
