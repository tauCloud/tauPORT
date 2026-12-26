# tauPORT

**Publishing Origins via Reverse Tunnels**

Publish an origin through a reverse tunnel. The origin can be on a private network or publicly reachable. The first standalone target, `tau_port_frp`, provides frp v1 wire frames, token proofs, control-channel encryption and Yamux over an established TLS connection. Include `<tau/port/frp/wire.hpp>` and `<tau/port/frp/yamux.hpp>`.

The library uses [PACE](https://github.com/TabNahida/PACE). It builds without TIDE, WAVE or EDGE. [tauEDGE](https://github.com/tauCloud/tauEDGE) still hosts the native tunnel, listener lifecycle, registration, STCP and XTCP services during migration. The standalone client and server executables are planned. WAVE will be able to opt in to frp through PORT.

## Build and test

Use Xmake 3 or later and a C++23 compiler.

```sh
xmake f -m debug -y
xmake build -a
xmake test
```

## Licensing

PORT is licensed under [Apache-2.0](LICENSE). See [NOTICE](NOTICE). No TIDE code is included here.

For optional TIDE transport, check the [separate PORT linking license](https://github.com/tauCloud/tauTIDE/blob/main/PORT-LINKING-LICENSE.md) at the exact TIDE revision used. Eligible PORT forks may link unmodified TIDE, including statically, subject to source and notice requirements for TIDE. Changes to TIDE require separate written authorization to retain the special terms, or use of the GPL instead. The grant does not pass through PORT to other products.


The first extraction comes from [tauEDGE at bf26abe](https://github.com/tauCloud/tauEDGE/tree/bf26abeb8a3093207a5defbce70d31a6b39485a6). Earlier publications retain their original terms.
