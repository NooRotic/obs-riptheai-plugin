# obs-plugin-cleanup.ps1
# Interactive OBS plugin cleanup script for portable installs
# Reviews each plugin, shows what files it has, asks Y/N to remove
#
# Usage: powershell -ExecutionPolicy Bypass -File obs-plugin-cleanup.ps1
# Or:    .\obs-plugin-cleanup.ps1 -OBSRoot "M:\[Magi] Streaming\_ROTIC_REBOOT\OBS\obs_portable\obs-studio"

param(
    [string]$OBSRoot = "M:\[Magi] Streaming\_ROTIC_REBOOT\OBS\obs_portable\obs-studio"
)

$PluginDir = Join-Path $OBSRoot "obs-plugins\64bit"
$DataDir   = Join-Path $OBSRoot "data\obs-plugins"
$BackupDir = Join-Path $OBSRoot "_plugin-backup"

# ── Plugin categories ──────────────────────────────────────────
# NEVER_REMOVE: OBS core modules + critical dependencies
# SAFE_REMOVE: Known unnecessary for this setup
# DEPENDENCY: Support DLLs used by other plugins (not OBS modules)

$NeverRemove = @(
    # OBS Core
    "obs-browser.dll", "obs-ffmpeg.dll", "obs-filters.dll", "obs-outputs.dll",
    "obs-transitions.dll", "obs-text.dll", "obs-x264.dll", "obs-nvenc.dll",
    "win-capture.dll", "win-dshow.dll", "win-wasapi.dll",
    "image-source.dll", "text-freetype2.dll", "rtmp-services.dll", "frontend-tools.dll",
    "nv-filters.dll", "vlc-video.dll",
    # Critical integrations
    "obs-websocket.dll"
)

$Dependencies = @(
    # These are NOT OBS plugins — they are DLL dependencies
    "chrome_elf.dll", "libcef.dll", "libEGL.dll", "libGLESv2.dll",
    "SDL2.dll", "DirectML.dll",
    "cublas64_12.dll", "cublasLt64_12.dll", "cudart64_12.dll"
)

$SafeRemove = @{
    "aja.dll"                = "AJA capture card — you don't have AJA hardware"
    "aja-output-ui.dll"      = "AJA output UI — paired with aja.dll"
    "decklink.dll"           = "Blackmagic DeckLink — you don't have DeckLink hardware"
    "decklink-output-ui.dll" = "DeckLink output UI — paired with decklink.dll"
    "decklink-captions.dll"  = "DeckLink captions — paired with decklink.dll"
    "coreaudio-encoder.dll"  = "CoreAudio AAC — macOS encoder, doesn't work on Windows"
    "obs-qsv11.dll"          = "Intel QuickSync — you have NVIDIA RTX 4080 Super, not Intel GPU"
}

