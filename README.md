# SumatraPDF 译读

在 Windows 64 位电脑上阅读英文 PDF：双击单词查词，拖选句子看中文，遇到生词点「不会」。**只查单词不需要 API Key；翻译短语和句子需要自己的 DeepSeek API Key。** 两种功能都需要联网。

**[下载便携版 SumatraPDF-Translate.zip](https://github.com/1131351687/SumatraPDF-Translate/releases/latest/download/SumatraPDF-Translate.zip)** · [所有版本](https://github.com/1131351687/SumatraPDF-Translate/releases) · [编译说明](BUILD.md)

这是基于 SumatraPDF 3.6.1 的非官方内置版，不是装进官方阅读器的 DLL。无需安装 Python、运行翻译助手或替换原版。译文临时显示在原文下方，空间不足时移到上方，不改写 PDF，也不进行整页双语排版。

## 第一次使用

1. 在发布页的 **Assets** 下载 `SumatraPDF-Translate.zip`。带 `-source` 的包和 GitHub 自动生成的 `Source code` 都是源码，不是运行包。
2. 将整个 ZIP 解压到可写目录，例如 `D:\Apps\SumatraTranslate`。不要在压缩包里运行，也不要单独移动 `SumatraPDF.exe`，它需要同目录的 `libmupdf.dll`。
3. 启动解压出来的 `SumatraPDF.exe`。首次会打开翻译设置。以后从左上角 **☰ → 译读 → 翻译设置** 进入。
4. **只查单词：** 密钥留空，勾选「启动时自动联网翻译」，点「保存」。以后启动自动沿用。打开同目录的 `ReadingTest.pdf`，双击 `entropy`，看到「熵」即表示成功。
5. **还要翻译句子：** 在翻译设置中填入 DeepSeek API Key，点「测试 DeepSeek」，确认返回中文后保存。拖选 `The system reaches thermal equilibrium`，译文应表达「系统达到热平衡」。DeepSeek 请求可能计费。

![双击 entropy 后展开详情，显示英美音标、中文释义、双语例句和搭配](dictionary.png)

## 阅读与复习

| 想做什么 | 操作 |
| --- | --- |
| 看音标、释义和例句 | 双击单词，点「例句与词形」展开。内容取决于词条。 |
| 翻译选区 | 拖选英文后松开鼠标。每次最多 2,000 个字符。 |
| 只在需要时翻译 | 取消「译读 → 划词自动翻译」，右键选区 →「翻译选中内容」。悬停是独立开关。 |
| 不划选就翻译当前行 | 开启「译读 → 悬停译行」，点空白处取消选区，将鼠标停在英文上约半秒，再等待网络响应。 |
| 记生词 | 成功查到的单词自动记录次数。点「不会」或「已掌握」标记；悬停和整句翻译不记入生词本。 |
| 复习或导出 | 「译读 → 生词本」可修改状态，点「导出 CSV」选择保存位置。 |

## 联网和费用

- **单词：** 先把单词发送给 [UApiPro](https://uapis.cn/en/docs/api-reference/get-dictionary-lookup)。缺词或请求失败时，再查 [Open Dictionary](https://opendictionary.dev/)，因此有时只显示英文释义。两家都不需要密钥。点「测试词典」会向两家发送 `substantial`。
- **短语和句子：** 发送给 DeepSeek。只有勾选「两家词典均未查到时改用 DeepSeek」后，查词失败才会转给它。此选项默认关闭。「测试 DeepSeek」会发送固定示例句。
- **隐私：** 启用悬停后，不用点击也可能发送鼠标下的整行英文。阅读敏感文件前，在设置中取消联网并保存。测试按钮仍会主动发送固定样例。译读功能使用 PDF 文本层，不上传整份 PDF 或截图。
- **密钥：** 测试 DeepSeek 或保存时写入 Windows 凭据管理器。留空不会删除已存密钥，需要删除时点「清除凭据」。不要把密钥放进仓库、截图或反馈内容中。

## 常见问题

| 现象 | 解决办法 |
| --- | --- |
| 左上角没有「译读」 | 可能打开了官方版或浏览器。先启动解压目录中的程序，再按 `Ctrl+O` 打开 PDF。需要双击 PDF 默认用译读版时，在 Windows「打开方式」里选择该 EXE 并设为始终使用。 |
| 示例能查词，自己的 PDF 不行 | 检查文字是否能选中且允许复制。纯扫描件要先做 OCR，本版不识别屏幕。 |
| 双击没反应 | 确认已保存联网授权，且「译读 → 划词自动翻译」已勾选。再用「测试词典」检查网络。 |
| 单词能查，句子不行 | 两者使用不同服务。检查 DeepSeek 密钥、余额和「测试 DeepSeek」结果。 |
| 显示 429 | 触发限流。程序会暂停请求对应词典一分钟，稍后再试。 |

## 备份与更新

关闭译读版，备份程序旁的 `data` 文件夹。`words.db` 存生词，`settings.ini` 存翻译偏好。若程序目录无法创建 `data`，检查 `%LOCALAPPDATA%\SumatraTranslate`。换电脑后需重新填写密钥。

更新时将新便携包解压到新目录，**首次启动前**把备份的 `data` 复制过去。确认生词本正常后，再将快捷方式指向新程序。不要用官方版覆盖译读版。

开发者请看 [BUILD.md](BUILD.md)。[GPLv3](Reader/COPYING) · [上游作者](Reader/AUTHORS) · [JSON 许可](dist/JSON-LICENSE.txt)
