# 用反向隧道发布一个文件

[English](README.md) · [项目首页](../../README.zh-CN.md) · [集成指南](../INTEGRATION.zh-CN.md)

同一份文件有两条访问路径。8080 直连应用，18081 经过隧道。所有监听器只绑定回环地址。请在 Linux 或 macOS 上准备 Python 3、OpenSSL 3 和 curl。

![内网客户端主动拨入 18443。访问 18081 的请求沿隧道到达 8080 源站。](../diagrams/tunnel.svg)

## 1. 创建临时站点

先[构建两个程序](../../README.zh-CN.md#构建)。所有终端从仓库根目录开始。在 A 将示例复制到新的私有目录。若 `build/port-demo` 已存在，准备步骤会停止。

```sh
(
  set -e
  umask 077
  mkdir -p build
  mkdir build/port-demo
  cp examples/server.toml examples/client.toml build/port-demo/
  cd build/port-demo
  mkdir www
  printf '%s\n' 'hello from the origin' > www/index.txt
  openssl rand -hex 32 > tunnel.token
  openssl req -x509 -newkey rsa:2048 -nodes -days 1 -subj /CN=localhost \
    -addext 'subjectAltName=DNS:localhost' -keyout key.pem -out cert.pem
  cp cert.pem ca.pem
)
```

两端使用匹配的服务令牌。证书有效期一天，名称为 `localhost`，仅供演练客户端信任。只发布 `www` 目录，凭据留在其外。

## 2. 检查两端配置

```sh
xmake run -P . tauport-server check -c "$PWD/build/port-demo/server.toml"
xmake run -P . tauport-client check -c "$PWD/build/port-demo/client.toml"
```

两条命令应成功退出。对照 [server.toml](../../examples/server.toml) 与 [client.toml](../../examples/client.toml) 观察同名字段的含义。

| 字段 | 服务端 | 客户端 |
|---|---|---|
| `endpoint` | 在 18443 接受 TLS 连接 | 拨入 18443 并验证 `localhost` |
| `local` | 在 18081 接受访客连接 | 连接 8080 上的源站 |
| `tag` | 授权 `home` | 注册 `home` |

## 3. 分别在三个终端启动服务并保持运行

**A · 源站**

```sh
python3 -m http.server 8080 --bind 127.0.0.1 --directory build/port-demo/www
```

**B · 隧道服务端**

```sh
xmake run -P . tauport-server run -c "$PWD/build/port-demo/server.toml"
```

**C · 隧道客户端**

```sh
xmake run -P . tauport-client run -c "$PWD/build/port-demo/client.toml"
```

## 4. 在终端 D 对比两条路径

```sh
curl --noproxy '*' --max-time 5 -fsS http://127.0.0.1:8080/index.txt
curl --noproxy '*' --max-time 5 -fsS http://127.0.0.1:18081/index.txt
```

应看到两次 `hello from the origin`，终端 A 记录两条 GET。在 C 按 Ctrl+C，再次执行请求。直连仍然可用，18081 的新请求无法再通过该客户端到达应用。

两次请求都失败时先检查源站。仅 18081 失败时查看 B、C，核对证书名称、有效期和令牌。18443 专供隧道建连使用。

在 B 和 A 按 Ctrl+C 停止。演练结束后清理临时目录 `build/port-demo`。需要对接独立网关时，继续阅读[站点发布](../INTEGRATION.zh-CN.md)。
