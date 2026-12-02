# 原生集成输入法状态

## 正式路线

统一安装包采用“小狼毫 TSF 前端 + librime 引擎 + meow-bridge 提交转换”的组合：

- `weaselx64.dll`：源码构建的 TSF 文本服务，使用独立 CLSID `{75E97F12-6B41-42D2-9F74-21B2F8A911D4}` 和配置 `{A2F8A5C4-099B-44BF-84E5-33C85D4AF59E}`，不覆盖原有小狼毫。
- `RimeWithWeasel.dll` / `WeaselServer.exe`：负责 Rime 会话、候选和 IPC；IPC 窗口名为 `MeowProtocolIPCWindow_1.0`。
- `meow-bridge.dll`：在提交文本到达宿主前读取 AppState，按应用路由和输入模式决定是否追加喵化后缀，并写回统计。
- 桌面端 `meow.exe`：设置、基础适配、成就、密电和托盘入口。

`src/native_tsf.cpp`、`meow-input.dll` 是早期自研 TSF 试验线，仍保留在构建中用于 COM 测试，但统一安装包不注册它。

## 已实测

- Store 记事本：`nihao` + 空格 + `.` → `你好喵。`。
- 标准 Win32 `Edit` 隔离宿主 `meow_input_host.exe`：同样得到 `你好喵。`，说明经典 Edit 控件可以走 TSF，不再只依赖记事本基础适配。
- TSF 组件自动测试通过；核心测试覆盖提交转换依赖的 AppState、密文和统计逻辑。

## 未完成

- 微信、QQ、浏览器、Office/WPS、32 位程序、密码框未逐个实测。
- 候选窗仍是上游小狼毫样式，没有做完整换肤。
- 原生撤回只覆盖基础适配路径；输入法路径的撤回仍依赖宿主自己的撤销。
- 应用级 UIA、路径哈希和签名发布者识别未完成；当前以 exe 名称和标准控件类为主。
- 安装包覆盖安装与卸载回退仍需管理员确认后复测。

## 重新验证

```powershell
.\build-unified.ps1
.\build\Release\meow_activate_input.exe set
.\build\Release\meow_input_host.exe
```

在隔离宿主中输入 `nihao`，空格选词，再输入 `.`，预期文本为 `你好喵。`。
