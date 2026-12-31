# 对接网关与可选传输

[English](INTEGRATION.md) · [tauPORT](../README.zh-CN.md) · [上手](tutorial/README.zh-CN.md)

## 向同机网关发布原生 TCP 站点

tauPORT 服务端可以把已认证的站点目录授权导出为签名快照。网关根据本地路由策略连接回环入口，只需快照签名密钥。隧道令牌、客户端凭据和 TLS 私钥留给 tauPORT。

在[服务端示例](../examples/server.toml)现有的 `[[tunnel]]` 下继续添加以下字段。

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

在[客户端示例](../examples/client.toml)中添加对应的发布信息。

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

### 导出条件

- 仅适用于有目录授权、固定回环入口为 `127.0.0.1` 或 `[::1]` 的原生 TCP 服务端。`export_file` 和 `export_key_file` 一起设置，每个标签独占输出文件。相对路径从服务端配置目录解析。
- `site.key` 为单行随机文本，32 到 128 字节，读取时去掉末尾 CR 和 LF。只与本地网关共享，禁止复用隧道令牌。
- 输出目录必须已存在，支持硬链接与原子改名，并只允许服务端运维用户写入。启动时会验证已有快照的签名、节点和标签。不会覆盖无关文件或链接。
- 在线换钥时同步更新密钥并重载服务端与网关。离线更换前先移走旧快照。

### 版本与可用性

服务端每 200 ms 检查状态，正常工作时至少每秒发布一次。快照包含节点、标签、固定回环目标、Unix 毫秒时间戳、注册代次、可用性、源站状态和完整对象版本列表。有效授权和空闲工作连接同时存在时，站点才可用。

注册被替换、换凭据和 tauPORT 重启会改变注册代次。客户端只更新对象版本时，代次保持不变。每次变更都要递增 `revision`。提高 `site_version` 后可以移除旧对象，最多发布 128 条精确路径。撤回站点时提高版本并设置 `withdrawn = true`。

### 读取快照

首行为 64 个小写十六进制字符，末尾一个 LF。签名按 HMAC-SHA256 计算，输入为以单个 LF 结尾的 ASCII 前缀 `tauport/site-directory/v1\n` 和头部之后的紧凑 JSON 原始字节，末尾没有换行。解析前先验签，再核对预期身份、回环目标与时效。正常停止或移除导出会写入离线快照。异常退出或文件系统错误时旧快照可能留存，所以网关还要检查时效。

## 可选 AnyTLS 回源

将 [tauTIDE Alpha 2](https://github.com/tauCloud/tauTIDE/tree/v0.1.0-alpha.2) 放在同级目录。配置 `--tide=y --tide_dir=../tauTIDE`，在原生 TCP 客户端配置里加入以下表。

```toml
[anytls]
server = "127.0.0.1:8443"
server_name = "localhost"
password_file = "anytls.password"
ca_file = "ca.pem"
```

每次分配都通过认证的 AnyTLS 会话连接固定目标并验证 TLS。该适配器拒绝 frp、UDP 和服务端角色，连接失败不会转为直连。嵌入式库也可在 `prepare_tunnels` 注入异步连接器。各代传输状态由客户端持有。
