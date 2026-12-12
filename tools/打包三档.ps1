$ErrorActionPreference = 'Continue'
$root = 'C:\Users\Administrator\Doubao\chats\2026-12-07\new-chat-2'
Set-Location $root

function 打包($ver, $stage, $withJre) {
    $dir = "$root\dist\B.L. $ver"
    Remove-Item $dir -Recurse -Force -ErrorAction SilentlyContinue
    New-Item -ItemType Directory -Force -Path $dir, "$dir\bl-src", "$dir\blc-src", "$dir\examples", "$dir\tools", "$dir\runtime\py3139" | Out-Null

    $vn = @{ 1 = "v060"; 2 = "v070"; 3 = "v080" }[$stage]
    Copy-Item "$root\out\$vn\bl.exe" $dir -Force
    Copy-Item "$root\out\$vn\blc.exe" $dir -Force
    Copy-Item "$root\bl.ico", "$root\blc.ico", "$root\README.md", "$root\B.L.语法草案.md", "$root\发布说明-$ver.md" $dir -Force
    Copy-Item "$root\bl-src\*.c", "$root\bl-src\*.h", "$root\bl-src\*.bat", "$root\bl-src\*.sh" "$dir\bl-src" -Force
    Copy-Item "$root\blc-src\*.c", "$root\blc-src\*.h", "$root\blc-src\*.bat" "$dir\blc-src" -Force
    Copy-Item "$root\blc-src\third_party" "$dir\blc-src\third_party" -Recurse -Force
    Copy-Item "$root\examples\*" "$dir\examples" -Force
    Copy-Item "$root\tools\*.py", "$root\tools\*.bat" "$dir\tools" -Force
    Copy-Item "$root\runtime\py3139\*" "$dir\runtime\py3139" -Force

    if ($withJre) {
        New-Item -ItemType Directory -Force -Path "$dir\runtime\jre21" | Out-Null
        Copy-Item "$root\runtime\jre21\*" "$dir\runtime\jre21" -Recurse -Force
    }

    Compress-Archive -Path "$dir\*" -DestinationPath "$root\dist\B.L. $ver win64.zip" -Force
    $zip = "$root\dist\B.L. $ver win64.zip"
    "== $ver  zip " + (Get-Item $zip).Length + " 字节  目录 " + [math]::Round(((Get-ChildItem $dir -Recurse -File | Measure-Object Length -Sum).Sum)/1MB,1) + " MB"
}

打包 '0.6.0' 1 $false
打包 '0.7.0' 2 $false
打包 '0.8.0' 3 $true

Get-ChildItem "$root\dist" -File | Select-Object Name, Length

