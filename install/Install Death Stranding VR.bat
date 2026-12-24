<# : batch part. This file is both a bat file and a PowerShell script.
@echo off
setlocal
set "DSVR_BAT=%~f0"
set "DSVR_A1=%~1"
set "DSVR_A2=%~2"
powershell -NoProfile -ExecutionPolicy Bypass -Command "Invoke-Expression ([IO.File]::ReadAllText($env:DSVR_BAT))"
set "DSVR_CODE=%ERRORLEVEL%"
if not defined DSVR_NOPAUSE pause
exit /b %DSVR_CODE%
#>
# Death Stranding VR installer. Copies the mod's two files into the game's folder, or takes them out again.
# Double-click and type 1 to install or 2 to uninstall.
# From a command prompt: add uninstall to uninstall, and/or the game folder in double quotes to choose it yourself.
# It never runs or downloads anything, and never changes ds.exe or any other game file.
$ErrorActionPreference = 'Stop'
$here = Split-Path -LiteralPath $env:DSVR_BAT
# The mod's files sit in a files folder beside this bat in the release zip.
$filesDir = Join-Path $here 'files'
if (-not (Test-Path -LiteralPath $filesDir)) { $filesDir = $here }
$files = 'winhttp.dll', 'openxr_loader.dll'
$appId = '1850570'
$exeName = 'ds.exe'
$markerName = 'DeathStrandingVR.installed'
# The game saves the render size and window the mod asks for into settings.cfg. The mod keeps the player's own file once as
# settings.cfg.vrbak and puts these lines back at every start; after uninstall the bat does it once more, or the flat game
# can quit at start. streaming_memory_mb is the High-res textures setting's 4096.
$windowKeys = 'rendering_width', 'rendering_height', 'window_mode', 'window_left', 'window_top', 'window_right', 'window_bottom', 'streaming_memory_mb'
# Set to 0 by the mod in the game's profile (camera sway, camera turn easing, Login Upon Launch).
$profileKeys = 'CameraVibration', 'AutoLogin', 'CameraTurnAccel', 'CameraTurnBreak'

$uninstall = $env:DSVR_A1 -ieq 'uninstall'
$given = if ($uninstall) { $env:DSVR_A2 } else { $env:DSVR_A1 }
if (-not $env:DSVR_A1) {
    Write-Host 'Death Stranding VR'
    Write-Host ''
    Write-Host '  1  Install or update'
    Write-Host '  2  Uninstall'
    Write-Host ''
    $choice = Read-Host 'Type 1 or 2 and press Enter'
    if ($choice -eq '2') { $uninstall = $true } elseif ($choice -ne '1') { Write-Host 'Nothing done.'; exit 0 }
}

function Find-Game {
    $steam = $null
    foreach ($key in 'HKCU:\Software\Valve\Steam', 'HKLM:\SOFTWARE\WOW6432Node\Valve\Steam', 'HKLM:\SOFTWARE\Valve\Steam') {
        $item = Get-ItemProperty -LiteralPath $key -ErrorAction SilentlyContinue
        if ($item) {
            if ($item.SteamPath) { $steam = $item.SteamPath; break }
            if ($item.InstallPath) { $steam = $item.InstallPath; break }
        }
    }
    if (-not $steam) { return $null }
    $libraries = @($steam)
    $vdf = Join-Path $steam 'steamapps\libraryfolders.vdf'
    if (Test-Path -LiteralPath $vdf) {
        foreach ($match in [regex]::Matches([IO.File]::ReadAllText($vdf), '"path"\s+"([^"]+)"')) {
            $libraries += $match.Groups[1].Value -replace '\\\\', '\'
        }
    }
    foreach ($library in $libraries) {
        $manifest = Join-Path $library "steamapps\appmanifest_$appId.acf"
        if (Test-Path -LiteralPath $manifest) {
            $name = [regex]::Match([IO.File]::ReadAllText($manifest), '"installdir"\s+"([^"]+)"').Groups[1].Value
            $folder = Join-Path $library "steamapps\common\$name"
            if (Test-Path -LiteralPath (Join-Path $folder $exeName)) { return $folder }
        }
    }
    return $null
}

# The first quoted word of a settings line, as the mod reads it.
function Get-LineKey([string]$line) {
    $m = [regex]::Match($line, '"([^"]*)"')
    if ($m.Success) { return $m.Groups[1].Value }
    return ''
}

# Puts the lines named in $keys back from the .vrbak copy. Other lines (the player's later choices) stay.
function Restore-Lines([string]$path, [string]$backup, [string[]]$keys) {
    $old = @{}
    foreach ($line in [IO.File]::ReadAllLines($backup)) {
        $k = Get-LineKey $line
        if ($keys -contains $k) { $old[$k] = $line }
    }
    $lines = [IO.File]::ReadAllLines($path)
    $changed = 0
    for ($i = 0; $i -lt $lines.Length; $i++) {
        $k = Get-LineKey $lines[$i]
        if ($old.ContainsKey($k) -and $lines[$i] -ne $old[$k]) { $lines[$i] = $old[$k]; $changed++ }
    }
    if ($changed) { [IO.File]::WriteAllLines($path, $lines) }
    return $changed
}

