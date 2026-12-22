# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
#
# v0.1.0 Private RC: the owner's physical check, under twenty minutes, nothing installed or changed outside -Out.
#   A. The three APIs, the same scripted fight (story_fight.txt) at 60 Hz: one short warm-up, one measured run each.
#   B. IronPresent on DirectX 11: the same fight with G7's presenter, G6's, and none (COREGS_HW_PRESENT_CUSHION), G7 twice.
#   C. IronCheats: the fight with cheats on (ironcheats-prueba.ini) on Vulkan; the [cheats] line says what they did.
# Every run gets its own user folder under -Out (never the player's user/), the renderer's telemetry (IronProfile),
# the game's --diag summary and its stderr. No picture of the game is kept; the disc's executable the game caches is
# removed after each run.
#   powershell -ExecutionPolicy Bypass -File probar_rc.ps1 -Iso "D:\ISO\Tekken 5.iso" [-Frames 5400] [-Window] [-Only A|B|C]
param(
    [Parameter(Mandatory = $true)][string]$Iso,
    [int]$Frames = 5400,
    [string]$Scale = '1.25',
    [string]$Out = '',
    [string]$Only = '',
    [switch]$Window
)
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$app = Get-ChildItem (Join-Path (Split-Path -Parent $here) 'app') -Directory | Sort-Object Name -Descending | Select-Object -First 1
$exe = Join-Path $app.FullName 'tekken5.exe'
if (-not (Test-Path $exe)) { throw "No tekken5.exe in $($app.FullName)" }
if (-not (Test-Path $Iso)) { throw "No disc image at $Iso" }
$script = Join-Path $here 'story_fight.txt'
if (-not $Out) { $Out = Join-Path $here ('resultados-rc-' + (Get-Date -Format 'yyyyMMdd-HHmmss')) }
New-Item -ItemType Directory -Force $Out | Out-Null
$Out = (Resolve-Path $Out).Path

$gpu = Get-CimInstance Win32_VideoController | Select-Object Name, DriverVersion, DriverDate, CurrentHorizontalResolution, CurrentVerticalResolution, CurrentRefreshRate
$cpu = Get-CimInstance Win32_Processor | Select-Object Name, NumberOfCores, NumberOfLogicalProcessors, MaxClockSpeed
$cs = Get-CimInstance Win32_ComputerSystem | Select-Object Manufacturer, Model, TotalPhysicalMemory
$manifest = [ordered]@{
    tool = 'probar_rc 1'; started = (Get-Date -Format o); frames = $Frames; scale = $Scale; window = [bool]$Window
    exe = $exe; exe_sha256 = (Get-FileHash $exe -Algorithm SHA256).Hash.ToLower(); machine = $cs; cpu = $cpu; gpu = $gpu
    power_scheme = ((powercfg /getactivescheme) -join ' '); runs = @()
}
$ErrorActionPreference = 'Continue'
$caps = Join-Path $here 'irongs_caps.exe'
$path0 = $env:PATH; $env:PATH = $app.FullName + ';' + $env:PATH  # the Visual C++ runtime irongs_caps needs is beside the game
if (Test-Path $caps) { & $caps | Out-File -Encoding utf8 (Join-Path $Out 'caps.json') }
$env:PATH = $path0
dxdiag /t (Join-Path $Out 'dxdiag.txt') | Out-Null
$ErrorActionPreference = 'Stop'

$plan = @()
if (-not $Only -or $Only -eq 'A') {
    foreach ($a in 'vulkan', 'd3d12', 'd3d11') { $plan += @{ part = 'A'; name = "$a-previa"; api = $a; frames = 1500; cushion = '' } }
    foreach ($a in 'vulkan', 'd3d12', 'd3d11') { $plan += @{ part = 'A'; name = $a; api = $a; frames = $Frames; cushion = '' } }
}
if (-not $Only -or $Only -eq 'B') {
    foreach ($c in @(@('g7', ''), @('g6', 'g6'), @('ninguno', '0'), @('g7-otra', ''))) { $plan += @{ part = 'B'; name = 'dx11-colchon-' + $c[0]; api = 'd3d11'; frames = $Frames; cushion = $c[1] } }
}
if (-not $Only -or $Only -eq 'C') { $plan += @{ part = 'C'; name = 'trucos-vulkan'; api = 'vulkan'; frames = 3000; cushion = ''; cheats = $true } }

