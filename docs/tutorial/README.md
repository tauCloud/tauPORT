# Publish one file over a reverse tunnel

[简体中文](README.zh-CN.md) · [Home](../../README.md) · [Integration](../INTEGRATION.md)

Request one file through two paths. Port 8080 reaches the application directly. Port 18081 goes through PORT. All sockets stay on loopback. Use Linux or macOS with Python 3, OpenSSL 3 and curl.

![The client connects to 18443. The server forwards requests from 18081 to the application on 8080.](../diagrams/tunnel.svg)

## 1. Prepare a disposable site

[Build both programs](../../README.md#build). Start each terminal in the repository root. In A, copy the examples into a new private directory. Setup stops if `build/port-demo` already exists.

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

Both programs use the same service token. The one-day certificate names `localhost`. Only the lab client trusts it. Serve only `www` to keep credentials outside the public directory.

## 2. Check the two roles

```sh
xmake run -P . tauport-server check -c "$PWD/build/port-demo/server.toml"
xmake run -P . tauport-client check -c "$PWD/build/port-demo/client.toml"
```

Both checks should exit successfully. Compare [server.toml](../../examples/server.toml) with [client.toml](../../examples/client.toml).

| Field | Server | Client |
|---|---|---|
| `endpoint` | Accepts TLS on 18443 | Dials 18443 and verifies `localhost` |
| `local` | Accepts requests on 18081 | Connects to the origin on 8080 |
| `tag` | Authorizes `home` | Registers `home` |

## 3. Keep each process running in its own terminal

**A · Origin**

```sh
python3 -m http.server 8080 --bind 127.0.0.1 --directory build/port-demo/www
```

**B · Server**

```sh
xmake run -P . tauport-server run -c "$PWD/build/port-demo/server.toml"
```

**C · Client**

```sh
xmake run -P . tauport-client run -c "$PWD/build/port-demo/client.toml"
```

## 4. Compare both paths in terminal D

```sh
curl --noproxy '*' --max-time 5 -fsS http://127.0.0.1:8080/index.txt
curl --noproxy '*' --max-time 5 -fsS http://127.0.0.1:18081/index.txt
```

Expect `hello from the origin` twice and two GET requests in A. Stop C with Ctrl+C and repeat. The direct URL still works. A new request on 18081 can no longer reach the origin through that client.

If both fail, check the origin first. If only 18081 fails, check B and C for a certificate name mismatch, an expired certificate or different service tokens. Port 18443 is reserved for the tunnel connection.

Stop B and A with Ctrl+C. Remove the temporary `build/port-demo` directory after the exercise. For a separate gateway, continue to [site publication](../INTEGRATION.md).
