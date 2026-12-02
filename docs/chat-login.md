# 聊天室与 Libera 登录

## 连接

- `irc.libera.chat:6697`，TLS；
- 默认频道 `#meowprotocol`（Meow Protocol | 喵化协议官方社区 | Open Source & Developer Culture）；
- 用户点击「连接 Libera」后才联网，不在安装/启动时自动连接。

## 两种模式

### 游客

- 默认生成 `meow-1234` 类昵称；
- 服务器允许游客时直接加入；
- 当前网络若要求 SASL，会显示明确提示并引导点「登录」。

### Libera 账号（SASL PLAIN）

- 点聊天室右上角「登录」，填写 Libera 账号和密码；
- 密码只在本次连接内存中使用，不写入配置、日志或安装包；
- 通过 `CAP REQ :sasl` → `AUTHENTICATE PLAIN` → `903` 完成认证；
- 904/905/906 显示认证失败，不自动重试。

不要内置维护者账号，也不要让所有用户共用 DreamLuminous 账号。

## 登录准备

1. 在 Libera 注册 NickServ 账号并完成邮箱验证；
2. 确认账号可在 <https://web.libera.chat/> 登录；
3. 在应用内点「登录」，输入同一个账号和密码；
4. 成功后自动加入 `#meowprotocol`。

## 安全

- 不保存密码；
- 不把认证数据写日志；
- 不关闭 TLS 证书校验；
- 服务器返回文本按纯文本渲染；
- 只接受当前频道消息；
- 单条消息限制长度，避免刷屏。

后续可选：Windows 凭据管理器、SASL EXTERNAL/SCRAM、断线重连和多频道。
