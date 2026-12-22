$ErrorActionPreference = 'Stop'
Set-Location "$PSScriptRoot/build"
$catalog = Get-Content catalog.json -Raw | ConvertFrom-Json -AsHashtable
foreach($part in 'Tools.HostX64.TargetX64.base','Tools.HostX64.TargetX64.Res.base','CRT.Headers.base','CRT.x64.Store.base','CRT.x64.Desktop.base','CRT.Headers.Resources.base'){
    $item = $catalog.packages | Where-Object { $_.id -eq "Microsoft.VC.14.44.17.14.$part" -and (!$_.language -or $_.language -eq 'en-US') }
    foreach($pkg in $item.payloads){
        $file = "$part.zip"
        if(!(Test-Path $file)){curl.exe -fsSL --retry 2 $pkg.url -o $file}
        if ((Get-FileHash $file).Hash -ne $pkg.sha256){throw $part}
        7z x $file '-oVCtools' 'Contents/VC/*' -aos -bso0
        if($LASTEXITCODE){throw $part}
    }
}
