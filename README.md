# SumatraPDF 译读

Windows x64 的 SumatraPDF 3.6.1 非官方源码扩展。直接编入阅读器，不是可以加载到官方 EXE 的 DLL。原生获取 PDF 选区和行坐标，无需截图、剪贴板、后台服务或 Python 运行时。

双击单词查词，拖选短语和句子用 DeepSeek 翻译。通过「译读」菜单开启悬停译行，或在生词本中标记掌握情况、导出 CSV。需要带可复制文字层的文档，不改写原 PDF。

联网默认关闭。启用后会将选中的文字及可选的悬停行发送给对应服务。DeepSeek 密钥仅存入 Windows 凭据管理器。程序目录下的 `data/words.db` 包含个人生词，不提交到 Git。

## 词典

单词优先查询 [UApiPro](https://uapis.cn/en/docs/api-reference/get-dictionary-lookup)，缺词或失败时查询 [Open Dictionary](https://opendictionary.dev/) 英文释义。根据词条显示英美音标、词性、例句、词形、常用搭配。Open Dictionary 词条来源及许可见展开详情。两家都查不到时，可单独授权 DeepSeek 兜底，默认关闭。设置中的“测试词典”会分别向两家发送 `substantial`。

## 构建

仓库仅保留上游中改动的文件和新增代码。先下载 [SumatraPDF 3.6.1rel](https://github.com/sumatrapdfreader/sumatrapdf/archive/refs/tags/3.6.1rel.zip) 至 `build/sumatra.zip`，在仓库根目录执行以下命令补齐其余源码，**不要覆盖已修改的文件**：

```powershell
7z x build/sumatra.zip -obuild -aos
python native_build.py
```

运行 Python 之前按 [BUILD.md](BUILD.md) 配置编译器、SDK 和匹配的 MuPDF DLL。测试 PDF 在 `dist/ReadingTest.pdf`。使用说明见 [Reader/使用说明.txt](Reader/使用说明.txt)。

上游及修改版许可见 [GPLv3](Reader/COPYING)，另见 [AUTHORS](Reader/AUTHORS) 和 [JSON 许可](dist/JSON-LICENSE.txt)。
