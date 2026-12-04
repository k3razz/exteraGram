import json
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from plugin_host import PluginHost


class PluginHostTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)

    def tearDown(self):
        self.temp.cleanup()

    def make_plugin(self, folder="sample", manifest=None, source=None):
        plugin_dir = self.root / folder
        plugin_dir.mkdir(parents=True, exist_ok=True)
        data = manifest or {"id": folder, "entrypoint": "main.py", "permissions": []}
        (plugin_dir / "plugin.json").write_text(json.dumps(data), encoding="utf-8")
        if source is not None:
            (plugin_dir / "main.py").write_text(source, encoding="utf-8")
        return plugin_dir / "plugin.json"

    def test_load_and_dispatch(self):
        manifest = self.make_plugin(
            source="def setup(api):\n    api.on('ping', lambda payload: None)\n"
        )
        host = PluginHost(self.root)
        with patch.object(PluginHost, "emit"):
            host.load(manifest)
        self.assertIn("sample", host.plugins)
        self.assertIn("ping", host.plugins["sample"].handlers)

    def test_rejects_path_traversal(self):
        outside = self.root / "outside.py"
        outside.write_text("def setup(api): pass", encoding="utf-8")
        manifest = self.make_plugin(manifest={
            "id": "escape", "entrypoint": "../outside.py", "permissions": []
        })
        with self.assertRaisesRegex(ValueError, "inside its plugin directory"):
            PluginHost(self.root).load(manifest)

    def test_rejects_unknown_permissions(self):
        manifest = self.make_plugin(manifest={
            "id": "bad", "entrypoint": "main.py", "permissions": ["system.shell"]
        }, source="def setup(api): pass")
        with self.assertRaisesRegex(ValueError, "Unknown permissions"):
            PluginHost(self.root).load(manifest)

    def test_rejects_invalid_manifest_types(self):
        manifest = self.make_plugin(manifest={
            "id": "bad", "entrypoint": "main.py", "permissions": "client.read"
        }, source="def setup(api): pass")
        with self.assertRaisesRegex(ValueError, "list of strings"):
            PluginHost(self.root).load(manifest)

    def test_invalid_plugin_does_not_block_valid_plugin(self):
        self.make_plugin("a_bad", manifest={"id": "../bad", "permissions": []})
        self.make_plugin(
            "b_good",
            manifest={"id": "good", "entrypoint": "main.py", "permissions": []},
            source="def setup(api): pass",
        )
        host = PluginHost(self.root)
        with patch.object(PluginHost, "emit"):
            loaded = host.load_all()
        self.assertEqual(loaded, ["b_good"])
        self.assertIn("good", host.plugins)


if __name__ == "__main__":
    unittest.main()
