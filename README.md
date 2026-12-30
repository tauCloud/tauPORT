# tauPORT

English · [简体中文](README.zh-CN.md)　|　[Local tutorial](docs/tutorial/README.md) · [Integration](docs/INTEGRATION.md)

tauPORT publishes an origin through a reverse tunnel. The client beside the origin initiates the connection. A server at the edge hands incoming requests to that client. The origin can stay on a private network.

[0.1.0 Alpha 3](RELEASE_NOTES.md) is a testing preview. Earlier previews include [Alpha 2](https://github.com/tauCloud/tauPORT/releases/tag/v0.1.0-alpha.2) and [Alpha 1](https://github.com/tauCloud/tauPORT/releases/tag/v0.1.0-alpha.1).

![A client establishes TLS to the server. A request travels in the other direction.](docs/diagrams/tunnel.svg)

## Build

Use Xmake 3, C++23 and a sibling [tauFIN](https://github.com/tauCloud/tauFIN) checkout containing [net/endpoint.lua](https://github.com/tauCloud/tauFIN/tree/v0.1.0-alpha.2/net). Set `--fin_dir=PATH` for another location. PORT links FIN's endpoint codecs only. Xmake resolves PACE 1.4.1 and glaze. The default build is independent of EDGE, TIDE and WAVE.

```sh
xmake f -P . -c -m release -y
xmake build -P . -a -y
xmake test -P .
```

Next, [publish a file on loopback](docs/tutorial/README.md). The lab creates the missing token and certificate for the [server](examples/server.toml) and [client](examples/client.toml). Give each service its own random token of at least 32 bytes. Paths resolve relative to the TOML file.

## Choose an interface

| Interface | Purpose |
|---|---|
| `tauport-server` | Accept server entries and forward visitor traffic to registered clients. |
| `tauport-client` | Run client and visitor entries next to a private origin or subscriber. |
| `tau_port` | Embed native TCP/UDP and frp services including HTTP, HTTPS, STCP, XTCP and Yamux. |
| `tau_port_frp` | Use frp v1 frames, token proofs, control encryption and Yamux over established TLS. Include `<tau/port/frp/wire.hpp>` and `<tau/port/frp/yamux.hpp>`. |

Both programs share configuration checks, TLS authentication, endpoint grouping and credential rotation with the library. On Unix, SIGHUP stages a reload. Invalid credentials or bind failures leave the current services running. To expose the loopback handoff, see [EDGE integration](https://github.com/tauCloud/tauEDGE/blob/main/docs/TUNNEL.md). For signed site snapshots or the optional AnyTLS adapter see [integration](docs/INTEGRATION.md).

## Licensing

PORT is licensed under [Apache-2.0](LICENSE). See [NOTICE](NOTICE). No TIDE code is included here.

For optional TIDE transport, check the [separate PORT linking license](https://github.com/tauCloud/tauTIDE/blob/main/PORT-LINKING-LICENSE.md) at the exact TIDE revision used. Eligible PORT forks may link unmodified TIDE, including statically, subject to source and notice requirements for TIDE. Changes to TIDE require separate written authorization to retain the special terms, or use of the GPL instead. The grant does not pass through PORT to other products.

The first extraction comes from [tauEDGE at bf26abe](https://github.com/tauCloud/tauEDGE/tree/bf26abeb8a3093207a5defbce70d31a6b39485a6). Earlier publications retain their original terms.
