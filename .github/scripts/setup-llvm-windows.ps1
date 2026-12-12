#requires -Version 7.3
$ErrorActionPreference = 'Stop'
$version = $env:LLVM_VERSION
$sha256 = 'cd0b22824b56c238f1049d87d62e849469b1cc8e8101b594e1d96d66d12ddbac'
$msi = Join-Path $env:RUNNER_TEMP 'llvm.msi'
$root = Join-Path $env:RUNNER_TEMP 'llvm'

Invoke-WebRequest "https://github.com/llvm/llvm-project/releases/download/llvmorg-$version/LLVM-$version-win64.msi" -OutFile $msi
if ((Get-FileHash -LiteralPath $msi -Algorithm SHA256).Hash -ne $sha256) {
    throw "LLVM $version checksum mismatch"
}
$extract = Start-Process msiexec.exe -ArgumentList "/a `"$msi`" /qn TARGETDIR=`"$root`"" -WindowStyle Hidden -Wait -PassThru
if ($extract.ExitCode) {
    throw "LLVM extraction failed ($($extract.ExitCode))"
}
$clang = Get-ChildItem -LiteralPath $root -Recurse -File -Filter clang-cl.exe | Select-Object -First 1
if (!$clang) {
    throw 'clang-cl not found'
}
foreach ($tool in 'clang-scan-deps.exe', 'llvm-readobj.exe') {
    if (!(Test-Path -LiteralPath (Join-Path $clang.DirectoryName $tool) -PathType Leaf)) {
        throw "Missing LLVM tool $tool"
    }
}
$clang.DirectoryName >> $env:GITHUB_PATH
