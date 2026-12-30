# tauPORT

[English](README.md) · 简体中文　|　[本机教程](docs/tutorial/README.zh-CN.md) · [集成指南](docs/INTEGRATION.zh-CN.md)

tauPORT 通过反向隧道发布源站。源站旁的客户端主动建立连接，边缘服务端将收到的请求交给客户端。源站可以留在内网。

[0.1.0 Alpha 3](RELEASE_NOTES.md) 是测试预览版。历史版本见 [Alpha 2](https://github.com/tauCloud/tauPORT/releases/tag/v0.1.0-alpha.2) 和 [Alpha 1](https://github.com/tauCloud/tauPORT/releases/tag/v0.1.0-alpha.1)。

![客户端主动建立 TLS 连接，业务请求沿相反方向流向源站](docs/diagrams/tunnel.svg)

## 构建

准备 Xmake 3、C++23 工具链，在同级目录放置包含 [net/endpoint.lua](https://github.com/tauCloud/tauFIN/tree/v0.1.0-alpha.2/net) 的 [tauFIN](https://github.com/tauCloud/tauFIN)。其他路径可以通过 `--fin_dir=PATH` 指定。PORT 只使用 FIN 的地址与端点编解码。Xmake 解析 PACE 1.4.1 和 glaze，默认构建独立于 EDGE、TIDE 和 WAVE。

```sh
xmake f -P . -c -m release -y
xmake build -P . -a -y
xmake test -P .
```

接下来在[本机发布一个文件](docs/tutorial/README.zh-CN.md)。练习会创建[服务端](examples/server.toml)和[客户端](examples/client.toml)所需的令牌与证书。为每个服务配置独立的随机令牌，至少 32 字节。路径相对于 TOML 文件解析。

## 选择接入方式

| 接口 | 用途 |
|---|---|
| `tauport-server` | 加载服务端条目，转发访客请求给已注册的客户端。 |
| `tauport-client` | 在内网源站或访问端运行客户端与访客条目。 |
| `tau_port` | 嵌入原生 TCP/UDP 隧道和 frp 服务，包括 HTTP、HTTPS、STCP、XTCP 和 Yamux。 |
| `tau_port_frp` | 在已建立的 TLS 连接上使用 frp v1 帧、令牌证明、控制通道加密与 Yamux。头文件为 `<tau/port/frp/wire.hpp>` 和 `<tau/port/frp/yamux.hpp>`。 |

两端程序和嵌入式库共用配置校验、TLS 认证、端点分组和凭据轮换机制。Unix 下用 SIGHUP 请求重载。凭据无效或端口绑定失败时保留现有服务。需要对外发布回环入口时参考 [EDGE 接入](https://github.com/tauCloud/tauEDGE/blob/main/docs/TUNNEL.md)。站点签名快照与可选 AnyTLS 适配器见[集成指南](docs/INTEGRATION.zh-CN.md)。

## 许可

PORT 使用 [Apache-2.0](LICENSE)，另见 [NOTICE](NOTICE)。本仓库不含 TIDE 源码。使用可选 TIDE 传输前，请按实际版本核对 [PORT 链接许可](https://github.com/tauCloud/tauTIDE/blob/main/PORT-LINKING-LICENSE.md)和[英文说明](README.md#licensing)。最早拆分自 [tauEDGE bf26abe](https://github.com/tauCloud/tauEDGE/tree/bf26abeb8a3093207a5defbce70d31a6b39485a6)，早期发行物沿用各自条款。