$PluginInfo = @{
    "3d-effect.dll"              = @{ Name="3D Effect (Exeldro)";          Status="KEEP — core of your camera system";    Risk="HIGH" }
    "audio-monitor.dll"          = @{ Name="Audio Monitor (Exeldro)";      Status="Useful — advanced audio routing";      Risk="LOW" }
    "downstream-keyer.dll"       = @{ Name="Downstream Keyer (Exeldro)";   Status="KEEP — persistent overlays";          Risk="HIGH" }
    "draw-dock.dll"              = @{ Name="Draw Dock (Exeldro)";          Status="Useful — live annotation";             Risk="LOW" }
    "dynamic-delay.dll"          = @{ Name="Dynamic Delay (Exeldro)";      Status="Rarely used — per-source delay";       Risk="LOW" }
    "freeze-filter.dll"          = @{ Name="Freeze Filter (Exeldro)";      Status="Useful — freeze frame effects";        Risk="LOW" }
    "gradient-source.dll"        = @{ Name="Gradient Source (Exeldro)";    Status="Useful — gradient backgrounds";        Risk="LOW" }
    "input-overlay.dll"          = @{ Name="Input Overlay";                Status="Shows keyboard/controller input";      Risk="LOW" }
    "loupedeck-obsc6eb.dll"      = @{ Name="Loupedeck OBS";               Status="Controller integration — do you have a Loupedeck?"; Risk="LOW" }
    "markdown.dll"               = @{ Name="Markdown Source";              Status="Useful — formatted text overlays";     Risk="LOW" }
    "move-transition.dll"        = @{ Name="Move Transition (Exeldro)";    Status="KEEP — core animation engine";         Risk="HIGH" }
    "obs-advanced-masks.dll"     = @{ Name="Advanced Masks";               Status="KEEP — shaped webcam reveals";         Risk="MEDIUM" }
    "obs-composite-blur.dll"     = @{ Name="Composite Blur";              Status="KEEP — depth of field effects";         Risk="MEDIUM" }
    "obs-doom-transition.dll"    = @{ Name="Doom Transition";              Status="Fun — Doom-style scene transition";    Risk="LOW" }
    "obs-loudness-dock.dll"      = @{ Name="Loudness Dock";               Status="Audio LUFS meter dock";                Risk="LOW" }
    "obs-multisource-effect.dll" = @{ Name="Multi Source Effect";          Status="Source compositing";                   Risk="LOW" }
    "obs-noise.dll"              = @{ Name="Noise Source";                 Status="Procedural noise generator";           Risk="LOW" }
    "obs-quick-access-utility.dll" = @{ Name="Quick Access Utility";      Status="Quick source access dock";             Risk="LOW" }
    "obs-retro-effects.dll"      = @{ Name="Retro Effects";               Status="KEEP — CRT/VHS effects";               Risk="MEDIUM" }
    "obs-riptheai-plugin.dll"    = @{ Name="RipTheAI Plugin";             Status="KEEP — YOUR plugin!";                   Risk="HIGH" }
    "obs-shaderfilter.dll"       = @{ Name="Shader Filter (Exeldro)";     Status="KEEP — custom shader effects";          Risk="HIGH" }
    "obs-soundboard.dll"         = @{ Name="Soundboard";                  Status="Sound effects board";                  Risk="LOW" }
    "obs-vst.dll"                = @{ Name="VST Plugin Host";             Status="VST audio effects — do you use any?";  Risk="LOW" }
    "obs-webrtc.dll"             = @{ Name="WebRTC Output";               Status="WHIP streaming — do you use WebRTC?";  Risk="LOW" }
    "obs_google_caption_plugin.dll" = @{ Name="Google Captions";          Status="Live captions — ACCESSIBILITY (C.O.D.A.)"; Risk="HIGH" }
    "pixel-art.dll"              = @{ Name="Pixel Art";                    Status="Retro pixel effect";                   Risk="LOW" }
    "record-rename.dll"          = @{ Name="Record Rename";               Status="Auto-rename recordings";               Risk="LOW" }
    "recursion-effect.dll"       = @{ Name="Recursion Effect (Exeldro)";  Status="KEEP — infinite mirror/portal";         Risk="MEDIUM" }
    "replay-buffer-move-to-folder.dll" = @{ Name="Replay Buffer Move";   Status="Move replay files to folder";          Risk="LOW" }
    "replay-source.dll"          = @{ Name="Replay Source (Exeldro)";     Status="KEEP — instant replay";                 Risk="MEDIUM" }
    "shadertastic.dll"           = @{ Name="Shadertastic";                Status="KEEP — face tracking + temporal effects"; Risk="MEDIUM" }
    "source-clone.dll"           = @{ Name="Source Clone (Exeldro)";      Status="Useful — clone sources with different filters"; Risk="LOW" }
    "source-copy.dll"            = @{ Name="Source Copy (Exeldro)";       Status="Useful — clipboard for sources/filters"; Risk="LOW" }
    "source-dock.dll"            = @{ Name="Source Dock (Exeldro)";       Status="Useful — pin source preview to dock";   Risk="LOW" }
    "source-profiler.dll"        = @{ Name="Source Profiler (Exeldro)";   Status="KEEP — performance monitoring UI";      Risk="MEDIUM" }
    "source-record.dll"          = @{ Name="Source Record (Exeldro)";     Status="Record individual sources";            Risk="LOW" }
    "source-switcher.dll"        = @{ Name="Source Switcher (Exeldro)";   Status="Auto-switch between sources";          Risk="LOW" }
    "streamup.dll"               = @{ Name="StreamUP";                    Status="Plugin manager + tools suite";         Risk="LOW" }
    "StreamDeckPlugin.dll"       = @{ Name="Stream Deck";                 Status="KEEP — Elgato Stream Deck";             Risk="HIGH" }
    "time-warp-scan.dll"         = @{ Name="Time Warp Scan";              Status="TikTok-style warp effect";             Risk="LOW" }
    "transition-table.dll"       = @{ Name="Transition Table (Exeldro)";  Status="KEEP — per-scene transition overrides"; Risk="MEDIUM" }
    "vinci-flow.dll"             = @{ Name="VinciFlow";                   Status="Animated lower thirds/graphics";       Risk="LOW" }
    "waveform.dll"               = @{ Name="Waveform Visualizer";         Status="Audio spectrum display";               Risk="LOW" }
}

