$ErrorActionPreference = "Stop"
if (!$env:WATCOM) { throw "Set WATCOM to your Open Watcom installation." }
$oldInclude = $env:INCLUDE
Push-Location $PSScriptRoot
try {
    $env:INCLUDE = Join-Path $env:WATCOM "h"
    New-Item -ItemType Directory -Force -Path build,bin | Out-Null
    Copy-Item -Path src/room.c,src/game.c,src/ship.c,src/deck.c,src/GAME.H,src/PLANS.H -Destination build
    Set-Location build
    & wcl -bt=dos -0 -mt -l=com -os -s -k4096 '-fe=GHOST.COM' '-fm=ghost.map' room.c game.c ship.c deck.c
    if ($LASTEXITCODE -ne 0) { throw "Watcom build failed ($LASTEXITCODE)" }
    Copy-Item -LiteralPath GHOST.COM -Destination ../bin/GHOST.COM
} finally {
    $env:INCLUDE = $oldInclude
    Pop-Location
}
