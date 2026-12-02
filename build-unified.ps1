param([switch]$SkipSourceBuild)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$vswhere = 'C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe'
$vs = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw 'Visual Studio C++ tools are required.' }
$vcvars = Join-Path $vs 'VC\Auxiliary\Build\vcvars64.bat'
$cmake = Join-Path $vs 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
$msbuild = Join-Path $vs 'MSBuild\Current\Bin\MSBuild.exe'
$boost = Join-Path $root 'deps\boost_1_88_0'
$librime = Join-Path $root 'deps\librime-1.13.1'
$weasel = Join-Path $root 'deps\weasel-0.17.4'
$sevenZip = Join-Path $root 'deps\7zip-tool\7z.exe'
$staging = Join-Path $root 'release-unified'
$archives = @{
    'boost_1_88_0.7z' = 'E84A33716A31C1C8CB00783A411630D41C008E9364002DC0FE55AEA4F54F4726'
    'librime-1.13.1.zip' = '74137E477D6C1284536E50D5A1019ED6EF3D9A5A83C70A42B7FC6CE430C90111'
    'rime-deps-1.13.1-x64.7z' = '3EDE059E6C1F4CDD5843CED3205F76666B706E5F55CCF8E56E2D04791A376FF6'
    'weasel-0.17.4.zip' = 'BECDA44927A96E9662FC1ACA4D5DF344C300EFC0ADED9B48E0F6C685072E067B'
    'nsis-3.11.zip' = 'C7D27F780DDB6CFFB4730138CD1591E841F4B7EDB155856901CDF5F214394FA1'
}
foreach ($entry in $archives.GetEnumerator()) {
    $file = Join-Path $root ('deps\' + $entry.Key)
    if (-not (Test-Path $file) -or (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -ne $entry.Value) {
        throw "Pinned archive missing or mismatched: $($entry.Key)"
    }
}

function Invoke-Checked([string]$command) {
    # Let cmd merge stderr; CMake/MSBuild warnings must not trip PowerShell Stop.
    & cmd.exe /d /s /c "`"$vcvars`" && $command 2>&1"
    if ($LASTEXITCODE -ne 0) { throw "Command failed ($LASTEXITCODE): $command" }
}

if (-not $SkipSourceBuild) {
    if (-not (Test-Path (Join-Path $boost 'boost\version.hpp'))) {
        $archive = Join-Path $root 'deps\boost_1_88_0.7z'
        if (-not (Test-Path $archive)) { throw 'Official Boost 1.88.0 source archive is missing.' }
        & $sevenZip x $archive ("-o" + (Join-Path $root 'deps')) -y | Out-Null
        if ($LASTEXITCODE -ne 0) { throw 'Boost source extraction failed.' }
    }
    if (-not (Test-Path (Join-Path $boost 'stage\lib\libboost_regex-vc143-mt-s-x64-1_88.lib'))) {
        Invoke-Checked "cd /d `"$boost`" && call bootstrap.bat && b2.exe -j6 --with-filesystem --with-json --with-locale --with-regex --with-serialization --with-system --with-thread toolset=msvc-14.3 address-model=64 link=static runtime-link=static stage"
    }
    $rimeBuild = Join-Path $root 'build\librime-source'
    Invoke-Checked "`"$cmake`" -S `"$librime`" -B `"$rimeBuild`" -A x64 -DBUILD_TEST=OFF -DBUILD_STATIC=ON -DBUILD_SHARED_LIBS=ON -DENABLE_LOGGING=ON -DCMAKE_PREFIX_PATH=`"$librime`" -DBOOST_ROOT=`"$boost`" -DBoost_ROOT=`"$boost`" -DBoost_LIBRARY_DIR_RELEASE=`"$boost\stage\lib`""
    Invoke-Checked "`"$cmake`" --build `"$rimeBuild`" --config Release --target rime -- /m:1 /v:minimal"
    $rimeDll = Get-ChildItem $rimeBuild -Recurse -Filter rime.dll | Where-Object { $_.FullName -like '*Release*' } | Select-Object -First 1
    $rimeLib = Get-ChildItem $rimeBuild -Recurse -Filter rime.lib | Where-Object { $_.FullName -like '*Release*' } | Select-Object -First 1
    if (-not $rimeDll -or -not $rimeLib) { throw 'Source-built librime outputs were not found.' }
    New-Item -ItemType Directory -Path (Join-Path $weasel 'librime\include'),(Join-Path $weasel 'lib64'),(Join-Path $weasel 'output') -Force | Out-Null
    Copy-Item (Join-Path $librime 'include\*') (Join-Path $weasel 'librime\include') -Recurse -Force
    Copy-Item (Join-Path $librime 'src\rime_api.h') (Join-Path $weasel 'librime\include\rime_api.h') -Force
    Copy-Item (Join-Path $librime 'src\rime_levers_api.h') (Join-Path $weasel 'librime\include\rime_levers_api.h') -Force
    Copy-Item $rimeLib.FullName (Join-Path $weasel 'lib64\rime.lib') -Force
    Copy-Item $rimeDll.FullName (Join-Path $weasel 'output\rime.dll') -Force
    $properties = Get-Content (Join-Path $weasel 'weasel.props.template') -Raw
    foreach ($item in @(@('$BOOST_ROOT',$boost),@('$PLATFORM_TOOLSET','v143'),@('$VERSION_MAJOR','0'),@('$VERSION_MINOR','17'),@('$VERSION_PATCH','4'),@('$PRODUCT_VERSION','0.17.4.0'),@('$FILE_VERSION','0.17.4.0'))) {
        $properties = $properties.Replace($item[0],$item[1])
    }
    Set-Content -LiteralPath (Join-Path $weasel 'weasel.props') -Value $properties -Encoding utf8
    Invoke-Checked "`"$msbuild`" `"$weasel\weasel.sln`" /p:Configuration=Release /p:Platform=x64 /m:1 /v:minimal"
}

& $cmake -S $root -B (Join-Path $root 'build') -A x64 -DBUILD_TESTING=ON
if ($LASTEXITCODE -ne 0) { throw 'Desktop configure failed.' }
& $cmake --build (Join-Path $root 'build') --config Release -- /m:1 /v:minimal
if ($LASTEXITCODE -ne 0) { throw 'Desktop build failed.' }
& (Join-Path (Split-Path $cmake) 'ctest.exe') --test-dir (Join-Path $root 'build') -C Release --output-on-failure
if ($LASTEXITCODE -ne 0) { throw 'Desktop tests failed.' }

New-Item -ItemType Directory -Path $staging -Force | Out-Null
Copy-Item (Join-Path $root 'build\Release\meow.exe') (Join-Path $staging 'meow.exe') -Force
Copy-Item (Join-Path $root 'build\Release\meow_migrate_native.exe') (Join-Path $staging 'meow_migrate_native.exe') -Force
$weaselStaging = Join-Path $staging 'weasel'
New-Item -ItemType Directory -Path $weaselStaging -Force | Out-Null
Copy-Item (Join-Path $root 'build\Release\meow-bridge.dll') (Join-Path $weaselStaging 'meow-bridge.dll') -Force
foreach ($file in 'weaselx64.dll','WeaselServer.exe','WeaselDeployer.exe','rime.dll') {
    $source = Join-Path $weasel "output\$file"
    if (-not (Test-Path $source)) { throw "Source-built Weasel artifact missing: $file" }
    Copy-Item $source (Join-Path $weaselStaging $file) -Force
}
# Use a separate TSF file name so upgrades can replace it while old DLLs are loaded.
Copy-Item (Join-Path $weasel 'output\weaselx64.dll') (Join-Path $weaselStaging 'meow-tsf.dll') -Force
Get-ChildItem (Join-Path $weasel 'output') -File | Where-Object { $_.Extension -in '.dll','.exe','.ime' } | ForEach-Object { Copy-Item $_.FullName (Join-Path $weaselStaging $_.Name) -Force }
New-Item -ItemType Directory -Path (Join-Path $weaselStaging 'data') -Force | Out-Null
Copy-Item (Join-Path $root 'deps\runtime-all\data\*') (Join-Path $weaselStaging 'data') -Recurse -Force
Copy-Item (Join-Path $weasel 'output\data\*') (Join-Path $weaselStaging 'data') -Recurse -Force

# Default to Simplified Chinese: move luna_pinyin_simp to the front of schema_list.
$defaultData = Join-Path $weaselStaging 'data\default.yaml'
if (Test-Path $defaultData) {
    $defaultText = [System.IO.File]::ReadAllText($defaultData, [System.Text.Encoding]::UTF8)
    $defaultText = $defaultText -replace '(?m)^  - schema: luna_pinyin\r?\n  - schema: luna_pinyin_simp', "  - schema: luna_pinyin_simp`r`n  - schema: luna_pinyin"
    [System.IO.File]::WriteAllText($defaultData, $defaultText, (New-Object System.Text.UTF8Encoding($false)))
}

Copy-Item (Join-Path $weasel 'LICENSE.txt') (Join-Path $staging 'WEASEL-LICENSE.txt') -Force
Copy-Item (Join-Path $librime 'LICENSE') (Join-Path $staging 'LIBRIME-LICENSE.txt') -Force
Copy-Item (Join-Path $root 'THIRD_PARTY_NOTICES.txt') (Join-Path $staging 'THIRD_PARTY_NOTICES.txt') -Force
Copy-Item (Join-Path $root 'QRCODEGEN-LICENSE.txt') (Join-Path $staging 'QRCODEGEN-LICENSE.txt') -Force
Copy-Item (Join-Path $root 'LUNA-PINYIN-LICENSE.txt') (Join-Path $staging 'LUNA-PINYIN-LICENSE.txt') -Force
Copy-Item (Join-Path $root 'RIME-PRELUDE-LICENSE.txt') (Join-Path $staging 'RIME-PRELUDE-LICENSE.txt') -Force
Copy-Item (Join-Path $root 'LICENSE') (Join-Path $staging 'LICENSE.txt') -Force
Copy-Item (Join-Path $root 'LICENSE_SCOPE.md') (Join-Path $staging 'LICENSE_SCOPE.md') -Force
Copy-Item (Join-Path $root 'NOTICE') (Join-Path $staging 'NOTICE.txt') -Force
Copy-Item (Join-Path $root 'SOURCE.md') (Join-Path $staging 'SOURCE.md') -Force
Copy-Item (Join-Path $boost 'LICENSE_1_0.txt') (Join-Path $staging 'BOOST-LICENSE.txt') -Force
Copy-Item (Join-Path $root 'deps\phc-winner-argon2-20190702\LICENSE') (Join-Path $staging 'ARGON2-LICENSE.txt') -Force
Copy-Item (Join-Path $root 'deps\Microsoft.Web.WebView2.1.0.4370.26\LICENSE.txt') (Join-Path $staging 'WEBVIEW2-LICENSE.txt') -Force
Copy-Item (Join-Path $root 'deps\runtime-all\7-zip-license.txt') (Join-Path $staging '7ZIP-LICENSE.txt') -Force
Copy-Item (Join-Path $root 'deps\runtime-all\COPYING-curl.txt') (Join-Path $staging 'CURL-LICENSE.txt') -Force
Copy-Item (Join-Path $root 'WINSPARKLE-LICENSE.txt') (Join-Path $staging 'WINSPARKLE-LICENSE.txt') -Force
$sourcePaths = @('include','resource','RimeWithWeasel','WeaselDeployer','WeaselIME','WeaselIPC','WeaselIPCServer','WeaselServer','WeaselSetup','WeaselTSF','WeaselUI','weasel.sln','weasel.props.template','LICENSE.txt','README.md') |
    ForEach-Object { Join-Path $weasel $_ }
Compress-Archive -Path $sourcePaths -DestinationPath (Join-Path $staging 'meow-weasel-source.zip') -Force
Copy-Item (Join-Path $root 'deps\librime-1.13.1.zip') (Join-Path $staging 'librime-source.zip') -Force

$makensis = Join-Path $root 'deps\nsis-3.11\Bin\makensis.exe'
if (-not (Test-Path $makensis)) { throw 'NSIS 3.11 portable compiler is missing.' }
# NSIS Unicode needs a BOM; normalize it before compiling.
$nsi = Join-Path $root 'installer\meow-unified.nsi'
$nsiText = [System.IO.File]::ReadAllText($nsi, [System.Text.Encoding]::UTF8)
[System.IO.File]::WriteAllText($nsi, $nsiText, (New-Object System.Text.UTF8Encoding($true)))
& $makensis $nsi
if ($LASTEXITCODE -ne 0) { throw 'Unified installer build failed.' }
$assets = @('meow-setup-v0.1-x64.exe', 'meow-weasel-source.zip', 'librime-source.zip')
$checksums = foreach ($asset in $assets) {
    $hash = (Get-FileHash -LiteralPath (Join-Path $staging $asset) -Algorithm SHA256).Hash.ToLowerInvariant()
    "$hash  $asset"
}
[System.IO.File]::WriteAllLines((Join-Path $staging 'SHA256SUMS.txt'), $checksums, (New-Object System.Text.UTF8Encoding($false)))
Write-Host (Join-Path $staging 'meow-setup-v0.1-x64.exe')