# ── Functions ──────────────────────────────────────────────────

function Get-PluginFiles {
    param([string]$PluginName)

    $baseName = [System.IO.Path]::GetFileNameWithoutExtension($PluginName)
    $files = @()

    # DLL in obs-plugins/64bit/
    $dllPath = Join-Path $PluginDir $PluginName
    if (Test-Path $dllPath) { $files += $dllPath }

    # Data folder in data/obs-plugins/
    $dataPath = Join-Path $DataDir $baseName
    if (Test-Path $dataPath) { $files += $dataPath }

    # Some plugins have alternate data folder names
    $altNames = @{
        "3d-effect.dll" = "3d-effect"
        "StreamDeckPlugin.dll" = @("StreamDeck", "StreamDeckPlugin")
        "obs_google_caption_plugin.dll" = "obs_google_caption_plugin"
    }

    if ($altNames.ContainsKey($PluginName)) {
        $names = $altNames[$PluginName]
        if ($names -is [string]) { $names = @($names) }
        foreach ($alt in $names) {
            $altPath = Join-Path $DataDir $alt
            if ((Test-Path $altPath) -and ($altPath -notin $files)) {
                $files += $altPath
            }
        }
    }

    return $files
}

function Remove-Plugin {
    param(
        [string]$PluginName,
        [string[]]$Files
    )

    foreach ($file in $Files) {
        $dest = $file.Replace($OBSRoot, $BackupDir)
        $destDir = Split-Path $dest -Parent

        if (-not (Test-Path $destDir)) {
            New-Item -ItemType Directory -Path $destDir -Force | Out-Null
        }

        Move-Item -Path $file -Destination $dest -Force
        Write-Host "  MOVED: $file" -ForegroundColor DarkGray
        Write-Host "     -> $dest" -ForegroundColor DarkGray
    }
}

# ── Main ───────────────────────────────────────────────────────

Write-Host ""
Write-Host "=============================================" -ForegroundColor Cyan
Write-Host "  OBS Plugin Cleanup — Interactive Review" -ForegroundColor Cyan
Write-Host "=============================================" -ForegroundColor Cyan
Write-Host ""
Write-Host "OBS Root: $OBSRoot" -ForegroundColor Gray
Write-Host "Backup:   $BackupDir" -ForegroundColor Gray
Write-Host ""
Write-Host "Plugins are MOVED to backup (not deleted)." -ForegroundColor Yellow
Write-Host "To restore, copy files back from _plugin-backup." -ForegroundColor Yellow
Write-Host ""

if (-not (Test-Path $PluginDir)) {
    Write-Host "ERROR: Plugin directory not found: $PluginDir" -ForegroundColor Red
    exit 1
}

# Scan for orphaned data folders (data exists but no DLL)
Write-Host "── Orphaned Data Folders (no matching DLL) ──" -ForegroundColor Magenta
$dataFolders = Get-ChildItem -Path $DataDir -Directory -ErrorAction SilentlyContinue
$pluginDlls = Get-ChildItem -Path $PluginDir -Filter "*.dll" -ErrorAction SilentlyContinue | ForEach-Object { $_.BaseName }

