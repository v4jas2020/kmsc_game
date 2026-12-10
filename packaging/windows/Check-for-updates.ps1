param(
    [switch]$Automatic,
    [ValidateRange(0, 2147483647)][int]$GameProcessId = 0
)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms
function Show-Message([string]$message, [string]$title = 'KMSC Adventure updates') {
    [System.Windows.Forms.MessageBox]::Show($message, $title) | Out-Null
}
$mutex = [System.Threading.Mutex]::new($false, 'Local\SeaDevs-KMSC-Adventure-Update')
$ownsMutex = $false
try {
    try { $ownsMutex = $mutex.WaitOne(0) }
    catch [System.Threading.AbandonedMutexException] { $ownsMutex = $true }
    if (-not $ownsMutex) { exit 0 }
    $gameProcess = if ($GameProcessId) { Get-Process -Id $GameProcessId -ErrorAction SilentlyContinue }
    $installed = [version]((Get-Content -LiteralPath (Join-Path $PSScriptRoot 'installed-version.txt') -Raw).Trim())
    $headers = @{ 'User-Agent' = 'SeaDevs-KMSC-Adventure'; 'Accept' = 'application/vnd.github+json' }
    $release = Invoke-RestMethod -Uri 'https://api.github.com/repos/v4jas2020/kmsc_game/releases/latest' -Headers $headers -TimeoutSec 15
    $versionText = [string]$release.tag_name
    if ($versionText -notmatch '^v?(\d+\.\d+\.\d+)$') { throw 'The latest release does not have a supported version tag.' }
    $latest = [version]$Matches[1]
    if ($latest -le $installed) {
        if (-not $Automatic) { Show-Message "You have the latest version ($installed)." }
        exit 0
    }
    $assets = @($release.assets | Where-Object { $_.name -eq 'KMSC-Adventure-Windows-x64.msi' })
    if ($assets.Count -ne 1) { throw 'The latest release does not contain the expected Windows installer.' }
    $asset = $assets[0]
    $expectedUrl = "https://github.com/v4jas2020/kmsc_game/releases/download/$versionText/KMSC-Adventure-Windows-x64.msi"
    if ($asset.browser_download_url -cne $expectedUrl) { throw 'Unexpected installer download location.' }
    if ($asset.digest -notmatch '^sha256:([a-fA-F0-9]{64})$') { throw 'GitHub did not provide a SHA-256 digest for this installer.' }
    $expectedHash = $Matches[1]
    $answer = [System.Windows.Forms.MessageBox]::Show("Version $latest is available (installed: $installed). Download the installer? It will run after you close the game.", 'KMSC Adventure updates', 'YesNo', 'Question')
    if ($answer -ne [System.Windows.Forms.DialogResult]::Yes) { exit 0 }
    $folder = Join-Path ([System.IO.Path]::GetTempPath()) ('KMSC-update-' + [guid]::NewGuid().ToString())
    New-Item -ItemType Directory -Path $folder | Out-Null
    $msi = Join-Path $folder 'KMSC-Adventure-Windows-x64.msi'
    try {
        Invoke-WebRequest -Uri $asset.browser_download_url -Headers $headers -UseBasicParsing -TimeoutSec 120 -OutFile $msi
        if ((Get-FileHash -LiteralPath $msi -Algorithm SHA256).Hash -ne $expectedHash) { throw "The downloaded installer does not match GitHub's SHA-256 digest." }
        $installedSignature = Get-AuthenticodeSignature -FilePath (Join-Path $PSScriptRoot 'kmsc_game.exe')
        if ($installedSignature.Status -eq 'Valid') {
            $updateSignature = Get-AuthenticodeSignature -FilePath $msi
            if ($updateSignature.Status -ne 'Valid' -or
                $updateSignature.SignerCertificate.Subject -cne $installedSignature.SignerCertificate.Subject) {
                throw 'The downloaded installer does not have a valid signature from the installed publisher.'
            }
        }
        if ($gameProcess) { $gameProcess.WaitForExit() }
        $installer = Start-Process -FilePath (Join-Path ([Environment]::SystemDirectory) 'msiexec.exe') -ArgumentList @('/i', ('"' + $msi + '"')) -PassThru -Wait
        if ($installer.ExitCode -notin @(0, 1641, 3010, 1602)) {
            throw "Windows Installer returned error $($installer.ExitCode)."
        }
    } finally { Remove-Item -LiteralPath $folder -Recurse -Force -ErrorAction SilentlyContinue }
} catch {
    if (-not $Automatic -or $answer -eq [System.Windows.Forms.DialogResult]::Yes) {
        Show-Message "Could not check or install updates: $($_.Exception.Message)"
    }
    exit 1
} finally {
    if ($ownsMutex) { $mutex.ReleaseMutex() }
    $mutex.Dispose()
}
