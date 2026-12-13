# Doodle Jump Deluxe - GitHub Release updater
# Install this file next to RunGame.bat. The packaged game is stored in .\Game.

$ErrorActionPreference = 'Stop'

$RepositoryOwner = 'gopro13695-maker'
$RepositoryName = 'doodlejumpdeluxe'
$ReleaseAssetName = 'DoodleJumpDeluxe-Windows.zip'
$ChecksumAssetName = 'DoodleJumpDeluxe-Windows.zip.sha256'
$GameExecutableName = 'DoodleJumpDeluxe.exe'

$InstallRoot = $PSScriptRoot
$GameDirectory = Join-Path $InstallRoot 'Game'
$VersionFile = Join-Path $InstallRoot 'InstalledVersion.txt'
$ApiUrl = "https://api.github.com/repos/$RepositoryOwner/$RepositoryName/releases/latest"
$Headers = @{
    'User-Agent' = 'DoodleJumpDeluxe-Updater'
    'Accept' = 'application/vnd.github+json'
}

function Read-LocalVersion {
    if (Test-Path -LiteralPath $VersionFile) {
        return (Get-Content -LiteralPath $VersionFile -Raw).Trim()
    }
    return ''
}

function Stop-WithMessage([string]$Message) {
    Write-Host ''
    Write-Host $Message -ForegroundColor Red
    Write-Host ''
    [void](Read-Host 'Press Enter to close')
    exit 1
}

