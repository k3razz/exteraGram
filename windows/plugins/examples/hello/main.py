"""Example plugin for the exteraGram Windows plugin host."""


def setup(api):
    def on_startup(payload):
        # Plugins can register event handlers through the public SDK surface.
        # Keep this example side-effect free.
        _ = payload

    api.on("app.startup", on_startup)
