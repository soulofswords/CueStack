# Runs the level QA personas, one editor session each, and reports how every run ended.
# Usage: powershell -NoProfile -File .\Scripts\run_playtest.ps1 -RunAll
#        powershell -NoProfile -File .\Scripts\run_playtest.ps1 -Persona chaos-monkey -Frames 1200
param(
    [string]$Persona = "speedrunner",
    [switch]$RunAll,
    [int]$Frames = 1800
)

$project = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$editor = "G:\Unreal engine\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$level = "/Game/Playtest/PlaytestLevel?Game=/Script/CueStack.PlaytestGameMode"
$personas = if ($RunAll) { @("speedrunner", "pace-keeper", "chaos-monkey", "completionist") } else { @($Persona) }
$summary = @()

foreach ($name in $personas) {
    $log = Join-Path $project "Saved\Logs\agent_$name.log"
    $result = Join-Path $project "Saved\Playtests\$name.result.json"
    Remove-Item $result -ErrorAction SilentlyContinue

    Write-Host "== $name"
    $started = Get-Date
    & cmd /c "`"$editor`" `"$project\CueStack.uproject`" `"$level`" -Game -windowed -resx=800 -resy=450 -nosplash -Persona=$name -PlaytestFrames=$Frames -abslog=`"$log`"" | Out-Null

    if (Test-Path $result) {
        $summary += Get-Content $result -Raw
        Write-Host (Get-Content $result -Raw)
    } else {
        $summary += "{""persona"":""$name"",""outcome"":""no result""}"
        Write-Host "{""persona"":""$name"",""outcome"":""no result""}"
    }
    Write-Host ("   took {0:N01}s, log {1}" -f ((Get-Date) - $started).TotalSeconds, $log)
}

Write-Host "== summary"
$summary | ForEach-Object { $_.Trim() }
