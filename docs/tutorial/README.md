# Read a warehouse report from the edge host

[简体中文](README.zh-CN.md) · [Local lab](lab.md) · [Home](../../README.md)

A warehouse publishes its packing count at `http://127.0.0.1:8080/index.txt`. The dashboard on the edge host needs that number. The warehouse can open an outbound connection, but the edge host cannot dial into the warehouse. How can a request get in?

Start a PORT client next to the report. **The warehouse opens the connection first.** The edge server can then send requests back through that tunnel.

![The warehouse client connects to port 18443. A request on the edge host travels from 18081 through the tunnel to 8080.](../diagrams/tunnel.svg)

## Before anyone asks for the report

Read the dashed arrow from right to left. The [server](../../examples/server.toml) listens on 18443. The [client](../../examples/client.toml) dials it, verifies the server certificate and registers the service named `home` using its token. The tag identifies the service. The token proves the client can register it.

## Now the dashboard requests the report

Read the solid arrows from left to right. These excerpts show why the two `local` addresses differ.

```toml
# server.toml
role = "server"
endpoint = "127.0.0.1:18443"
local = "127.0.0.1:18081"
```

```toml
# client.toml
role = "client"
endpoint = "127.0.0.1:18443"
local = "127.0.0.1:8080"
```

1. The dashboard connects to **18081**. The server's `local` is where it accepts requests on the edge host.
2. PORT carries the request across the tunnel for `home`. **18443** is the tunnel endpoint. The dashboard never opens it.
3. The client connects to **8080**. Its `local` points to the report service on the warehouse machine. The reply travels back through the tunnel.

Here both machines are simulated on one computer. With two machines, use a reachable server address for the client’s `endpoint` and verify its certificate name. Both `local` values can stay on loopback because they refer to different hosts.

## Test your prediction

[Start the three processes in the local lab](lab.md). On that one machine, compare the warehouse's view with the dashboard's view.

```sh
curl --noproxy '*' --max-time 5 -fsS http://127.0.0.1:8080/index.txt
curl --noproxy '*' --max-time 5 -fsS http://127.0.0.1:18081/index.txt
```

Both print `orders packed: 12`. Stop only the client in terminal C and repeat. The first request still works. The second cannot reach the warehouse. Check registration and the tunnel connection before changing the report service.

The dashboard in this example runs on the edge host. For browsers elsewhere, see [publish through a gateway](../INTEGRATION.md).
