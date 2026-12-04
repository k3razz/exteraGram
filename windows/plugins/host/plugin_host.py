#!/usr/bin/env python3
"""JSON-lines plugin host for the Windows desktop client.

Plugins are trusted Python code and run with the host user's OS permissions.
The permission list is an API contract, NOT an operating-system sandbox.
"""
from __future__ import annotations

import importlib.util
import json
import re
import sys
import traceback
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any, Callable

PROTOCOL_VERSION = 1
ALLOWED_PERMISSIONS = {
    "client.read",
    "client.send",
    "ui.notifications",
    "storage.plugin",
}
PLUGIN_ID_PATTERN = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._-]{0,63}$")


@dataclass
class PluginContext:
    plugin_id: str
    permissions: set[str]
    handlers: dict[str, list[Callable[[dict[str, Any]], Any]]] = field(
        default_factory=dict
    )

    def require(self, permission: str) -> None:
        if permission not in self.permissions:
            raise PermissionError(f"Plugin {self.plugin_id!r} lacks {permission!r}")

    def on(self, event: str, callback: Callable[[dict[str, Any]], Any]) -> None:
        if not isinstance(event, str) or not event.strip():
            raise ValueError("Event name must be a non-empty string")
        if not callable(callback):
            raise TypeError("Event handler must be callable")
        self.handlers.setdefault(event, []).append(callback)


class PluginAPI:
    def __init__(self, context: PluginContext) -> None:
        self._context = context

    def on(self, event: str, callback: Callable[[dict[str, Any]], Any]) -> None:
        self._context.on(event, callback)

    def require_permission(self, permission: str) -> None:
        self._context.require(permission)


class PluginHost:
    def __init__(self, plugin_dir: Path) -> None:
        self.plugin_dir = plugin_dir
        self.plugins: dict[str, PluginContext] = {}

    def load_all(self) -> list[str]:
        loaded: list[str] = []
        if not self.plugin_dir.exists():
            return loaded
        for manifest_path in sorted(self.plugin_dir.glob("*/plugin.json")):
            try:
                self.load(manifest_path)
                loaded.append(manifest_path.parent.name)
            except Exception as error:
                self.emit({
                    "type": "plugin_error",
                    "plugin": manifest_path.parent.name,
                    "error": str(error),
                })
        return loaded

    @staticmethod
    def _read_manifest(manifest_path: Path) -> tuple[dict[str, Any], str, str, set[str]]:
        try:
            manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        except (OSError, json.JSONDecodeError) as error:
            raise ValueError(f"Cannot read plugin manifest: {error}") from error
        if not isinstance(manifest, dict):
            raise ValueError("plugin.json must contain a JSON object")

        plugin_id = manifest.get("id")
        if not isinstance(plugin_id, str) or not PLUGIN_ID_PATTERN.fullmatch(plugin_id):
            raise ValueError("Plugin id must be 1-64 safe characters (letters, digits, '.', '_' or '-')")

        entrypoint = manifest.get("entrypoint", "main.py")
        if not isinstance(entrypoint, str) or not entrypoint.strip():
            raise ValueError("Plugin entrypoint must be a non-empty relative path")
        if Path(entrypoint).is_absolute():
            raise ValueError("Plugin entrypoint must be relative")

        raw_permissions = manifest.get("permissions", [])
        if not isinstance(raw_permissions, list) or any(
            not isinstance(permission, str) for permission in raw_permissions
        ):
            raise ValueError("Plugin permissions must be a list of strings")
        permissions = set(raw_permissions)
        unknown = permissions - ALLOWED_PERMISSIONS
        if unknown:
            raise ValueError(f"Unknown permissions: {sorted(unknown)}")
        return manifest, plugin_id, entrypoint, permissions

    def load(self, manifest_path: Path) -> None:
        _, plugin_id, entrypoint, permissions = self._read_manifest(manifest_path)
        plugin_root = manifest_path.parent.resolve()
        entry_path = (plugin_root / entrypoint).resolve()
        if plugin_root not in entry_path.parents or not entry_path.is_file():
            raise ValueError("Plugin entrypoint must be a file inside its plugin directory")
        if plugin_id in self.plugins:
            raise ValueError(f"Duplicate plugin id: {plugin_id}")

        module_name = f"exteragram_plugin_{plugin_id}"
        spec = importlib.util.spec_from_file_location(module_name, entry_path)
        if spec is None or spec.loader is None:
            raise ImportError(f"Cannot import {entry_path}")
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)

        context = PluginContext(plugin_id, permissions)
        setup = getattr(module, "setup", None)
        if not callable(setup):
            raise ValueError("Plugin must define setup(api)")
        setup(PluginAPI(context))
        self.plugins[plugin_id] = context
        self.emit({"type": "plugin_loaded", "plugin": plugin_id})

    def dispatch(self, event: str, payload: dict[str, Any]) -> None:
        for context in self.plugins.values():
            for callback in context.handlers.get(event, []):
                try:
                    callback(payload)
                except Exception:
                    self.emit({
                        "type": "plugin_error",
                        "plugin": context.plugin_id,
                        "error": traceback.format_exc(),
                    })

    @staticmethod
    def emit(message: dict[str, Any]) -> None:
        sys.stdout.write(json.dumps(message, ensure_ascii=False) + "\n")
        sys.stdout.flush()


def main() -> None:
    if len(sys.argv) != 2:
        raise SystemExit("usage: plugin_host.py PLUGIN_DIRECTORY")
    host = PluginHost(Path(sys.argv[1]))
    loaded = host.load_all()
    host.emit({"type": "ready", "protocol": PROTOCOL_VERSION, "plugins": loaded})

    for line in sys.stdin:
        try:
            request = json.loads(line)
            if not isinstance(request, dict):
                raise ValueError("Request must be a JSON object")
            if request.get("type") == "shutdown":
                break
            if request.get("type") == "event":
                event = request.get("event")
                payload = request.get("payload", {})
                if isinstance(event, str) and isinstance(payload, dict):
                    host.dispatch(event, payload)
                else:
                    raise ValueError("Event request requires a string event and object payload")
        except Exception as error:
            host.emit({"type": "host_error", "error": str(error)})


if __name__ == "__main__":
    main()
