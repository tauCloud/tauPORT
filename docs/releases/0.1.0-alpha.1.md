# tauPORT 0.1.0 Alpha 1

Run the independent `tauport-client` and `tauport-server` programs or embed the tunnel service. Supports native TCP and UDP publication, frp v1, Yamux, STCP and XTCP. Direct connections depend on NAT and network policy.

Supply your own certificate and service token before running the examples. On Unix, SIGHUP stages a replacement configuration. An invalid update leaves the existing service running.

The default build uses PACE 1.3.4 and FIN. Optional `--tide=y` requires tauTIDE at the same tag and adds an AnyTLS origin connection for native TCP clients. See the README for limitations and linking terms.

Apache-2.0. Preserve NOTICE when redistributing.

## Build from source

Place [tauFIN](https://github.com/tauCloud/tauFIN/tree/v0.1.0-alpha.1) next to this checkout. The source bundle already includes the required sibling directories.

Use Xmake 3 and a C++23 compiler. From the tauPORT directory run

```sh
xmake f -c -m release -y
xmake build -a -y
xmake test
```

Verify the source bundle against `SHA256SUMS`. Interfaces and configuration may change before stable release. [Build and integration guide](https://github.com/tauCloud/tauPORT/blob/v0.1.0-alpha.1/README.md).
