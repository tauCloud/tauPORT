# 发布第一个服务

[English](README.md) · [tauPORT](../../README.zh-CN.md) · [原生隧道](../TUNNEL.zh-CN.md)

在一台电脑上模拟两台主机：内网主机的 8080 有一个网页，边缘主机的 18081 是访客入口，两者之间用隧道连接。

![内网主机主动连接 18443 建立隧道，访客请求从 18081 进入，到达 8080。](../diagrams/tunnel.zh-CN.svg)

需要 Linux 或 macOS，装好 Python 3、OpenSSL 3 和 curl，并且已经[构建两个程序](../../README.zh-CN.md#构建)。所有命令都在仓库根目录执行。

## 准备网页和凭据

```sh
(
  set -e
  umask 077
  mkdir -p build
  mkdir build/port-demo
  cp examples/server.toml examples/client.toml build/port-demo/
  cd build/port-demo
  mkdir www
  printf '%s\n' 'orders packed: 12' > www/index.txt
  openssl rand -hex 32 > tunnel.token
  openssl req -x509 -newkey rsa:2048 -nodes -days 1 -subj /CN=localhost \
    -addext 'subjectAltName=DNS:localhost' -keyout key.pem -out cert.pem
  cp cert.pem ca.pem
)
```

两端用同一个令牌确认身份，客户端用证书确认服务端。这张证书只用于 `localhost`，一天后过期。网页放在单独的 `www` 目录里，避免把密钥一起公开。`build/port-demo` 已经存在时，命令会停下来。

## 对照两份配置

检查 [server.toml](../../examples/server.toml) 和 [client.toml](../../examples/client.toml)，两条命令都应成功退出：

```sh
xmake run -P . tauport-server check -c "$PWD/build/port-demo/server.toml"
xmake run -P . tauport-client check -c "$PWD/build/port-demo/client.toml"
```

两边字段名相同，含义不同：

| 字段 | 服务端 | 客户端 |
|---|---|---|
| `endpoint` | 在 18443 等待隧道 | 连接 18443 |
| `local` | 在 18081 接收访客请求 | 把请求交给 8080 |
| `tag` | 允许名为 `home` 的服务注册 | 注册为 `home` |

18443 只用来建立隧道，访客不会用到它。

## 启动

分别在三个终端运行，保持不关。

A，网页：

```sh
python3 -m http.server 8080 --bind 127.0.0.1 --directory build/port-demo/www
```

B，服务端：

```sh
xmake run -P . tauport-server run -c "$PWD/build/port-demo/server.toml"
```

C，客户端：

```sh
xmake run -P . tauport-client run -c "$PWD/build/port-demo/client.toml"
```

## 访问

在第四个终端里，第一条直接访问网页，第二条经过隧道：

```sh
curl --noproxy '*' --max-time 5 -fsS http://127.0.0.1:8080/index.txt
curl --noproxy '*' --max-time 5 -fsS http://127.0.0.1:18081/index.txt
```

两条都应返回 `orders packed: 12`。停掉终端 C 的客户端再试，第一条不受影响，第二条失败。

第二条一开始就失败时，看 B 和 C 的日志，常见原因是令牌不一致、证书过期或证书名称不匹配。两条都失败时，先检查网页服务。

结束后停掉三个进程，删除 `build/port-demo`。

## 拆到两台机器

客户端的 `endpoint` 改成服务端能被访问到的地址，`server_name` 和证书要对应。两边的 `local` 都可以留在 `127.0.0.1`，它们指的是各自的主机。证书、令牌和多服务共用端口的说明见[分机部署](../TUNNEL.zh-CN.md#分机部署)，公网入口见 [tauEDGE 接入说明](https://github.com/tauCloud/tauEDGE/blob/main/docs/INTEGRATIONS.zh-CN.md#tauport)。
