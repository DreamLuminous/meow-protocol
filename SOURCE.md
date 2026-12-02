# 源码与构建

喵化协议自主开发部分采用 GPL-3.0-only，适用范围见 [LICENSE_SCOPE.md](LICENSE_SCOPE.md)。输入法、词典及其他第三方组件保留各自的版权和许可，见 [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt)。

## 对应源码

| 安装包中的组件 | 对应源码 | 许可 |
| --- | --- | --- |
| meow.exe、meow-bridge.dll | 本仓库对应发行标签的 src/、resources/、installer/ 与构建脚本 | GPL-3.0-only（自主部分） |
| meow-tsf.dll 及修改版小狼毫组件 | 同一 Release 中的 meow-weasel-source.zip | 上游 GPL-3.0 |
| rime.dll | 同一 Release 中的 librime-source.zip | 上游 BSD-3-Clause |
| 拼音方案与基础配置 | [朙月拼音](https://github.com/rime/rime-luna-pinyin)、[Rime 基础配置](https://github.com/rime/rime-prelude) | 各自的 LGPL-3.0 |

修改版小狼毫基于 0.17.4，采用独立的 TSF 标识、文件名和注册流程；构建时生成 weasel.props。librime 固定为 1.13.1。源码归档和许可文件随安装包提供；公开发行时，也将它们作为同一 Release 的附件上传。不可只发布安装包而省略对应源码。

## 复现构建

在 Windows 10/11 x64 安装 Visual Studio 2022 C++ 桌面开发组件、CMake，并准备 build-unified.ps1 中列出的固定版本归档。脚本先校验归档 SHA-256，再编译 librime、小狼毫及桌面端，运行自动测试，最后用 NSIS 生成统一安装包。

    .\build.ps1
    .\build-unified.ps1

-SkipSourceBuild 只用于复用本机已经编译的输入法组件；公开发行须运行完整构建并验证安装、升级和卸载。构建结果位于 release-unified/。第三方依赖的版本与来源见 [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt)。