foreach ($folder in $dataFolders) {
    $name = $folder.Name
    # Check if any DLL matches this data folder
    $hasPlugin = $pluginDlls | Where-Object { $_ -eq $name -or $_ -like "*$name*" }
    if (-not $hasPlugin) {
        $size = (Get-ChildItem -Path $folder.FullName -Recurse -ErrorAction SilentlyContinue | Measure-Object -Property Length -Sum).Sum
        $sizeMB = [math]::Round($size / 1MB, 1)
        Write-Host ""
        Write-Host "  ORPHAN: $name ($sizeMB MB)" -ForegroundColor Yellow
        Write-Host "  Path:   $($folder.FullName)" -ForegroundColor Gray

        $choice = Read-Host "  Remove orphaned data folder? (y/N)"
        if ($choice -eq 'y' -or $choice -eq 'Y') {
            Remove-Plugin -PluginName $name -Files @($folder.FullName)
            Write-Host "  REMOVED" -ForegroundColor Green
        } else {
            Write-Host "  KEPT" -ForegroundColor Cyan
        }
    }
}

# Phase 1: Auto-remove safe-to-remove plugins
Write-Host ""
Write-Host "── Safe to Remove (no hardware match) ──" -ForegroundColor Red
foreach ($dll in $SafeRemove.Keys | Sort-Object) {
    $reason = $SafeRemove[$dll]
    $files = Get-PluginFiles -PluginName $dll

    if ($files.Count -eq 0) { continue }

    Write-Host ""
    Write-Host "  $dll" -ForegroundColor Yellow
    Write-Host "  Reason: $reason" -ForegroundColor Gray
    Write-Host "  Files:  $($files.Count)" -ForegroundColor Gray
    foreach ($f in $files) { Write-Host "    $f" -ForegroundColor DarkGray }

    $choice = Read-Host "  Remove? (Y/n)"
    if ($choice -ne 'n' -and $choice -ne 'N') {
        Remove-Plugin -PluginName $dll -Files $files
        Write-Host "  REMOVED" -ForegroundColor Green
    } else {
        Write-Host "  KEPT" -ForegroundColor Cyan
    }
}

# Phase 2: Review all other plugins
Write-Host ""
Write-Host "── Plugin Review ──" -ForegroundColor Cyan

$allDlls = Get-ChildItem -Path $PluginDir -Filter "*.dll" | Sort-Object Name

foreach ($dll in $allDlls) {
    $name = $dll.Name

    # Skip core, dependencies, and already-handled safe-remove
    if ($name -in $NeverRemove) { continue }
    if ($name -in $Dependencies) { continue }
    if ($SafeRemove.ContainsKey($name)) { continue }

    $info = $PluginInfo[$name]
    $files = Get-PluginFiles -PluginName $name

    Write-Host ""
    if ($info) {
        $riskColor = switch ($info.Risk) {
            "HIGH"   { "Red" }
            "MEDIUM" { "Yellow" }
            "LOW"    { "Green" }
            default  { "White" }
        }
        Write-Host "  $($info.Name)" -ForegroundColor White
        Write-Host "  DLL:    $name" -ForegroundColor Gray
        Write-Host "  Status: $($info.Status)" -ForegroundColor $riskColor
        Write-Host "  Risk:   $($info.Risk)" -ForegroundColor $riskColor
    } else {
        Write-Host "  UNKNOWN PLUGIN: $name" -ForegroundColor Magenta
    }

    Write-Host "  Files:  $($files.Count)" -ForegroundColor Gray
    foreach ($f in $files) { Write-Host "    $f" -ForegroundColor DarkGray }

    if ($info -and $info.Risk -eq "HIGH") {
        Write-Host "  ** RECOMMENDED: KEEP **" -ForegroundColor Red
    }

    $choice = Read-Host "  Remove? (y/N)"
    if ($choice -eq 'y' -or $choice -eq 'Y') {
        Remove-Plugin -PluginName $name -Files $files
        Write-Host "  REMOVED" -ForegroundColor Green
    } else {
        Write-Host "  KEPT" -ForegroundColor Cyan
    }
}

# Summary
Write-Host ""
Write-Host "=============================================" -ForegroundColor Cyan
Write-Host "  Cleanup Complete" -ForegroundColor Cyan
Write-Host "=============================================" -ForegroundColor Cyan
Write-Host ""
Write-Host "Removed plugins are in: $BackupDir" -ForegroundColor Yellow
Write-Host "To restore any plugin, copy its files back from the backup." -ForegroundColor Yellow
Write-Host ""
Write-Host "Restart OBS to apply changes." -ForegroundColor Green
Write-Host ""
