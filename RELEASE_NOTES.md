# tauPORT 0.1.0 Alpha 2

Run `tauport-client` and `tauport-server` independently or embed the tunnel service. Native TCP and UDP publication, frp v1, Yamux, STCP and XTCP remain available. Direct connections depend on NAT and network policy.

## Changes since Alpha 1

- Both programs now consume only FIN's `tau_endpoint` codecs. Standalone builds skip interface routing, TUN devices and the packet stack.
- The repository now follows PACE's clang-format rules.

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

Verify the source bundle against `SHA256SUMS`. Interfaces and configuration may change before stable release. [Build and integration guide](https://github.com/tauCloud/tauPORT/blob/v0.1.0-alpha.2/README.md).

[All changes since Alpha 1](https://github.com/tauCloud/tauPORT/compare/v0.1.0-alpha.1...v0.1.0-alpha.2)
