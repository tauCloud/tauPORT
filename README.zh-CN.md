# tauPORT

[English](README.md) · 简体中文 · [版本说明](RELEASE_NOTES.md)

把内网服务发布到公网。内网主机主动连出来，不需要开放入站端口。

![内网主机上的 tauport-client 主动连接边缘主机上的 tauport-server。访客请求从边缘主机的本机端口进入，沿已建立的隧道到达内网应用。](docs/diagrams/tunnel.zh-CN.svg)

| 程序 | 放在哪里 | 做什么 |
|---|---|---|
| `tauport-server` | 有公网地址的边缘主机 | 接受隧道，在本机回环端口接收访客请求 |
| `tauport-client` | 内网主机 | 建立隧道，把请求交给应用 |

服务端的访客端口只监听本机。要对外提供服务，在前面放一个网关，例如 [tauEDGE](https://github.com/tauCloud/tauEDGE)。

## 构建

需要 Xmake 3、C++23 编译器，以及放在同级目录的 [tauFIN](https://github.com/tauCloud/tauFIN)。tauFIN 在别处时用 `--fin_dir=PATH` 指定。

```sh
xmake f -P . -c -m release -y
xmake build -P . -a -y
xmake test -P .
```

然后按[发布第一个服务](docs/tutorial/README.zh-CN.md)在本机跑通一条隧道。

## 文档

| 要做的事 | 文档 | 示例配置 |
|---|---|---|
| 在本机试一次 | [发布第一个服务](docs/tutorial/README.zh-CN.md) | [服务端](examples/server.toml) · [客户端](examples/client.toml) |
| 分机部署，发布 TCP 和 UDP，多个服务共用端口 | [原生隧道](docs/TUNNEL.zh-CN.md) | [TCP](examples/tunnel-server.toml) · [UDP](examples/tunnel-udp-server.toml) |
| 和官方 frpc、frps 互通，使用 STCP 或 XTCP | [frp 兼容](docs/FRP.zh-CN.md) | [服务端](examples/frp-server.toml) · [客户端](examples/frp-client.toml) |
| 把站点状态告诉网关，或经 AnyTLS 回源 | [站点快照与可选传输](docs/INTEGRATION.zh-CN.md) | |
| 在 tauEDGE 上开公网入口 | [tauEDGE 接入说明](https://github.com/tauCloud/tauEDGE/blob/main/docs/INTEGRATIONS.zh-CN.md#tauport) | [网关配置](https://github.com/tauCloud/tauEDGE/blob/main/examples/gateway-tunnel.toml) |

嵌入自己的程序时，用 `tau_port`（隧道和 frp 服务）或 `tau_port_frp`（只有 frp v1 的[报文](include/tau/port/frp/wire.hpp)和 [Yamux](include/tau/port/frp/yamux.hpp)）。

当前是 [0.1.0 Alpha 3](RELEASE_NOTES.md) 测试预览版。

## 许可

[Apache-2.0](LICENSE)，另见 [NOTICE](NOTICE)。本仓库不含 tauTIDE 源码。启用可选的 tauTIDE 传输前，请核对[链接许可](https://github.com/tauCloud/tauTIDE/blob/main/PORT-LINKING-LICENSE.md)和[英文说明](README.md#license)。代码最初拆分自 [tauEDGE bf26abe](https://github.com/tauCloud/tauEDGE/tree/bf26abeb8a3093207a5defbce70d31a6b39485a6)，更早发布的内容沿用原有条款。
