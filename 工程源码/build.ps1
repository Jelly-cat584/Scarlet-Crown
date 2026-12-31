param([string]$CompilerBin = 'C:\msys64\ucrt64\bin', [switch]$Test)
$ErrorActionPreference = 'Stop'
if (!(Test-Path -LiteralPath $CompilerBin) -and (Test-Path -LiteralPath 'D:\Qt\Tools\mingw1310_64\bin')) {
    $CompilerBin = 'D:\Qt\Tools\mingw1310_64\bin'
}
if (Test-Path -LiteralPath $CompilerBin) { $env:Path = "$CompilerBin;$env:Path" }
Push-Location -LiteralPath $PSScriptRoot
try {
    New-Item -ItemType Directory -Path .build -Force | Out-Null
    windres.exe -i crown.rc -o .build/icon.o -O coff
    if ($LASTEXITCODE) { throw 'windres failed' }
    $libs = Get-Item .build/libs.o -ErrorAction SilentlyContinue
    if (!$libs -or (Get-Item src/libraries.cpp,third_party/*.h | Where-Object LastWriteTime -gt $libs.LastWriteTime)) {
        g++.exe -std=c++20 -O2 -c src/libraries.cpp -o .build/libs.o
        if ($LASTEXITCODE) { throw 'library build failed' }
    }
    $rvo = Get-ChildItem -Path 'third_party/rvo2/*.cc'
    $rvoLib = Get-Item '.build/librvo2.a' -ErrorAction SilentlyContinue
    if (!$rvoLib -or (Get-ChildItem 'third_party/rvo2' | Where-Object LastWriteTime -gt $rvoLib.LastWriteTime)) {
        $rvoObjs = foreach ($file in $rvo) {
            $obj = ".build/rvo_$($file.BaseName).o"
            g++.exe -std=c++20 -O2 -DRVO_STATIC_DEFINE -c $file.FullName -o $obj
            if ($LASTEXITCODE) { throw "RVO2 compile failed for $file" }
            $obj
        }
        ar.exe rcs .build/librvo2.a @rvoObjs
        if ($LASTEXITCODE) { throw 'RVO2 archive failed' }
    }
    g++.exe -std=c++20 -O2 -DRVO_STATIC_DEFINE -static -s -mwindows -finput-charset=UTF-8 -fexec-charset=UTF-8 src/command/main.cpp .build/libs.o .build/icon.o .build/librvo2.a -o .build/March.exe -lopengl32 -lgdiplus -lgdi32 -lwinmm -lole32 -luuid -lshlwapi
    if ($LASTEXITCODE) { throw 'C++ build failed' }
    if ($Test) {
        g++.exe -std=c++20 -O2 tools/test_command.cpp -o .build/test.exe
        if ($LASTEXITCODE) { throw 'test build failed' }
        .build/test.exe
        if ($LASTEXITCODE) { throw 'battle tests failed' }
        g++.exe -std=c++20 -O2 -DRVO_STATIC_DEFINE tools/test_crossing.cpp .build/librvo2.a -o .build/crossing.exe
        if ($LASTEXITCODE) { throw 'crossing test build failed' }
        .build/crossing.exe
        if ($LASTEXITCODE) { throw 'crossing tests failed' }
    }
    New-Item -ItemType Directory -Path '..\绯冕' -Force | Out-Null
    Copy-Item -LiteralPath .build/March.exe -Destination '..\绯冕\绯冕.exe' -Force
    Copy-Item -LiteralPath crown.ico -Destination '..\绯冕\绯冕.ico' -Force
    Write-Output '已生成 绯冕\绯冕.exe'
} finally { Pop-Location }