# Meow IRC 技术方案

## 结论

采用 **Windows 原生 Winsock + SChannel + C++20 工作线程**，不引入 Boost.Asio/OpenSSL 运行时依赖。这样：

- 不增加安装包体积和第三方许可证；
- TLS 证书链与主机名校验由 Windows 证书基础设施完成；
- IRC 逻辑独立于 Meow Core，可单独关闭；
- WebView2 只负责聊天界面。

Boost.Asio + OpenSSL 同样是可行方案，但当前工程没有 OpenSSL 依赖，Winsock + SChannel 更容易保持构建可复现。

## 模块

```
src/irc/
  irc_client.hpp   // 对外接口：connect / sendChat / disconnect
  irc_client.cpp   // TCP、TLS、IRCv3 CAP/SASL、消息解析
```

`main.cpp`：

- 创建 `meow::irc::Client`；
- 接收 WebView2 的 `irc.connect` / `irc.send` / `irc.disconnect`；
- 通过 `PostMessage(WM_APP+8)` 把后台线程事件切回 UI 线程；
- 再用 `PostWebMessageAsJson` 推给前端。

## 消息协议

前端 → C++：

```json
{"type":"irc.connect","nickname":"...","channel":"#meowprotocol","account":"...","password":"..."}
{"type":"irc.send","channel":"#meowprotocol","text":"[UTF8] 喵…"}
{"type":"irc.disconnect"}
```

C++ → 前端：

```json
{"type":"irc.status","status":"connecting|tls|connected|joined|error|disconnected","detail":"..."}
{"type":"irc.message","channel":"#meowprotocol","nickname":"...","text":"[UTF8] ..."}
{"type":"irc.users","channel":"#meowprotocol","users":["@DreamLuminous","ChanServ"],"count":2}
{"type":"irc.notice","text":"..."}
```

接收文本始终按纯文本渲染，不拼 HTML。

## TLS

- `irc.libera.chat:6697`；
- SChannel 手动握手，自动 + 手动证书链/主机名校验；
- Libera 会发送 **CertificateRequest**；客户端生成临时自签名证书用于 TLS 客户端认证，不使用服务器证书校验绕过；
- 不关闭证书校验，不信任任意证书。

## SASL

支持 **SASL PLAIN**，流程：

```
CAP LS 302
NICK / USER
CAP REQ :sasl
AUTHENTICATE PLAIN
AUTHENTICATE <base64(\0account\0password)>
903 -> CAP END -> 001 -> JOIN #meowprotocol
```

- 账号/密码只在本次连接内存中使用；
- 不写入 settings、日志、安装包或 WebView localStorage；
- 904/905/906 提示“SASL 登录失败”，不无限重试；
- 未填写账号时走游客模式，服务器若要求 SASL 会明确提示。

## 默认频道

`#meowprotocol`，主题：

> Meow Protocol | 喵化协议官方社区 | Open Source & Developer Culture

用户点击「连接 Libera」后加入；不会在安装/启动时静默联网。

## 安全边界

- 不内置维护者账号密码；
- 不自动发送消息、不自动复读；
- 单条消息按 IRC 512 字节限制截断；
- 服务器 `PRIVMSG` 只接受当前频道；
- 不把 IRC 文本当 HTML；
- 连接失败/超时回退本地预览，可打开官方网页。

## 后续

- SASL EXTERNAL / SCRAM-SHA-512；
- Windows 凭据管理器保存账号；
- 成员列表、私聊、多频道、断线重连；
- 可选代理配置。
