param([switch]$Undo)
$ErrorActionPreference = 'Stop'
$folder = Join-Path $env:LOCALAPPDATA 'Programs\SumatraTranslate'
$exe = Join-Path $folder 'SumatraPDF-Learning.exe'
$shell = New-Object -ComObject WScript.Shell
$links = foreach ($kind in 'DesktopDirectory','Programs') {
    Join-Path ([Environment]::GetFolderPath($kind)) 'SumatraPDF 译读.lnk'
}
if ($Undo) {
    foreach ($link in $links) {
        if ((Test-Path $link) -and $shell.CreateShortcut($link).TargetPath -eq $exe) {
            Remove-Item -LiteralPath $link
        }
    }
} else {
    foreach ($link in $links) {
        if ((Test-Path $link) -and $shell.CreateShortcut($link).TargetPath -notin @($exe,(Join-Path $folder 'SumatraPDF-Dictionary.exe'),(Join-Path $folder 'SumatraPDF.exe'),(Join-Path $folder 'SumatraPDF-Translate.exe'),(Join-Path $folder 'SumatraPDF-Reader.exe'))) { throw $link }
    }
    New-Item -ItemType Directory -Path $folder -Force | Out-Null
    Copy-Item -LiteralPath "$PSScriptRoot\Reader\SumatraPDF.exe" -Destination $exe
    foreach ($file in 'libmupdf.dll','使用说明.txt','AUTHORS','COPYING','COPYING.BSD','JSON-LICENSE.txt','ReadingTest.pdf') {
        if ((Test-Path "$folder\$file") -and (Get-FileHash "$folder\$file").Hash -eq (Get-FileHash "$PSScriptRoot\Reader\$file").Hash) { continue }
        Copy-Item -LiteralPath "$PSScriptRoot\Reader\$file" -Destination $folder
    }
    if ((Get-FileHash $exe).Hash -ne (Get-FileHash "$PSScriptRoot\Reader\SumatraPDF.exe").Hash) { throw 'Reader mismatch' }
    foreach ($link in $links) {
        $shortcut = $shell.CreateShortcut($link)
        $shortcut.TargetPath = $exe
        $shortcut.WorkingDirectory = $folder
        $shortcut.Save()
    }
}
