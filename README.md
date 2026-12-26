# tauPORT

[0.1.0 Alpha 2](RELEASE_NOTES.md) is a testing preview. [Alpha 1 release notes](https://github.com/tauCloud/tauPORT/releases/tag/v0.1.0-alpha.1) remain available.

**Publishing Origins via Reverse Tunnels**

Publish an origin through a reverse tunnel. The origin can be on a private network or publicly reachable. The first standalone target, `tau_port_frp`, provides frp v1 wire frames, token proofs, control-channel encryption and Yamux over an established TLS connection. Include `<tau/port/frp/wire.hpp>` and `<tau/port/frp/yamux.hpp>`.

## Binaries and integration

The standalone `tau_port` target implements native TCP/UDP tunnels and the frp service layer, including HTTP, HTTPS, STCP, XTCP and Yamux. `tauport-server` accepts server entries. `tauport-client` accepts client and visitor entries. Both share configuration checks, TLS authentication, endpoint grouping and credential rotation with the embedded library.

Use Xmake 3, C++23 and [tauFIN](https://github.com/tauCloud/tauFIN) next to this checkout, or set `--fin_dir=PATH`. Use [FIN Alpha 2](https://github.com/tauCloud/tauFIN/tree/v0.1.0-alpha.2) for `net/endpoint.lua`. Both binaries consume only FIN’s `tau_endpoint` codecs for endpoints, IP addresses and prefixes. Interface routing, TUN devices and the packet stack stay out of the build. PACE 1.3.4 and glaze are resolved by Xmake. Default builds require neither TIDE nor an EDGE or WAVE installation.

```sh
xmake f -m debug -y
xmake build -a
xmake test
xmake run tauport-server check -c "$PWD"/examples/server.toml
xmake run tauport-server run -c "$PWD"/examples/server.toml
xmake run tauport-client run -c "$PWD"/examples/client.toml
```

Provision a matching random token of at least 32 bytes and a server certificate trusted by the client. See [server](examples/server.toml) and [client](examples/client.toml). Use a separate token per service. File paths resolve relative to the configuration. Send SIGHUP on Unix to stage a new configuration. Invalid credentials or bind failures leave existing services running. Use an EDGE TCP/UDP listener to expose the loopback handoff publicly.

## Optional AnyTLS origin connection

Place [TIDE Alpha 2](https://github.com/tauCloud/tauTIDE/tree/v0.1.0-alpha.2) alongside this checkout. Configure with `--tide=y --tide_dir=../tauTIDE` and add the following table to a native TCP client configuration. Each assignment opens the configured fixed destination via an authenticated AnyTLS session. TLS verification stays enabled. This adapter rejects frp, UDP and server roles and never silently switches to direct dialing.

```toml
[anytls]
server = "127.0.0.1:8443"
server_name = "localhost"
password_file = "anytls.password"
ca_file = "ca.pem"
```

The library also accepts an injected asynchronous connector in `prepare_tunnels`. The client owns transport state for each generation.

## Licensing

PORT is licensed under [Apache-2.0](LICENSE). See [NOTICE](NOTICE). No TIDE code is included here.

For optional TIDE transport, check the [separate PORT linking license](https://github.com/tauCloud/tauTIDE/blob/main/PORT-LINKING-LICENSE.md) at the exact TIDE revision used. Eligible PORT forks may link unmodified TIDE, including statically, subject to source and notice requirements for TIDE. Changes to TIDE require separate written authorization to retain the special terms, or use of the GPL instead. The grant does not pass through PORT to other products.


The first extraction comes from [tauEDGE at bf26abe](https://github.com/tauCloud/tauEDGE/tree/bf26abeb8a3093207a5defbce70d31a6b39485a6). Earlier publications retain their original terms.
