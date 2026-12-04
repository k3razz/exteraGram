# Python plugins (Windows)

The desktop plugin host is a separate Python 3 process. The C++ application communicates with it over newline-delimited JSON (one JSON object per line).

## Plugin folder

Each plugin lives in its own directory under the configured plugin directory:

```text
plugins/
  example-plugin/
    plugin.json
    main.py
```

Example manifest:

```json
{
  "id": "example-plugin",
  "name": "Example plugin",
  "version": "1.0.0",
  "entrypoint": "main.py",
  "permissions": []
}
```

IDs are limited to 1-64 letters, digits, dots, underscores, and hyphens. The entrypoint must be a relative path resolving to a file inside the plugin directory. Permissions must be a list containing only permissions known to the host:

- `client.read`
- `client.send`
- `ui.notifications`
- `storage.plugin`

Unknown permissions and malformed manifests are rejected. One invalid plugin does not stop the host from trying the remaining plugin directories.

## Minimal plugin

```python
def setup(api):
    api.on("client.started", on_client_started)


def on_client_started(payload):
    print("Client started")
```

The host currently supports registering event callbacks and checking declared permissions. The C++ application does not yet expose production messaging, storage, notification, or settings operations through this API; those are future integration work.

## Protocol

The host emits JSON lines such as:

```json
{"type":"plugin_loaded","plugin":"example-plugin"}
{"type":"ready","protocol":1,"plugins":["example-plugin"]}
```

The C++ process can send:

```json
{"type":"event","event":"client.started","payload":{}}
{"type":"shutdown"}
```

## Security

The permission list is an API-level contract, not an operating-system sandbox. Python plugins can access files, processes, and network resources available to the current user. Do not install untrusted plugins. A restricted worker process, explicit permission-consent UI, and resource limits are required before third-party plugin distribution.
