# Publish your first service

[简体中文](README.zh-CN.md) · [tauPORT](../../README.md) · [Integration](../INTEGRATION.md)

This page simulates two hosts on one computer. The private host has a web page on 8080, the edge host takes visitors on 18081, and a tunnel connects them.

![The private host connects to 18443 to open the tunnel. A visitor's request enters at 18081 and reaches 8080.](../diagrams/tunnel.svg)

You need Linux or macOS with Python 3, OpenSSL 3 and curl, and [both programs built](../../README.md#build). Run every command from the repository root.

## Prepare the page and credentials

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

Both ends share a token to prove who they are, and the client checks the server by its certificate. This certificate is for `localhost` and expires after a day. The page sits in its own `www` directory so that the keys are not published with it. The commands stop if `build/port-demo` already exists.

## Compare the two configurations

Check [server.toml](../../examples/server.toml) and [client.toml](../../examples/client.toml). Both commands should succeed.

```sh
xmake run -P . tauport-server check -c "$PWD/build/port-demo/server.toml"
xmake run -P . tauport-client check -c "$PWD/build/port-demo/client.toml"
```

The fields have the same names on both sides but mean different things:

| Field | Server | Client |
|---|---|---|
| `endpoint` | Waits for tunnels on 18443 | Connects to 18443 |
| `local` | Takes visitor requests on 18081 | Hands requests to 8080 |
| `tag` | Allows a service named `home` | Registers as `home` |

18443 is only for the tunnel. Visitors never use it.

## Start everything

Run these in three terminals and leave them open.

A, the page:

```sh
python3 -m http.server 8080 --bind 127.0.0.1 --directory build/port-demo/www
```

B, the server:

```sh
xmake run -P . tauport-server run -c "$PWD/build/port-demo/server.toml"
```

C, the client:

```sh
xmake run -P . tauport-client run -c "$PWD/build/port-demo/client.toml"
```

## Try it

In a fourth terminal, the first command fetches the page directly and the second goes through the tunnel:

```sh
curl --noproxy '*' --max-time 5 -fsS http://127.0.0.1:8080/index.txt
curl --noproxy '*' --max-time 5 -fsS http://127.0.0.1:18081/index.txt
```

Both should return `orders packed: 12`. Stop the client in terminal C and try again. The first still works and the second fails.

If the second fails from the start, look at the logs in B and C. The usual causes are different tokens, an expired certificate or a certificate name that does not match. If both fail, check the page server first.

When you are done, stop the three processes and delete `build/port-demo`.

## Move to two machines

Set `endpoint` on the client to an address where it can reach the server, and make `server_name` match the certificate. Both `local` values can stay on `127.0.0.1`, since each refers to its own host. [Native tunnels](../TUNNEL.zh-CN.md) (Chinese) covers certificates, tokens and sharing a port between services. For the public entry, see [the tauEDGE side](https://github.com/tauCloud/tauEDGE/blob/main/docs/INTEGRATIONS.md#tauport).
