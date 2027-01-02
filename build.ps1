$ErrorActionPreference = "Stop"
if (!$env:WATCOM) { throw "Set WATCOM to your Open Watcom installation." }
$oldInclude = $env:INCLUDE
Push-Location $PSScriptRoot
try {
    $env:INCLUDE = Join-Path $env:WATCOM "h"
    New-Item -ItemType Directory -Force -Path build,bin | Out-Null
    Copy-Item -Path src/*.c,src/*.H -Destination build
    Set-Location build
    # -zm gives each function its own segment, so the linker can drop the
    # ones a standalone Ghost Ship never calls.
    foreach ($f in "room","game","ship","deck","pc") {
        & wcc -q -bt=dos -0 -ms -os -s -zm -wx "$f.c"
        if ($LASTEXITCODE -ne 0) { throw "Watcom compile failed on $f.c ($LASTEXITCODE)" }
    }
    @"
option quiet, eliminate, stack=4096, map=ghost.map
system com
name GHOST.COM
file room, game, ship, deck, pc
"@ | Set-Content -Encoding ascii ghost.lnk
    & wlink "@ghost.lnk"
    if ($LASTEXITCODE -ne 0) { throw "Watcom link failed ($LASTEXITCODE)" }
    Copy-Item -LiteralPath GHOST.COM -Destination ../bin/GHOST.COM
} finally {
    $env:INCLUDE = $oldInclude
    Pop-Location
}
