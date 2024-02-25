# 检查 exe 的 DLL 依赖
param(
    [string]$ExePath = "cmake-build-debug\mygit.exe"
)

if (-not (Test-Path $ExePath)) {
    Write-Host "错误: $ExePath 不存在"
    exit 1
}

Write-Host "检查 $ExePath 的依赖..." -ForegroundColor Green

# 尝试使用 dumpbin (如果 Visual Studio 已安装)
$dumpbin = "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Tools\MSVC\*\bin\Hostx64\x64\dumpbin.exe"
$dumpbinPath = Get-ChildItem -Path $dumpbin -ErrorAction SilentlyContinue | Select-Object -First 1

if ($dumpbinPath) {
    Write-Host "`n使用 dumpbin 检查依赖:" -ForegroundColor Yellow
    & $dumpbinPath.FullName /dependents $ExePath
} else {
    Write-Host "`ndumpbin 不可用，尝试其他方法..." -ForegroundColor Yellow
    
    # 使用 objdump (MinGW)
    $objdump = "D:\tools\mingw64\bin\objdump.exe"
    if (Test-Path $objdump) {
        Write-Host "`n使用 objdump 检查依赖:" -ForegroundColor Yellow
        & $objdump -p $ExePath | Select-String -Pattern "DLL Name"
    } else {
        Write-Host "`n无法找到 dumpbin 或 objdump" -ForegroundColor Red
        Write-Host "请手动检查 DLL 依赖" -ForegroundColor Red
    }
}

Write-Host "`n文件信息:" -ForegroundColor Green
$file = Get-Item $ExePath
Write-Host "  大小: $([math]::Round($file.Length / 1MB, 2)) MB"
Write-Host "  路径: $($file.FullName)"

