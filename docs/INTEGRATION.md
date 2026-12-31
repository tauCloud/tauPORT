# Integrate tauPORT with a gateway or transport

[简体中文](INTEGRATION.zh-CN.md) · [tauPORT](../README.md) · [Getting started](tutorial/README.md)

## Share a native TCP origin with a local gateway

The standalone server can publish a signed snapshot of an authenticated site directory grant for a separate gateway on the same machine. The gateway connects to the configured loopback handoff. It needs the signing key and its own routing policy. Tunnel tokens, private keys and client credentials stay with tauPORT.

For the [server example](../examples/server.toml), append these settings to its existing `[[tunnel]]` entry.

```toml
export_file = "home.snapshot"
export_key_file = "site.key"

[tunnel.directory]
peer = "port-client"
account = "example"
site = "home"
lease_seconds = 15
region = "west"
```

For the [client example](../examples/client.toml), append the matching publication.

```toml
[tunnel.directory]
peer = "port-server"
account = "example"
site = "home"
lease_seconds = 15
revision = 1
site_version = 1
objects = [{ path = "/index.html", version = 1 }]
```

Use a new random single-line text key of 32 to 128 bytes in `site.key` and share it only with the local gateway. Trailing CR and LF bytes are removed. Reusing any tunnel token is rejected. Both export paths are relative to the server configuration unless absolute. Set both fields together and choose a unique output for each tag. Only native TCP server registrations with a directory grant and fixed `127.0.0.1` or `[::1]` handoff support export.

Use a trusted, existing local directory that supports hard links and atomic rename. Allow only the server operator to write there. The server creates a temporary file in that directory, refuses to overwrite unrelated files or links, and checks the existing signature, node and tag on startup. To rotate the signing key, update the key file and reload the running server and gateway together. For an offline key change, first move the old snapshot aside.

The server checks state every 200 ms and publishes at least once per second during normal operation. Each snapshot carries the node, tag, fixed loopback target, Unix millisecond timestamp, registration epoch, availability, origin status and complete object version list. Availability requires a live grant and an idle work connection. The epoch changes when the registration is replaced, its credentials rotate or tauPORT restarts. Client version updates keep the same epoch. Increase `revision` on each change. A higher `site_version` permits dropping old object entries. At most 128 exact paths can be published. Set `withdrawn = true` with a new revision to revoke the publication.

The file starts with 64 lowercase hexadecimal digits and one LF. These encode HMAC-SHA256 of the ASCII prefix `tauport/site-directory/v1\n` (ending in one LF) followed by the exact compact JSON bytes after the header. There is no trailing newline. Verify the signature before parsing, pin the expected identities and target, and reject stale snapshots even when the signature is valid. A graceful shutdown or removal of an export writes an offline snapshot. A crash or filesystem error may leave the previous file until the gateway's freshness limit expires.

## Optional AnyTLS origin connection

Place [tauTIDE Alpha 2](https://github.com/tauCloud/tauTIDE/tree/v0.1.0-alpha.2) alongside this checkout. Configure with `--tide=y --tide_dir=../tauTIDE` and add the following table to a native TCP client configuration. Each assignment opens the configured fixed destination via an authenticated AnyTLS session. TLS verification stays enabled. This adapter rejects frp, UDP and server roles and never silently switches to direct dialing.

```toml
[anytls]
server = "127.0.0.1:8443"
server_name = "localhost"
password_file = "anytls.password"
ca_file = "ca.pem"
```

The library also accepts an injected asynchronous connector in `prepare_tunnels`. The client owns transport state for each generation.