try {
    Write-Host 'Doodle Jump Deluxe - checking for updates' -ForegroundColor Cyan
    Write-Host 'GitHub: ' -NoNewline
    Write-Host "$RepositoryOwner/$RepositoryName"

    # Do not replace game files while the game is still running.
    $RunningGame = Get-Process -Name ([IO.Path]::GetFileNameWithoutExtension($GameExecutableName)) -ErrorAction SilentlyContinue
    if ($RunningGame) {
        Write-Host 'The game is currently running. Close it before updating.' -ForegroundColor Yellow
        [void](Read-Host 'After closing the game, press Enter')
        $RunningGame = Get-Process -Name ([IO.Path]::GetFileNameWithoutExtension($GameExecutableName)) -ErrorAction SilentlyContinue
        if ($RunningGame) {
            Stop-WithMessage 'The game is still running. No files were changed.'
        }
    }

    $Release = Invoke-RestMethod -Uri $ApiUrl -Headers $Headers -TimeoutSec 60
    $RemoteVersion = [string]$Release.tag_name
    if ([string]::IsNullOrWhiteSpace($RemoteVersion)) {
        throw 'GitHub returned a release without a version tag.'
    }

    $LocalVersion = Read-LocalVersion
    $GameExecutable = Join-Path $GameDirectory $GameExecutableName
    $NeedsUpdate = ($LocalVersion -ne $RemoteVersion) -or (-not (Test-Path -LiteralPath $GameExecutable))

    if ($NeedsUpdate) {
        Write-Host "Installed version: $(if ($LocalVersion) { $LocalVersion } else { 'not installed' })"
        Write-Host "Available version: $RemoteVersion" -ForegroundColor Green

        $GameAsset = @($Release.assets | Where-Object { $_.name -eq $ReleaseAssetName } | Select-Object -First 1)
        $HashAsset = @($Release.assets | Where-Object { $_.name -eq $ChecksumAssetName } | Select-Object -First 1)

        if (-not $GameAsset -or -not $GameAsset[0]) {
            throw "Release asset '$ReleaseAssetName' was not found. Attach it to the latest published GitHub Release."
        }
        if (-not $HashAsset -or -not $HashAsset[0]) {
            throw "Checksum asset '$ChecksumAssetName' was not found. Attach it to the same GitHub Release."
        }

        $WorkDirectory = Join-Path $env:TEMP ("DoodleJumpDeluxe_Update_" + [Guid]::NewGuid().ToString('N'))
        $StagingDirectory = Join-Path $InstallRoot ('.Game_staging_' + [Guid]::NewGuid().ToString('N'))
        $BackupDirectory = Join-Path $InstallRoot ('.Game_backup_' + [Guid]::NewGuid().ToString('N'))
        New-Item -ItemType Directory -Path $WorkDirectory -Force | Out-Null

        try {
            $ArchivePath = Join-Path $WorkDirectory $ReleaseAssetName
            $ChecksumPath = Join-Path $WorkDirectory $ChecksumAssetName

            Write-Host 'Downloading game package...'
            Invoke-WebRequest -Uri $GameAsset[0].browser_download_url -Headers $Headers -OutFile $ArchivePath -TimeoutSec 900
            Invoke-WebRequest -Uri $HashAsset[0].browser_download_url -Headers $Headers -OutFile $ChecksumPath -TimeoutSec 60

            $ChecksumText = Get-Content -LiteralPath $ChecksumPath -Raw
            $ExpectedHashMatch = [regex]::Match($ChecksumText, '(?i)\b[0-9a-f]{64}\b')
            if (-not $ExpectedHashMatch.Success) {
                throw 'The downloaded checksum file does not contain a valid SHA-256 hash.'
            }

            $ActualHash = (Get-FileHash -LiteralPath $ArchivePath -Algorithm SHA256).Hash
            if ($ActualHash -ne $ExpectedHashMatch.Value) {
                throw 'The downloaded game package failed SHA-256 verification. The installed game was not changed.'
            }

            Write-Host 'Checksum verified. Extracting update...'
            New-Item -ItemType Directory -Path $StagingDirectory -Force | Out-Null
            Expand-Archive -LiteralPath $ArchivePath -DestinationPath $StagingDirectory -Force

            $StagedExecutable = Join-Path $StagingDirectory $GameExecutableName
            $StagedEngineDirectory = Join-Path $StagingDirectory 'Engine'
            if (-not (Test-Path -LiteralPath $StagedExecutable -PathType Leaf)) {
                throw "The package must contain '$GameExecutableName' in its root folder."
            }
            if (-not (Test-Path -LiteralPath $StagedEngineDirectory -PathType Container)) {
                throw "The package must contain the Unreal 'Engine' folder next to the executable."
            }

            # Move the old version aside first. If activation fails, restore it.
            $HadPreviousGame = Test-Path -LiteralPath $GameDirectory
            if ($HadPreviousGame) {
                Move-Item -LiteralPath $GameDirectory -Destination $BackupDirectory
            }

            try {
                Move-Item -LiteralPath $StagingDirectory -Destination $GameDirectory
                Set-Content -LiteralPath $VersionFile -Value $RemoteVersion -Encoding ASCII
            }
            catch {
                if (Test-Path -LiteralPath $GameDirectory) {
                    Remove-Item -LiteralPath $GameDirectory -Recurse -Force
                }
                if ($HadPreviousGame -and (Test-Path -LiteralPath $BackupDirectory)) {
                    Move-Item -LiteralPath $BackupDirectory -Destination $GameDirectory
                }
                throw
            }

            if (Test-Path -LiteralPath $BackupDirectory) {
                Remove-Item -LiteralPath $BackupDirectory -Recurse -Force
            }

            Write-Host "Updated to $RemoteVersion" -ForegroundColor Green
        }
        finally {
            if (Test-Path -LiteralPath $StagingDirectory) {
                Remove-Item -LiteralPath $StagingDirectory -Recurse -Force
            }
            if (Test-Path -LiteralPath $WorkDirectory) {
                Remove-Item -LiteralPath $WorkDirectory -Recurse -Force
            }
        }
    }
    else {
        Write-Host "The game is already up to date ($LocalVersion)." -ForegroundColor Green
    }

    if (-not (Test-Path -LiteralPath $GameExecutable)) {
        throw "The game executable was not found: $GameExecutable"
    }

    Write-Host 'Starting game...'
    Start-Process -FilePath $GameExecutable -WorkingDirectory $GameDirectory
}
catch {
    Stop-WithMessage ("Update failed: " + $_.Exception.Message)
}
