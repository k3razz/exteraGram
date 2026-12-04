# Windows edition

Native Windows desktop client built with C++20 and Qt 6, using CMake and following Telegram Desktop's desktop architecture.

## Source layout

- `src/` — Qt application shell and C++ services, including persistent appearance settings, account metadata storage, asynchronous TDLib JSON client, Windows DPAPI secret storage, Telegram login dialog, and saved-session restoration.
- `tests/WindowsSecretStoreTests.cpp` — per-user protected-secret roundtrip test.
- `tests/TdLibClientTests.cpp` — login input validation tests.
- `tests/AccountStoreTests.cpp` — account persistence, validation, and switching tests.
- `plugins/host/plugin_host.py` — Python plugin process and JSON-lines protocol.
- `plugins/tests/` — unit tests for plugin manifest validation and loading.
- `src/MapPolicy.*` and `src/LocationPreviewWidget.*` — location coordinates without loading map content.
- Root `CMakeLists.txt` — application build target and CTest registration.

The Android exteraGram project remains the feature reference. See [the porting plan](../WINDOWS_PORT.md) for architecture, feature-parity requirements, build instructions, and roadmap.

The Windows edition intentionally does not load map tiles, Google Maps, static map images, or embedded map pages. Location messages can still display coordinates and an optional text address. The TDLib transport is loaded at runtime as `tdjson.dll`; a matching TDLib binary and your own Telegram API ID/hash are required. The account login dialog drives Telegram's phone, code, email, two-step password, and registration authorization states. It generates a per-account database key and protects the key together with the API credentials using Windows DPAPI. Account metadata is stored separately from those protected settings.

At startup the app attempts to restore each saved account by loading its DPAPI-protected settings and starting a TDLib client for its own database/files directories. Multiple saved sessions are started independently; the Accounts menu lets you switch the selected account, and the selected account name is shown in the sidebar. Account removal is not implemented yet. Session restoration has not yet been tested against a real TDLib binary or Telegram account. The chat list loads TDLib's main chat list and requests additional batches when the user scrolls near the bottom, opens a selected chat's recent history, and sends plain-text messages. The composer also supports attaching local files: readable JPEG/PNG/WebP images up to 10 MB are sent as photos; video and audio files are sent using their native TDLib message types; other files are sent as documents. Incoming photo previews are downloaded asynchronously and displayed in the message list, with downloaded paths cached while navigating chats. Video and audio files can be sent as native Telegram media and received media can be downloaded on double-click and opened with the Windows default application; inline playback is not implemented. Older chat history can be loaded in additional pages, and the main chat list follows TDLib chat-position updates. Contacts, groups, channels, and notifications are not implemented yet. Received photos are downloaded for previews; received documents, videos, and audio files are downloaded only after a user double-clicks their message and then opened with the Windows default application. The media path has not yet been built or tested against a real TDLib runtime/account. Production plugin isolation is also not implemented.

## Telegram client core

`TdLibClient` wraps TDLib's asynchronous JSON C interface in a dedicated `QThread`. It loads `tdjson` at runtime and handles authorization states for initial parameters, phone number, code, email address/code, two-step verification password, registration, and ready/closed states. It exposes `getMe` after authorization, logout, and client shutdown requests. Incoming TDLib updates and errors are surfaced as Qt signals. The database key is zeroed in the adapter after TDLib parameters are sent and again during destruction.

Use **Accounts → Add Telegram account** to start the authorization dialog. The dialog asks locally for your Telegram API ID/hash; these values are not embedded in source code or sent to this repository. Obtain application credentials through Telegram's official developer portal. The generated database key and API credentials are stored in a DPAPI-protected per-account blob under the current Windows user. TDLib is distributed under the Boost Software License, and its license/attribution must accompany any bundled binary.

The adapter has unit coverage for phone-number and authentication-code input validation. The desktop UI consumes TDLib chat/history/message responses, uploads photos/documents through inputFileLocal, and requests photo downloads through downloadFile/updateFile. These paths have not yet been exercised against a real TDLib binary or Telegram account.

## Plugin host checks

Plugin manifests are validated before import: plugin IDs and entrypoint paths are checked, permission declarations must be a list of known permission names, and entrypoints must resolve to files inside the plugin's own directory. A broken plugin is reported without preventing other plugin folders from loading.

Run the Python tests from the repository root:

```powershell
$env:PYTHONPATH = "windows/plugins/host"
python -m unittest discover -s windows/plugins/tests -p "test_plugin_host.py" -v
```

When Python 3 is found by CMake, the same suite is registered as `PythonPluginHostTests` and can be run with `ctest --test-dir build -C Release --output-on-failure`.

## Account metadata store

`AccountStore` saves account metadata as versioned JSON using `QSaveFile` for atomic replacement. It validates entries, rejects duplicate IDs and invalid active-account references, and supports adding, removing, and switching accounts. It deliberately excludes Telegram authorization keys and tokens; API credentials and the TDLib database key are stored separately through `WindowsSecretStore`.

## CI

The `.github/workflows/windows-build.yml` workflow runs **only** through the GitHub Actions **Run workflow** button (`workflow_dispatch`). Pushes and pull requests do not start it. It builds the Qt application and runs CTest on Windows, including a DPAPI roundtrip test on the Windows runner. TDLib is loaded dynamically, so CI can compile the adapter without bundling the TDLib binary.

**Security note:** plugin permission checks are not an OS sandbox. Python plugins currently execute with the host user's operating-system permissions; only install plugins you trust.