function Test-OpenXrRuntime {
    $item = Get-ItemProperty -LiteralPath 'HKLM:\SOFTWARE\Khronos\OpenXR\1' -ErrorAction SilentlyContinue
    if (-not $item -or -not $item.ActiveRuntime) { return $null }
    return [string]$item.ActiveRuntime
}

function Test-SmartAppControl {
    $item = Get-ItemProperty -LiteralPath 'HKLM:\SYSTEM\CurrentControlSet\Control\CI\Policy' -ErrorAction SilentlyContinue
    return ($item -and $item.VerifiedAndReputablePolicyState -eq 1)
}

# True when the file is Death Stranding VR's own winhttp.dll (any version), not another mod's.
function Test-OurDll([string]$path) {
    if (-not (Test-Path -LiteralPath $path)) { return $false }
    $text = [Text.Encoding]::GetEncoding(28591).GetString([IO.File]::ReadAllBytes($path))
    return $text.Contains('DeathStrandingVR %s (build')
}

# True when this bat was opened from inside the zip: Windows and other zip programs then copy the bat alone to a temp folder.
function Test-InsideZip {
    if ($here -match '\.(zip|7z|rar)([\\/.]|$)') { return $true }
    foreach ($temp in $env:TEMP, $env:TMP, [IO.Path]::GetTempPath()) {
        if ($temp -and "$here\".StartsWith($temp.TrimEnd('\') + '\', [StringComparison]::OrdinalIgnoreCase)) { return $true }
    }
    return $false
}

function Show-MissingFiles([string[]]$missing) {
    Write-Host 'NOT INSTALLED. The mod files that belong with this bat were not found.' -ForegroundColor Yellow
    Write-Host "Missing: $($missing -join ', ')"
    Write-Host "This bat is running from: $here"
    Write-Host ''
    if (Test-InsideZip) {
        Write-Host 'It looks like you opened this bat from inside the zip. Windows then runs the bat alone, without the mod files.'
    } elseif (Test-Path -LiteralPath (Join-Path $here 'files')) {
        Write-Host 'The files folder is here, but not everything is in it. Either the zip was only partly extracted, or your antivirus'
        Write-Host 'removed a file. Look in Windows Security, Virus & threat protection, Protection history, or in your own antivirus.'
    } else {
        Write-Host 'There is no files folder next to this bat. The bat was moved or extracted without it.'
    }
    Write-Host ''
    Write-Host 'What to do:'
    Write-Host '  1. Find the DeathStrandingVR zip you downloaded. Right-click it and choose Extract All, then Extract.'
    Write-Host '  2. Open the new folder. Go in until you see this bat and a folder called files side by side.'
    Write-Host '  3. Double-click the bat there and type 1.'
    Write-Host 'Do not move or copy anything into the game folder yourself. The bat finds the game and does that.'
}

try {
    Write-Host 'Death Stranding VR'
    Write-Host ''
    if (-not $uninstall) {
        $missing = @($files | Where-Object {
            $path = Join-Path $filesDir $_
            # A bat moved into the game folder can sit beside another mod's winhttp.dll. That one does not count.
            -not (Test-Path -LiteralPath $path) -or ($_ -eq 'winhttp.dll' -and -not (Test-OurDll $path))
        })
        if ($missing.Count) { Show-MissingFiles $missing; exit 4 }
    }
    $game = if ($given) { $given.Trim('"') } else { Find-Game }
    if (-not $game -or -not (Test-Path -LiteralPath (Join-Path $game $exeName))) {
        Write-Host "Could not find Death Stranding Director's Cut (Steam)."
        Write-Host 'Run this from a command prompt with the game folder in double quotes after its name, for example:'
        Write-Host '  "Install Death Stranding VR.bat" "D:\SteamLibrary\steamapps\common\DEATH STRANDING DIRECTORS CUT"'
        exit 2
    }
    Write-Host "Game folder: $game"
    if (Get-Process -Name 'ds' -ErrorAction SilentlyContinue) {
        Write-Host 'The game is running. Close it and try again.'
        exit 3
    }
    $marker = Join-Path $game $markerName
    $chain = Join-Path $game 'winhttp_chain.dll'
    $cfg = Join-Path $game 'settings.cfg'
    $cfgBak = "$cfg.vrbak"

    if ($uninstall) {
        if (-not (Test-Path -LiteralPath $marker)) {
            Write-Host 'Death Stranding VR is not installed here (no DeathStrandingVR.installed file). Nothing removed.'
            exit 0
        }
        foreach ($file in $files) {
            $target = Join-Path $game $file
            if (Test-Path -LiteralPath $target) { Remove-Item -LiteralPath $target -Force; Write-Host "Removed $file" }
        }
        if (Test-OurDll $chain) {
            Remove-Item -LiteralPath $chain -Force
            Write-Host 'Removed winhttp_chain.dll (a copy of this mod)'
        } elseif (Test-Path -LiteralPath $chain) {
            Move-Item -LiteralPath $chain (Join-Path $game 'winhttp.dll') -Force
            Write-Host 'Put back the other mod''s winhttp.dll (it was kept as winhttp_chain.dll)'
        }
        if ((Test-Path -LiteralPath $cfg) -and (Test-Path -LiteralPath $cfgBak)) {
            $n = Restore-Lines $cfg $cfgBak $windowKeys
            Write-Host "Game window and render size put back in settings.cfg ($n lines)"
            Write-Host ''
            Write-Host 'The mod also set some of the game''s graphics for VR the first time it ran.'
            $answer = Read-Host 'Put back ALL your graphics settings from before the mod? This undoes changes you made since. (Y/N)'
            if ($answer -match '^[Yy]') {
                Copy-Item -LiteralPath $cfgBak $cfg -Force
                Write-Host 'settings.cfg put back as it was before the mod'
            }
            Remove-Item -LiteralPath $cfgBak -Force
        }
        $profiles = Join-Path $env:LOCALAPPDATA 'KojimaProductions\DeathStrandingDC'
        if (Test-Path -LiteralPath $profiles) {
            foreach ($dir in Get-ChildItem -LiteralPath $profiles -Directory) {
                $p = Join-Path $dir.FullName 'profile\game_settings.cfg'
                if ((Test-Path -LiteralPath $p) -and (Test-Path -LiteralPath "$p.vrbak")) {
                    $n = Restore-Lines $p "$p.vrbak" $profileKeys
                    Remove-Item -LiteralPath "$p.vrbak" -Force
                    if ($n) { Write-Host "Camera sway, camera turn easing and Login Upon Launch put back in profile $($dir.Name) ($n lines)" }
                }
            }
        }
        Remove-Item -LiteralPath $marker -Force
        Write-Host ''
        Write-Host 'Removed. Your mod settings file DeathStrandingVR.ini, the log DeathStrandingVR.log and any vrlab_snaps or vrlab_logs folders'
        Write-Host 'were left in the game folder. Delete them if you want.'
        exit 0
    }

    # Version 1.1 and older of this bat could rename the mod's own winhttp.dll to winhttp_chain.dll when the player had copied it
    # into the game folder by hand. The mod would then load itself twice, so that copy goes.
    if (Test-OurDll $chain) {
        Remove-Item -LiteralPath $chain -Force
        Write-Host 'Removed winhttp_chain.dll (a copy of this mod, left by an earlier try)'
    }
    # Another mod's winhttp.dll (ReShade, an ASI loader): kept as winhttp_chain.dll once, and the mod loads it.
    $target = Join-Path $game 'winhttp.dll'
    if ((Test-Path -LiteralPath $target) -and -not (Test-Path -LiteralPath $marker) -and -not (Test-OurDll $target)) {
        if (Test-Path -LiteralPath $chain) {
            Write-Host 'There is a winhttp.dll and a winhttp_chain.dll in the game folder already, from another mod.'
            Write-Host 'Remove or move one of them, then run this again.'
            exit 6
        }
        Move-Item -LiteralPath $target $chain
        Write-Host 'Another mod''s winhttp.dll was found. It is kept as winhttp_chain.dll and Death Stranding VR loads it.'
    }
    foreach ($file in $files) {
        $source = Join-Path $filesDir $file
        $target = Join-Path $game $file
        # Run from the game folder with the files already beside it: nothing to copy.
        if ((Resolve-Path -LiteralPath $filesDir).ProviderPath.TrimEnd('\') -ne (Resolve-Path -LiteralPath $game).ProviderPath.TrimEnd('\')) {
            Copy-Item -LiteralPath $source $target -Force
        }
        Unblock-File -LiteralPath $target -ErrorAction SilentlyContinue
        if (-not (Test-Path -LiteralPath $target)) {
            Write-Host "$file was removed from the game folder right after it was copied. Your antivirus probably did that."
            Write-Host 'Look in Windows Security, Virus & threat protection, Protection history, or in your own antivirus.'
            exit 5
        }
        $a = (Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash
        $b = (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash
        if ($a -ne $b) { Write-Host "$file did not copy correctly."; exit 5 }
        Write-Host "Installed $file"
    }
    Set-Content -LiteralPath $marker -Value 'Death Stranding VR is installed here. Run Install Death Stranding VR.bat and type 2 to remove it.'

    $runtime = Test-OpenXrRuntime
    Write-Host ''
    if ($runtime) {
        Write-Host "OpenXR runtime: $runtime"
    } else {
        Write-Host 'No OpenXR runtime is set on this PC. The game will start flat.'
        Write-Host 'Set one: in SteamVR, Settings, OpenXR, Set SteamVR as OpenXR Runtime. Or use Virtual Desktop''s VDXR.'
    }
    if (Test-SmartAppControl) {
        Write-Host ''
        Write-Host 'Windows Smart App Control is on. It can block the unsigned mod file, and then the game stays flat.'
    }
    Write-Host ''
    Write-Host 'Done. Start SteamVR or connect Virtual Desktop, then start the game from Steam.'
    Write-Host 'In the game, click and hold both thumbsticks for half a second for the VR menu (or press Insert).'
    exit 0
} catch {
    Write-Host "Something went wrong: $_"
    exit 1
}
