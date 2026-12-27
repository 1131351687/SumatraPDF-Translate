# SumatraPDF 译读版

2026-12-22，基于 SumatraPDF 3.6.1rel，GPLv3。修改了 src 下的 Canvas、Menu、Selection、SumatraPDF、SumatraStartup、Tabs，增加 ReaderTranslate.h。embedded.cpp 以 EMBEDDED 模式引入 main.cpp，直接链接到阅读器。

Windows x64，Python 3.10+、PowerShell 7、7-Zip CLI。以下路径相对于项目根目录。

从 Release 下载 `SumatraPDF-Translate-source.zip` 并解压，已含修改后的上游源码。如果使用 git clone 或 GitHub 自动生成的 Source code，仓库仅含上游改动文件。先下载 [SumatraPDF 3.6.1rel](https://github.com/sumatrapdfreader/sumatrapdf/archive/refs/tags/3.6.1rel.zip) 至 `build/sumatra.zip`，执行 `7z x build/sumatra.zip -obuild -aos`，保留仓库中已修改的文件。重新打包时也需要该原始 ZIP。

1. 使用微软 VS 2022 Release 通道清单中的 VisualStudio.vsman 目录文件保存为 build/catalog.json，需包含 Microsoft.VC.14.44.17.14。运行 `pwsh -File toolchain.ps1` 提取 MSVC。
2. 将 NuGet 官方 Microsoft.Windows.SDK.CPP 和 Microsoft.Windows.SDK.CPP.x64 包（均为 10.0.26100.3916）分别解压至 build/sdk 和 build/libs。检查 build/sdk/c/Include/10.0.26100.0 和 build/libs/c/um/x64。
3. 使用官方 x64 SumatraPDF 3.6.1 的 libmupdf.dll，默认从 C:/Program Files/SumatraPDF 复制。其他目录请修改 native_build.py 末尾路径。不要混用其他版本。引擎源代码位于 build/sumatrapdf-3.6.1rel/mupdf，原版项目在 vs2022。
4. 运行 `python native_build.py`，输出 Reader/SumatraPDF.exe。修改阅读器头文件后请使用新的空 build/native 目录重建。发布时附上上游 AUTHORS、COPYING、COPYING.BSD、JSON-LICENSE.txt 和使用说明。
5. 可选界面测试需要 pywinauto、pywin32、Pillow，中文界面、画布宽 770 像素。先运行 `python native_build.py --fixture`，再运行 `python -X utf8 test_native.py --fresh`。测试使用鼠标、独立副本和样例文件，使用模拟响应验证分流。
6. 可选联网测试：正式版编译完成后运行 `python -X utf8 test_native.py --dictionary`，使用固定英文样例访问两家词典。服务内容可能变化。
7. 打包前将 `dist/ReadingTest.pdf` 复制至 `Reader/`，确认 `Reader/` 已包含许可文件、使用说明、正式版程序和 DLL。运行 `python package_reader.py` 生成便携包与完整源码包。
8. v0.3.0 的统计与高亮逻辑在 `learning.inl`。编译 fixture 后运行 `python -X utf8 test_learning.py`，独立测试旧库迁移、阈值、标记、屏幕像素、重启及跨文档筛选。