$n = 0
foreach ($c in $plan) {
    if ($n -gt 0) { Start-Sleep -Seconds 5 }
    $n++
    $run = Join-Path $Out ('{0:D2}-{1}' -f $n, $c.name)
    $user = Join-Path $Out ('u{0:D2}' -f $n)  # the same length every time: the game is given this path, which moves the guest's cycles
    $diag = Join-Path $run 'diag'
    New-Item -ItemType Directory -Force $user, $diag | Out-Null
    @(
        '# probar_rc: fixed settings for this run'
        ('window = {0}' -f $(if ($Window) { 'window' } else { 'fullscreen' }))
        'output = 1080'
        ('scale = {0}' -f $Scale)
        ('api = {0}' -f $c.api)
        'profile = 1'
        'video = 525p'
        'upscale = fsr'
        'monitor = off'
        'isa = auto'
        'threads = ee-vu-gs'
        'fast_boot = 0'
        'memory_card = 0'
        'diagnostics = 1'
    ) | Set-Content -Encoding ascii (Join-Path $user 'tekken5.ini')
    if ($c.cheats) { Copy-Item (Join-Path $here 'ironcheats-prueba.ini') (Join-Path $user 'ironcheats.ini') }
    # The A runs of each API share one shader cache, seeded from the package on the first: what a player's first fights get.
    $env:COREGS_HW_SHADER_CACHE = Join-Path $Out ('sombreadores-' + $c.api)
    if (-not (Test-Path $env:COREGS_HW_SHADER_CACHE)) { Copy-Item -Recurse (Join-Path $app.FullName 'shaders') $env:COREGS_HW_SHADER_CACHE -ErrorAction SilentlyContinue }
    $env:COREGS_HW_PROFILE_FILE = Join-Path $run 'perfil-irongs.jsonl'
    $env:T5_NO_DIALOGS = '1'
    if ($c.cushion) { $env:COREGS_HW_PRESENT_CUSHION = $c.cushion } else { Remove-Item Env:COREGS_HW_PRESENT_CUSHION -ErrorAction SilentlyContinue }
    Write-Host ('Prueba {0} de {1}: {2}' -f $n, $plan.Count, $c.name)
    $t0 = Get-Date
    $p = Start-Process -FilePath $exe -WorkingDirectory $app.FullName -PassThru -Wait `
        -ArgumentList @('--iso', "`"$Iso`"", '--user-dir', "`"$user`"", '--diag', "`"$diag`"", '--press-file', "`"$script`"", '--rtc', '1797672000', '--quit-at', $c.frames) `
        -RedirectStandardError (Join-Path $run 'stderr.txt') -RedirectStandardOutput (Join-Path $run 'stdout.txt')
    $manifest.runs += [ordered]@{ part = $c.part; name = $c.name; api = $c.api; cushion = $c.cushion; frames = $c.frames; exit = $p.ExitCode; seconds = [math]::Round(((Get-Date) - $t0).TotalSeconds, 1) }
    Remove-Item -Recurse -Force (Join-Path $user 'cache') -ErrorAction SilentlyContinue  # the disc's executable: the disc's content, not a result
    $manifest | ConvertTo-Json -Depth 6 | Out-File -Encoding utf8 (Join-Path $Out 'manifest.json')
}
Remove-Item Env:COREGS_HW_PROFILE_FILE, Env:COREGS_HW_SHADER_CACHE, Env:COREGS_HW_PRESENT_CUSHION, Env:T5_NO_DIALOGS -ErrorAction SilentlyContinue
$manifest.finished = (Get-Date -Format o)
$manifest | ConvertTo-Json -Depth 6 | Out-File -Encoding utf8 (Join-Path $Out 'manifest.json')

# A short summary for the screen, from each run's stderr: the presenter's line and IronCheats'.
$rows = foreach ($r in $manifest.runs) {
    $dir = Join-Path $Out ('{0:D2}-{1}' -f ([array]::IndexOf($manifest.runs, $r) + 1), $r.name)
    $err = Get-Content (Join-Path $dir 'stderr.txt') -ErrorAction SilentlyContinue
    $pres = $err | Where-Object { $_ -like '`[ironpresent`]*asked*' } | Select-Object -Last 1
    $asked = if ($pres -match 'asked (\d+)') { [int64]$Matches[1] } else { 0 }
    $lost = if ($pres -match 'behind\) (\d+)') { [int64]$Matches[1] } elseif ($pres -match 'not shown (\d+)') { [int64]$Matches[1] } else { $null }
    $summary = Join-Path $dir 'diag\summary.json'
    $s = if (Test-Path $summary) { Get-Content $summary -Raw | ConvertFrom-Json } else { $null }
    [pscustomobject]@{
        prueba = $r.name; salida = $r.exit; fps = $(if ($s) { $s.fps } else { '' }); tarde = $(if ($s) { $s.late_vblanks } else { '' })
        cortes_audio = $(if ($s) { $s.audio.underruns } else { '' }); no_mostradas = $lost
        porcentaje = $(if ($asked -gt 0 -and $lost -ne $null) { '{0:N3} %' -f (100.0 * $lost / $asked) } else { '' })
        trucos = (($err | Where-Object { $_ -like '`[cheats`] switch*' } | Select-Object -Last 1) -replace '^\[cheats\] ', '')
    }
}
$rows | Format-Table -AutoSize | Out-String -Width 220 | Tee-Object -FilePath (Join-Path $Out 'resumen.txt')
Write-Host "Resultados en $Out"
