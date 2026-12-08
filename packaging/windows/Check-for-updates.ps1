# Manually check the project's public GitHub Releases. No network access is
# performed by the game itself. Only download an MSI from the expected repo.
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms
function Show-Message([string]$message, [string]$title = 'KMSC Adventure updates') {
    [System.Windows.Forms.MessageBox]::Show($message, $title) | Out-Null
}
try {
    $installed = [version]((Get-Content -LiteralPath (Join-Path $PSScriptRoot 'installed-version.txt') -Raw).Trim())
    $headers = @{ 'User-Agent' = 'SeaDevs-KMSC-Adventure'; 'Accept' = 'application/vnd.github+json' }
    $release = Invoke-RestMethod -Uri 'https://api.github.com/repos/v4jas2020/kmsc_game/releases/latest' -Headers $headers
    $versionText = [string]$release.tag_name
    if ($versionText -notmatch '^v?(\d+\.\d+\.\d+)$') { throw 'The latest release does not have a supported version tag.' }
    $latest = [version]$Matches[1]
    if ($latest -le $installed) { Show-Message "You have the latest version ($installed)."; exit 0 }
    $assets = @($release.assets | Where-Object { $_.name -eq 'KMSC-Adventure-Windows-x64.msi' })
    if ($assets.Count -ne 1) { throw 'The latest release does not contain the expected Windows installer.' }
    $asset = $assets[0]
    if ($asset.browser_download_url -notmatch '^https://github\.com/v4jas2020/kmsc_game/releases/download/') { throw 'Unexpected installer download location.' }
    if ($asset.digest -notmatch '^sha256:([a-fA-F0-9]{64})$') { throw 'GitHub did not provide a SHA-256 digest for this installer.' }
    $expectedHash = $Matches[1]
    $answer = [System.Windows.Forms.MessageBox]::Show("Version $latest is available (installed: $installed). Download and run the installer?", 'KMSC Adventure updates', 'YesNo', 'Question')
    if ($answer -ne [System.Windows.Forms.DialogResult]::Yes) { exit 0 }
    $folder = Join-Path ([System.IO.Path]::GetTempPath()) ('KMSC-update-' + [guid]::NewGuid().ToString())
    New-Item -ItemType Directory -Path $folder | Out-Null
    $msi = Join-Path $folder 'KMSC-Adventure-Windows-x64.msi'
    try {
        Invoke-WebRequest -Uri $asset.browser_download_url -Headers $headers -OutFile $msi
        if ((Get-FileHash -LiteralPath $msi -Algorithm SHA256).Hash -ne $expectedHash) { throw 'The downloaded installer does not match GitHub’s SHA-256 digest.' }
        Start-Process -FilePath 'msiexec.exe' -ArgumentList @('/i', ('"' + $msi + '"')) -Wait
    } finally { Remove-Item -LiteralPath $folder -Recurse -Force -ErrorAction SilentlyContinue }
} catch {
    Show-Message "Could not check or install updates: $($_.Exception.Message)"
    exit 1
}
