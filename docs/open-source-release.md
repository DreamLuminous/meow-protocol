# GitHub 发布检查

GitHub 是主仓库，Gitee 同步相同源码、标签和发行文件。发布内容包括项目源码、统一安装包、修改版小狼毫对应源码、librime 源码、许可副本和校验值。

## 许可

- 自主开发代码、界面资源和文档：GPL-3.0-only，见根目录 LICENSE、NOTICE、LICENSE_SCOPE.md。
- 修改版小狼毫：保留上游 GPL-3.0、版权声明及对应源码。
- librime：保留 BSD-3-Clause 版权、许可和免责声明。
- 拼音方案、词典、基础配置和其他依赖：逐项遵照 THIRD_PARTY_NOTICES.txt 与 THIRD_PARTY_LICENSES/。
- 不以本项目许可替换任何上游许可，不以 RIME、小狼毫或其他上游项目的名义宣传。

## 构建与检查

1. 在干净环境运行 build.ps1、build-unified.ps1，确认 Release x64 构建与自动测试通过。
2. 安装包须包含 LICENSE.txt、NOTICE.txt、SOURCE.md、THIRD_PARTY_NOTICES.txt、THIRD_PARTY_LICENSES/、各组件许可，以及两个源码 zip。
3. 测试首次安装、覆盖升级、输入法注册和选择、记事本及至少一个外部应用输入、卸载及再次安装。
4. 核对 release-unified/SHA256SUMS.txt 与三个发行文件一致。
5. 检查 README、[使用手册](user-guide.md)、[发行说明](beta-0.1-release.md) 与实际界面和功能一致。

## 上传

1. 在 GitHub 创建公开仓库，推送源码与对应版本标签；deps/、build/、release-*/ 不提交。
2. 同一 GitHub Release 上传 meow-setup-v0.1-x64.exe、meow-weasel-source.zip、librime-source.zip 和 SHA256SUMS.txt。
3. 使用 [发行说明](beta-0.1-release.md) 作为 Release 说明，标明修改版小狼毫及源码位置。
4. 将相同提交、标签和发行文件同步到 Gitee。

发布前的具体版本号与文件名以实际构建产物为准。不要先标记发行完成，再补传对应源码。
