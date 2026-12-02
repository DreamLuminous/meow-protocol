# API 接入范围

## 用途

API 用于两件事：

1. 聊天室「提示回复」：生成 3 条短回复建议。
2. 主页「喵一句」/点击猫咪：生成一条趣味提醒文案。

离线喵语转码、UTF-8 / 摩斯电码互转、语音朗读都不调用 API。

## 兼容格式

采用 OpenAI Chat Completions 兼容格式：

```json
{
  "model": "gpt-4o-mini",
  "messages": [
    { "role": "system", "content": "You suggest short chat replies." },
    { "role": "user", "content": "Context: ...\nDraft: ..." }
  ]
}
```

内置模板：

| 模板 | 默认地址 | 默认模型 |
| --- | --- | --- |
| OpenAI | `https://api.openai.com/v1/chat/completions` | `gpt-4o-mini` |
| DeepSeek | `https://api.deepseek.com/chat/completions` | `deepseek-chat` |
| Ollama（本机） | `http://127.0.0.1:11434/v1/chat/completions` | `qwen2.5` |
| 自定义 | 用户填写 | 用户填写 |

## 安全与范围

- API Key 只保存在当前用户的 WebView 本地存储，不写入安装包、不上传到喵化协议服务器。
- 只有用户点击「提示回复」或主页「喵一句」/猫咪时才发起请求；默认不联网。
- 发送内容包括最近几条聊天消息和当前草稿，最多 1000 个 Unicode 字符；超时 20 秒。
- 不自动发送消息，不读取剪贴板、输入法统计或本地历史。
- 用户应自行确认服务商的隐私条款、计费和数据处理地区。
- 本项目不提供 API Key，也不对第三方模型输出负责。

## 当前状态

设置页提供模板、地址、模型和 Key 的保存/复制接入模板；聊天室「提示回复」会请求 3 条短回复，主页「喵一句」/点击猫咪会请求一条趣味提醒，失败时回退内置文案。受浏览器跨域策略影响，部分云服务需要自建中转或使用本机 Ollama。
