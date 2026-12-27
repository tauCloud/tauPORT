# tauPORT 0.1.0 Alpha 3

Run `tauport-client` and `tauport-server` independently or embed the tunnel service. Native TCP and UDP publication, frp v1, Yamux, STCP and XTCP remain available. Direct connections depend on NAT and network policy.

## Changes since Alpha 2

- A standalone `tauport-server` can publish signed site directory snapshots for a local gateway. Each export describes one native TCP handoff, its current availability, origin policy and up to 128 versioned objects.
- Add `export_file` and `export_key_file` beside the tunnel fields on a server with a directory grant. Use a separate local key and an operator-controlled directory. Existing configurations keep file publication disabled.
- Credential rotation and process restarts change the registration epoch. Reloading ordinary object revisions preserves it. Removal and graceful shutdown publish an offline record. Consumers must enforce a freshness limit in case of crashes.
- The embedded API adds `service::object_versions()`. Rebuild consumers for the updated tunnel configuration structure.

The default build uses PACE 1.3.4 with TIDE disabled. To reach a fixed origin via AnyTLS from a native TCP client, place [tauTIDE Alpha 2](https://github.com/tauCloud/tauTIDE/tree/v0.1.0-alpha.2) alongside the checkout and configure with `--tide=y`. See the README for limitations and linking terms.

Supply your own certificate and service token before running the examples. On Unix, SIGHUP stages a replacement configuration. An invalid update leaves the existing service running.

Apache-2.0. Preserve NOTICE when redistributing.

## Build from source

Place [tauFIN](https://github.com/tauCloud/tauFIN/tree/v0.1.0-alpha.2) next to this checkout. The source bundle already includes the required sibling directories.

Use Xmake 3 and a C++23 compiler. From the tauPORT directory run

```sh
xmake f -c -m release -y
xmake build -a -y
xmake test
```

Verify the source bundle against `SHA256SUMS`. Interfaces and configuration may change before stable release. [Build and integration guide](https://github.com/tauCloud/tauPORT/blob/v0.1.0-alpha.3/README.md).

[All changes since Alpha 2](https://github.com/tauCloud/tauPORT/compare/v0.1.0-alpha.2...v0.1.0-alpha.3)
