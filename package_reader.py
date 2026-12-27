"""Package only release files and the upstream source overlay."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED

root = Path(__file__).resolve().parent
reader = root / "Reader"
with ZipFile(root / "SumatraPDF-Translate.zip", "w", ZIP_DEFLATED) as out:
    for name in ("SumatraPDF.exe","libmupdf.dll","ReadingTest.pdf","AUTHORS",
                 "COPYING","COPYING.BSD","JSON-LICENSE.txt","使用说明.txt"):
        out.write(reader / name, name)

with ZipFile(root / "build/sumatra.zip") as base, ZipFile(
    root / "SumatraPDF-Translate-source.zip", "w", ZIP_DEFLATED, compresslevel=3
) as out:
    for name in base.namelist():
        if not name.endswith("/"):
            out.write(root / "build" / name, "build/" + name)
    for name in ("main.cpp","embedded.cpp","learning.inl","test_learning.py","README.md","dictionary.png","BUILD.md","test_native.py",
                 "Reader/AUTHORS","Reader/COPYING","Reader/COPYING.BSD",
                 "toolchain.ps1","native_build.py","reader-entry.ps1","package_reader.py",
                 "Reader/使用说明.txt","build/sumatrapdf-3.6.1rel/src/ReaderTranslate.h",
                 "build/json.hpp","build/sqlite3.h","dist/ReadingTest.pdf","dist/JSON-LICENSE.txt"):
        out.write(root / name, name)
