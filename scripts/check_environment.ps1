$ErrorActionPreference = 'Continue'

$commands = @('git', 'cmake', 'ffmpeg', 'ffprobe')
foreach ($command in $commands) {
    $resolved = Get-Command $command -ErrorAction SilentlyContinue
    if ($resolved) {
        $version = & $command -version 2>$null | Select-Object -First 1
        Write-Host ("[OK] {0}: {1}" -f $command, $version)
    } else {
        Write-Host ("[MISSING] {0}" -f $command)
    }
}

Write-Host ""
Write-Host "The first four weeks can be completed without FFmpeg installed."
Write-Host "Install FFmpeg before starting Week 5."
