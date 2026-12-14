# Plugins

Kestrel 0.1.0 does **not** ship a plugin runtime. There is no JavaScript API,
no plugin loader, and no marketplace in this release. This directory is
reserved for the planned module described in
[../docs/PLUGIN-API.md](../docs/PLUGIN-API.md).

When the runtime lands, plugins will be installed per profile under the
profile's `plugins/` directory, validated against the manifest schema, and
disabled until the user enables them. No code in this directory is executed by
the current build.
