# tauPORT

English · [简体中文](README.zh-CN.md) · [Release notes](RELEASE_NOTES.md)

Publish a private service to the internet. The private host connects out, so it needs no open inbound port.

![tauport-client on the private host connects to tauport-server on the edge host. A visitor's request enters a local port on the edge host and follows the tunnel to the private application.](docs/diagrams/tunnel.svg)

| Program | Runs on | What it does |
|---|---|---|
| `tauport-server` | An edge host with a public address | Accepts tunnels and takes visitor requests on a loopback port |
| `tauport-client` | The private host | Opens the tunnel and hands requests to the application |

The visitor port on the server only listens locally. To offer the service to others, put a gateway such as [tauEDGE](https://github.com/tauCloud/tauEDGE) in front.

## Build

You need Xmake 3, a C++23 compiler and [tauFIN](https://github.com/tauCloud/tauFIN) in a sibling directory. If tauFIN is somewhere else, pass `--fin_dir=PATH`.

```sh
xmake f -P . -c -m release -y
xmake build -P . -a -y
xmake test -P .
```

Then [publish your first service](docs/tutorial/README.md) to see a tunnel work on one machine.

## Documentation

Pages marked (zh) are only available in Chinese for now. The example files have English comments.

| You want to | Read | Example configuration |
|---|---|---|
| Try it locally | [Publish your first service](docs/tutorial/README.md) | [Server](examples/server.toml) · [Client](examples/client.toml) |
| Deploy on two machines, publish TCP and UDP, share a port between services | [Native tunnels](docs/TUNNEL.zh-CN.md) (zh) | [TCP](examples/tunnel-server.toml) · [UDP](examples/tunnel-udp-server.toml) |
| Work with the official frpc and frps, or use STCP and XTCP | [frp compatibility](docs/FRP.zh-CN.md) (zh) | [Server](examples/frp-server.toml) · [Client](examples/frp-client.toml) |
| Share site status with a gateway, or reach the origin over AnyTLS | [Site snapshots and optional transport](docs/INTEGRATION.md) | |
| Open the public entry on tauEDGE | [The tauEDGE side](https://github.com/tauCloud/tauEDGE/blob/main/docs/INTEGRATIONS.md#tauport) | [Gateway configuration](https://github.com/tauCloud/tauEDGE/blob/main/examples/gateway-tunnel.toml) |

To embed tauPORT, link `tau_port` for the tunnel and frp services, or `tau_port_frp` for just the frp v1 [frames](include/tau/port/frp/wire.hpp) and [Yamux](include/tau/port/frp/yamux.hpp).

This is [0.1.0 Alpha 3](RELEASE_NOTES.md), a testing preview.

## License

[Apache-2.0](LICENSE). See [NOTICE](NOTICE). This repository contains no tauTIDE code.

For the optional tauTIDE transport, check the [separate linking license](https://github.com/tauCloud/tauTIDE/blob/main/PORT-LINKING-LICENSE.md) at the exact tauTIDE revision you use. Eligible tauPORT forks may link unmodified tauTIDE, including statically, subject to source and notice requirements for tauTIDE. Changes to tauTIDE require separate written authorization to retain the special terms, or use of the GPL instead. The grant does not pass through tauPORT to other products.

The code was first extracted from [tauEDGE bf26abe](https://github.com/tauCloud/tauEDGE/tree/bf26abeb8a3093207a5defbce70d31a6b39485a6). Earlier publications keep their original terms.
