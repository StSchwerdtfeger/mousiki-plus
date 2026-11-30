<#
.SYNOPSIS
    Mousiki Plus performance runs for Windows: CPU, memory, terminal load and startup time for the visuals,
    video, MilkDrop and a large library. Writes results.csv, results.json, report.md and every run's log.

.DESCRIPTION
    Every run uses its own throw-away profile (HOME points into the results folder), so your own settings,
    history and library are never read or changed. The test media are generated with ffmpeg (Mousiki's own
    bin\ffmpeg.exe, else the one on PATH): a 3-minute music-like MP3, a 5-minute MP3, a 720p30 H.264 clip
    and, for the library runs, N tagged MP3s made as NTFS hard links (they take almost no disk space).

    What is measured per run (after a warm-up, over a fixed window):
      - CPU of mousiki.exe, of its child processes (ffmpeg decoders, window processes) and of the terminal
        host (conhost.exe, or WindowsTerminal.exe), each in % of ONE logical core and of the whole machine;
      - memory of mousiki.exe: working set and private bytes at the end, the highest working set seen;
      - startup time (start of the terminal -> Mousiki answers `mousiki --status`);
      - when Mousiki draws pictures (Windows Terminal with Sixel): its own frame log (--perf-log):
        pictures per second, build time per frame, KiB per frame.

    New in 1.2: the buffer and spectrogram history aspect. buf-* run the same 3- and 5-minute MP3 with Track Buffer
    64 MB (the old default), 24 MB (the new default) and 8 MB; lowres-* run Low Resource Mode; hist-* run the
    spectrogram history on and off (with the sphere on screen, so the history is what keeps the spectrogram's
    memory) ; idle-* compare Reduce Motion When Paused on, off and Low Resource Mode. The report ends with the
    section "Buffer, spectrogram history and idle", which lists the memory and CPU differences against the
    first row of each group.

    New in 1.1: library-check (the "Messy Library?" duplicate check over the whole library, started with
    `mousiki --cmd library-check` and timed until `mousiki --status library_check` says done; needs Mousiki
    5.3.0 or newer, else the run reports it) and milkdrop-40-presets (the same run with 40 presets only).
    The library runs also report how many tracks Mousiki found (`--status library_tracks`).

    Do not use the machine while it runs (each run opens a console window; typing into it changes the run).
    Plug a laptop in and use the "Balanced" or "High performance" power plan. A full run takes about
    15-25 minutes (-Quick: about 5).

.PARAMETER Mousiki
    Path of mousiki.exe. Default: next to this script, then PATH, then "C:\Program Files\Mousiki".

.PARAMETER Terminal
    conhost (default): the classic console window; its size is set exactly, no pictures (no Sixel).
    wt: Windows Terminal (new window, --size); pictures via Sixel when your Windows Terminal supports it.
    Windows Terminal is one process for all its windows, so its CPU column also counts your other tabs.

.PARAMETER RealAudio
    Play through your real sound device (the volume is set to 5 % first). Default: Mousiki's null audio
    device, which makes runs comparable between machines (and silent).

.PARAMETER Only
    Comma-separated scenario names or wildcards, e.g. -Only "viz-*,milkdrop-default". -List shows them.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File .\mousiki_perf.ps1
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File .\mousiki_perf.ps1 -Terminal wt -Repeat 3
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File .\mousiki_perf.ps1 -Quick -Only "library-*"
#>
[CmdletBinding()]
param(
    [string]$Mousiki = "",
    [ValidateSet("conhost", "wt")][string]$Terminal = "conhost",
    [int]$Cols = 140, [int]$Rows = 45,
    [int]$LargeCols = 240, [int]$LargeRows = 67,
    [int]$Warmup = 10,
    [int]$Seconds = 20,
    [int]$LibraryTracks = 100000,
    [int]$LibraryWarmup = 60,
    [int]$Repeat = 1,
    [switch]$RealAudio,
    [switch]$Quick,
    [string]$Only = "",
    [switch]$List,
    [string]$OutDir = "",
    [switch]$KeepWorkFiles
)

Set-StrictMode -Version 2
$ErrorActionPreference = "Stop"
$ScriptVersion = "1.3"

if ($Quick) {
    if (-not $PSBoundParameters.ContainsKey("Seconds")) { $Seconds = 10 }
    if (-not $PSBoundParameters.ContainsKey("Warmup")) { $Warmup = 6 }
    if (-not $PSBoundParameters.ContainsKey("LibraryTracks")) { $LibraryTracks = 20000 }
    if (-not $PSBoundParameters.ContainsKey("LibraryWarmup")) { $LibraryWarmup = 20 }
}

# ---------------------------------------------------------------------------------------------------------
# helpers
# ---------------------------------------------------------------------------------------------------------
function Write-Step([string]$text) { Write-Host ("[{0}] {1}" -f (Get-Date -Format "HH:mm:ss"), $text) }

function Write-Utf8NoBom([string]$path, [string]$text) {
    # Mousiki's config parser expects plain UTF-8 (Out-File -Encoding UTF8 in Windows PowerShell adds a BOM)
    [System.IO.File]::WriteAllText($path, $text, (New-Object System.Text.UTF8Encoding $false))
}

function Find-Mousiki {
    if ($Mousiki) {
        if (Test-Path -LiteralPath $Mousiki -PathType Leaf) { return (Resolve-Path -LiteralPath $Mousiki).Path }
        throw "mousiki.exe not found at '$Mousiki'"
    }
    $candidates = @()
    if ($PSScriptRoot) { $candidates += (Join-Path $PSScriptRoot "mousiki.exe") }
    $cmd = Get-Command mousiki.exe -ErrorAction SilentlyContinue
    if ($cmd) { $candidates += $cmd.Source }
    $candidates += (Join-Path $env:ProgramFiles "Mousiki\mousiki.exe")
    if ($env:LOCALAPPDATA) { $candidates += (Join-Path $env:LOCALAPPDATA "Programs\Mousiki\mousiki.exe") }
    foreach ($c in $candidates) { if ($c -and (Test-Path -LiteralPath $c -PathType Leaf)) { return (Resolve-Path -LiteralPath $c).Path } }
    throw "mousiki.exe not found: pass -Mousiki C:\path\to\mousiki.exe"
}

function Find-Ffmpeg([string]$exeDir) {
    $c = Join-Path $exeDir "bin\ffmpeg.exe"
    if (Test-Path -LiteralPath $c) { return $c }
    $c = Join-Path $exeDir "ffmpeg.exe"
    if (Test-Path -LiteralPath $c) { return $c }
    $cmd = Get-Command ffmpeg.exe -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }
    throw "ffmpeg.exe not found (neither in Mousiki's bin folder nor on PATH): it is needed to make the test media"
}

function Invoke-Ffmpeg([string[]]$ArgList) {
    & $script:Ffmpeg -hide_banner -v error -y @ArgList
    if ($LASTEXITCODE -ne 0) { throw "ffmpeg failed: $($ArgList -join ' ')" }
}

if (-not ("MousikiPerf.Native" -as [type])) {
    Add-Type -Namespace MousikiPerf -Name Native -MemberDefinition @'
[DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
public static extern bool CreateHardLink(string lpFileName, string lpExistingFileName, IntPtr lpSecurityAttributes);
'@
}

function Get-Median([double[]]$values) {
    $v = @($values | Where-Object { $_ -ne $null -and -not [double]::IsNaN($_) } | Sort-Object)
    if ($v.Count -eq 0) { return [double]::NaN }
    if ($v.Count % 2 -eq 1) { return $v[[int][math]::Floor($v.Count / 2)] }
    return ($v[$v.Count / 2 - 1] + $v[$v.Count / 2]) / 2.0
}

function Round-OrNull($value, [int]$digits = 1) {
    # NaN (not measured) becomes $null, so results.json stays valid JSON and the CSV cell stays empty
    if ($null -eq $value) { return $null }
    $d = [double]$value
    if ([double]::IsNaN($d) -or [double]::IsInfinity($d)) { return $null }
    return [math]::Round($d, $digits)
}

$ResultFields = @("Scenario", "Run", "Description", "Size", "Terminal", "StartupSec", "CpuPlayerPct", "CpuChildrenPct", "CpuTotalPct", "CpuMachinePct",
                  "CpuTerminalPct", "WorkingSetMB", "PrivateMB", "MaxWorkingSetMB", "Threads", "PicturesPerSec", "FrameBuildMs", "KiBPerFrame",
                  "MilkDropFrameMs", "Tracks", "CheckSec", "Status", "WindowSec")
function New-ResultRow([hashtable]$values) {
    # every row has every column (a failed run too), so results.csv keeps one header
    $o = [ordered]@{}
    foreach ($f in $ResultFields) { if ($values.ContainsKey($f)) { $o[$f] = $values[$f] } else { $o[$f] = $null } }
    return [pscustomobject]$o
}

$script:Started = New-Object System.Collections.Generic.List[int]   # processes this script started (cleaned up on Ctrl+C / errors)

function Format-Num($value, [int]$digits = 1) {
    if ($null -eq $value) { return "-" }
    $d = [double]$value
    if ([double]::IsNaN($d)) { return "-" }
    return $d.ToString("F$digits", [System.Globalization.CultureInfo]::InvariantCulture)
}

# all processes once: id -> (parent, name); used to walk Mousiki's process tree
function Get-ProcessTable {
    $t = @{}
    foreach ($p in (Get-CimInstance Win32_Process -Property ProcessId, ParentProcessId, Name, CommandLine, ExecutablePath)) {
        $t[[int]$p.ProcessId] = $p
    }
    return $t
}

function Get-Descendants([hashtable]$table, [int]$rootId) {
    $children = @{}
    foreach ($p in $table.Values) {
        $pp = [int]$p.ParentProcessId
        if (-not $children.ContainsKey($pp)) { $children[$pp] = New-Object System.Collections.Generic.List[int] }
        $children[$pp].Add([int]$p.ProcessId)
    }
    $out = New-Object System.Collections.Generic.List[int]
    $stack = New-Object System.Collections.Stack
    $stack.Push($rootId)
    $seen = @{}
    while ($stack.Count -gt 0) {
        $id = [int]$stack.Pop()
        if ($seen.ContainsKey($id)) { continue }
        $seen[$id] = $true
        if ($id -ne $rootId) { $out.Add($id) }
        if ($children.ContainsKey($id)) { foreach ($k in $children[$id]) { $stack.Push($k) } }
    }
    return $out.ToArray()   # (int[]: callers wrap the call in @(); returning the List itself made one item of it)
}

function Get-CpuSeconds([int]$id) {
    try { return ([System.Diagnostics.Process]::GetProcessById($id)).TotalProcessorTime.TotalSeconds } catch { return $null }
}

function Get-StatusValue([string]$key) {
    # one value of `mousiki --status <key>`; $null when Mousiki does not answer or does not know the key (an older version)
    try {
        $out = & $Exe --status $key 2>$null
        if ($LASTEXITCODE -ne 0) { return $null }
        $v = (($out -join "`n").Trim())
        if ($v -eq "") { return $null }
        return $v
    } catch { return $null }
}

function Stop-Tree([int]$rootId) {
    if ($rootId -le 0) { return }
    try {
        $table = Get-ProcessTable
        $ids = @(Get-Descendants $table $rootId) + @($rootId)
        foreach ($id in $ids) { try { Stop-Process -Id $id -Force -ErrorAction SilentlyContinue } catch {} }
    } catch {}
}

# ---------------------------------------------------------------------------------------------------------
# setup
# ---------------------------------------------------------------------------------------------------------
$Normal = "${Cols}x${Rows}"
$Large = "${LargeCols}x${LargeRows}"

# scenarios: Name, what it shows, media folder key, extra config lines, size, kind
$VizLines = { param($v) @("VizDefault=$v", "LyricViz=$v", "NoLyricsViz=$v", "ElimentLyrics=false") }
$VideoLines = @("VideoMode=true", "VizDefault=video", "VideoAuto=true", "VideoView=true")
$MilkLines = @("UseMilkDrop=true", "MilkDropAuto=true")
$Scenarios = @(
    @{ Name = "idle-paused";        Desc = "track loaded, paused";                    Media = "music";   Lines = @("AutoPlay=false"); Size = $Normal; Kind = "play" },
    @{ Name = "viz-sphere";         Desc = "playing, sphere";                         Media = "music";   Lines = (& $VizLines "sphere");  Size = $Normal; Kind = "play" },
    @{ Name = "viz-osci";           Desc = "playing, oscilloscope";                   Media = "music";   Lines = (& $VizLines "osci");    Size = $Normal; Kind = "play" },
    @{ Name = "viz-spectro";        Desc = "playing, spectrogram";                    Media = "music";   Lines = (& $VizLines "spectro"); Size = $Normal; Kind = "play" },
    @{ Name = "viz-osci-large";     Desc = "playing, oscilloscope";                   Media = "music";   Lines = (& $VizLines "osci");    Size = $Large;  Kind = "play" },
    @{ Name = "viz-spectro-large";  Desc = "playing, spectrogram";                    Media = "music";   Lines = (& $VizLines "spectro"); Size = $Large;  Kind = "play" },
    @{ Name = "video";              Desc = "720p30 H.264 video in the field";         Media = "video";   Lines = $VideoLines; Size = $Normal; Kind = "play" },
    @{ Name = "video-large";        Desc = "720p30 H.264 video in the field";         Media = "video";   Lines = $VideoLines; Size = $Large;  Kind = "play" },
    @{ Name = "milkdrop-default";   Desc = "MilkDrop, 480 px, 30 fps (defaults)";     Media = "music";   Lines = $MilkLines; Size = $Normal; Kind = "milk" },
    @{ Name = "milkdrop-large";     Desc = "MilkDrop, 480 px, 30 fps (defaults)";     Media = "music";   Lines = $MilkLines; Size = $Large;  Kind = "milk" },
    @{ Name = "milkdrop-960-60";    Desc = "MilkDrop, 960 px, 60 fps";                Media = "music";   Lines = ($MilkLines + @("MilkDropResolution=960", "MilkDropFrameRate=60")); Size = $Normal; Kind = "milk" },
    @{ Name = "milkdrop-320-15";    Desc = "MilkDrop, 320 px, 15 fps";                Media = "music";   Lines = ($MilkLines + @("MilkDropResolution=320", "MilkDropFrameRate=15")); Size = $Normal; Kind = "milk" },
    @{ Name = "milkdrop-40-presets"; Desc = "MilkDrop, 480 px, 30 fps, only 40 presets"; Media = "music"; Lines = $MilkLines; Size = $Normal; Kind = "milk"; Presets = 40 },
    @{ Name = "buf-3min-64";        Desc = "3-min MP3, Track Buffer 64 MB (the old default: held whole)"; Media = "music"; Lines = @("TrackBufferMB=64"); Size = $Normal; Kind = "play"; Aspect = "buffer 3 min" },
    @{ Name = "buf-3min-24";        Desc = "3-min MP3, Track Buffer 24 MB (the new default: a window)";   Media = "music"; Lines = @("TrackBufferMB=24"); Size = $Normal; Kind = "play"; Aspect = "buffer 3 min" },
    @{ Name = "buf-3min-8";         Desc = "3-min MP3, Track Buffer 8 MB (the smallest)";                 Media = "music"; Lines = @("TrackBufferMB=8");  Size = $Normal; Kind = "play"; Aspect = "buffer 3 min" },
    @{ Name = "lowres-3min";        Desc = "3-min MP3, Low Resource Mode";                                Media = "music"; Lines = @("LowResourceMode=true"); Size = $Normal; Kind = "play"; Aspect = "buffer 3 min" },
    @{ Name = "buf-5min-64";        Desc = "5-min MP3, Track Buffer 64 MB (the old default)";             Media = "five";  Lines = @("TrackBufferMB=64"); Size = $Normal; Kind = "play"; Aspect = "buffer 5 min" },
    @{ Name = "buf-5min-24";        Desc = "5-min MP3, Track Buffer 24 MB (the new default)";             Media = "five";  Lines = @("TrackBufferMB=24"); Size = $Normal; Kind = "play"; Aspect = "buffer 5 min" },
    @{ Name = "buf-5min-8";         Desc = "5-min MP3, Track Buffer 8 MB";                                Media = "five";  Lines = @("TrackBufferMB=8");  Size = $Normal; Kind = "play"; Aspect = "buffer 5 min" },
    @{ Name = "lowres-5min";        Desc = "5-min MP3, Low Resource Mode";                                Media = "five";  Lines = @("LowResourceMode=true"); Size = $Normal; Kind = "play"; Aspect = "buffer 5 min" },
    @{ Name = "hist-sphere-on";     Desc = "playing, sphere on screen, SpectroHistory=true (the default)"; Media = "music"; Lines = ((& $VizLines "sphere") + @("SpectroHistory=true"));  Size = $Normal; Kind = "play"; Aspect = "spectrogram history" },
    @{ Name = "hist-sphere-off";    Desc = "playing, sphere on screen, SpectroHistory=false";             Media = "music"; Lines = ((& $VizLines "sphere") + @("SpectroHistory=false")); Size = $Normal; Kind = "play"; Aspect = "spectrogram history" },
    @{ Name = "hist-spectro-on";    Desc = "playing, spectrogram on screen, SpectroHistory=true";         Media = "music"; Lines = ((& $VizLines "spectro") + @("SpectroHistory=true"));  Size = $Normal; Kind = "play"; Aspect = "spectrogram history" },
    @{ Name = "hist-spectro-off";   Desc = "playing, spectrogram on screen, SpectroHistory=false";        Media = "music"; Lines = ((& $VizLines "spectro") + @("SpectroHistory=false")); Size = $Normal; Kind = "play"; Aspect = "spectrogram history" },
    @{ Name = "hist-lowres";        Desc = "playing, sphere, Low Resource Mode (no history)";             Media = "music"; Lines = ((& $VizLines "sphere") + @("LowResourceMode=true")); Size = $Normal; Kind = "play"; Aspect = "spectrogram history" },
    @{ Name = "idle-reduce-on";     Desc = "paused, Reduce Motion When Paused on (the default)";         Media = "music"; Lines = @("AutoPlay=false", "ReduceMotionWhenPaused=true");  Size = $Normal; Kind = "play"; Aspect = "idle" },
    @{ Name = "idle-reduce-off";    Desc = "paused, Reduce Motion When Paused off";                      Media = "music"; Lines = @("AutoPlay=false", "ReduceMotionWhenPaused=false"); Size = $Normal; Kind = "play"; Aspect = "idle" },
    @{ Name = "idle-lowres";        Desc = "paused, Low Resource Mode";                                  Media = "music"; Lines = @("AutoPlay=false", "LowResourceMode=true"); Size = $Normal; Kind = "play"; Aspect = "idle" },
    @{ Name = "memory-empty";       Desc = "empty library, nothing playing";          Media = "empty";   Lines = @("AutoPlay=false"); Size = $Normal; Kind = "play" },
    @{ Name = "memory-play-5min";   Desc = "playing a 5-minute MP3";                  Media = "five";    Lines = @(); Size = $Normal; Kind = "play" },
    @{ Name = "library-first";      Desc = "$LibraryTracks tracks, first start (no tag cache)"; Media = "library"; Lines = @("AutoPlay=false"); Size = $Normal; Kind = "library" },
    @{ Name = "library-second";     Desc = "$LibraryTracks tracks, second start (tag cache)";   Media = "library"; Lines = @("AutoPlay=false"); Size = $Normal; Kind = "library" },
    @{ Name = "library-check";      Desc = "$LibraryTracks tracks, Messy Library? check (sizes, hashes, duplicate groups)"; Media = "library"; Lines = @("AutoPlay=false"); Size = $Normal; Kind = "libcheck" }
)
$AllScenarios = $Scenarios
if ($Quick) { $Scenarios = @($Scenarios | Where-Object { $_.Size -eq $Normal -and $_.Name -notin @("milkdrop-960-60", "milkdrop-320-15", "milkdrop-40-presets") -and $_.Name -notlike "buf-5min-*" -and $_.Name -ne "lowres-5min" }) }
if ($LibraryTracks -le 0) { $Scenarios = @($Scenarios | Where-Object { $_.Kind -notin @("library", "libcheck") }) }
if ($Only) {
    $patterns = @($Only.Split(",") | ForEach-Object { $_.Trim() } | Where-Object { $_ })
    $Scenarios = @($AllScenarios | Where-Object { $n = $_.Name; @($patterns | Where-Object { $n -like $_ }).Count -gt 0 })
    if ($LibraryTracks -le 0) { $Scenarios = @($Scenarios | Where-Object { $_.Kind -notin @("library", "libcheck") }) }
    $names = @($Scenarios | ForEach-Object { $_.Name })
    if ($names -contains "library-second" -and -not ($names -contains "library-first")) {
        Write-Step "note: library-second needs the tag cache of library-first, so library-first runs first"
        $Scenarios = @($AllScenarios | Where-Object { $_.Name -eq "library-first" }) + @($Scenarios)
    }
}
if ($List) {
    foreach ($s in $Scenarios) { "{0,-20} {1,-10} {2}" -f $s.Name, $s.Size, $s.Desc }
    return
}
if ($Scenarios.Count -eq 0) { throw "no scenario left (check -Only; -List shows the names)" }

$Exe = Find-Mousiki
$ExeDir = Split-Path -Parent $Exe
$script:Ffmpeg = Find-Ffmpeg $ExeDir
$HasMilkDrop = (Test-Path -LiteralPath (Join-Path $ExeDir "projectM-4.dll")) -and (Test-Path -LiteralPath (Join-Path $ExeDir "milkdrop\presets"))

if (-not $OutDir) { $OutDir = Join-Path (Get-Location) ("mousiki-perf-" + (Get-Date -Format "yyyyMMdd-HHmmss")) }
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
$OutDir = (Resolve-Path -LiteralPath $OutDir).Path
if ($OutDir -match '[^\x00-\x7F]') {
    Write-Warning "the results folder has non-ASCII characters; Mousiki reads HOME through the ANSI code page, so pick a plain path with -OutDir (e.g. C:\mousiki-perf)"
}
$WorkDir = Join-Path $OutDir "work"
$LogDir = Join-Path $OutDir "logs"
New-Item -ItemType Directory -Force -Path $WorkDir, $LogDir | Out-Null

# ---------------------------------------------------------------------------------------------------------
# system info
# ---------------------------------------------------------------------------------------------------------
Write-Step "collecting system information"
$os = Get-CimInstance Win32_OperatingSystem
$cpu = @(Get-CimInstance Win32_Processor)[0]
$cs = Get-CimInstance Win32_ComputerSystem
$gpus = @(Get-CimInstance Win32_VideoController | ForEach-Object { "$($_.Name) (driver $($_.DriverVersion))" })
$Logical = [int]$cs.NumberOfLogicalProcessors
$mousikiVersion = (& $Exe --version 2>$null | Select-Object -First 1)
$ffmpegVersion = (& $script:Ffmpeg -version 2>$null | Select-Object -First 1)
$power = ""
try { $power = ((powercfg /getactivescheme) -join " ").Trim() } catch {}
$wtVersion = ""
try { $pkg = Get-AppxPackage -Name Microsoft.WindowsTerminal* -ErrorAction SilentlyContinue | Select-Object -First 1; if ($pkg) { $wtVersion = $pkg.Version.ToString() } } catch {}
$defender = ""
try { $mp = Get-MpComputerStatus -ErrorAction Stop; $defender = if ($mp.RealTimeProtectionEnabled) { "on" } else { "off" } } catch { $defender = "unknown" }
$drive = ""
try { $v = Get-Volume -DriveLetter ($OutDir.Substring(0, 1)) -ErrorAction Stop; $drive = "$($v.DriveLetter): $($v.FileSystem), $($v.DriveType)" } catch {}
$System = [ordered]@{
    "Mousiki"           = "$mousikiVersion ($Exe)"
    "Windows"           = "$($os.Caption) $($os.Version) (build $($os.BuildNumber))"
    "CPU"               = "$($cpu.Name.Trim()) - $($cpu.NumberOfCores) cores / $Logical threads"
    "RAM"               = "{0:N1} GB" -f ($cs.TotalPhysicalMemory / 1GB)
    "GPU"               = ($gpus -join "; ")
    "Power plan"        = $power
    "Terminal"          = $(if ($Terminal -eq "wt") { "Windows Terminal $wtVersion" } else { "conhost (classic console)" })
    "Audio"             = $(if ($RealAudio) { "real sound device (volume 5 %)" } else { "null device (MOUSIKI_NULL_AUDIO=1)" })
    "Defender realtime" = $defender
    "Results drive"     = $drive
    "ffmpeg"            = $ffmpegVersion
    "MilkDrop files"    = $(if ($HasMilkDrop) { "found (projectM-4.dll, milkdrop\presets)" } else { "missing: MilkDrop runs are skipped" })
    "Script"            = "mousiki_perf.ps1 v$ScriptVersion, warm-up $Warmup s, window $Seconds s, repeat $Repeat"
}

# ---------------------------------------------------------------------------------------------------------
# media
# ---------------------------------------------------------------------------------------------------------
$Media = @{
    music   = Join-Path $WorkDir "media\music"
    five    = Join-Path $WorkDir "media\five"
    video   = Join-Path $WorkDir "media\video"
    empty   = Join-Path $WorkDir "media\empty"
    library = Join-Path $WorkDir "media\library"
}
foreach ($k in $Media.Keys) { New-Item -ItemType Directory -Force -Path $Media[$k] | Out-Null }
$needed = @($Scenarios | ForEach-Object { $_.Media } | Sort-Object -Unique)
$PresetsDir = Join-Path $WorkDir "media\presets40"

if ($needed -contains "music" -and -not (Test-Path (Join-Path $Media.music "track.mp3"))) {
    Write-Step "making the test track (3 min, music-like)"
    Invoke-Ffmpeg @("-f", "lavfi", "-i", "aevalsrc='0.3*sin(2*PI*(110+55*floor(mod(t,8)))*t)*(0.6+0.4*sin(2*PI*2*t))+0.2*(random(0)-0.5)*lt(mod(t,0.5),0.05)':s=44100:d=180",
                    "-ac", "2", "-c:a", "libmp3lame", "-b:a", "192k", (Join-Path $Media.music "track.mp3"))
}
if ($needed -contains "five" -and -not (Test-Path (Join-Path $Media.five "five_minutes.mp3"))) {
    Write-Step "making the 5-minute track"
    Invoke-Ffmpeg @("-f", "lavfi", "-i", "sine=frequency=440:sample_rate=44100:duration=300", "-ac", "2", "-c:a", "libmp3lame", "-b:a", "192k", (Join-Path $Media.five "five_minutes.mp3"))
}
if ($needed -contains "video" -and -not (Test-Path (Join-Path $Media.video "clip.mp4"))) {
    Write-Step "making the test video (720p30 H.264, 2 min)"
    Invoke-Ffmpeg @("-f", "lavfi", "-i", "testsrc2=s=1280x720:r=30:d=120", "-f", "lavfi", "-i", "sine=frequency=330:d=120",
                    "-c:v", "libx264", "-preset", "veryfast", "-pix_fmt", "yuv420p", "-c:a", "aac", "-shortest", (Join-Path $Media.video "clip.mp4"))
}
if (@($Scenarios | Where-Object { $_.ContainsKey("Presets") }).Count -gt 0 -and $HasMilkDrop) {
    Write-Step "making the folder with 40 MilkDrop presets"
    New-Item -ItemType Directory -Force -Path $PresetsDir | Out-Null
    Get-ChildItem -LiteralPath (Join-Path $ExeDir "milkdrop\presets") -Filter *.milk -Recurse -File | Sort-Object FullName | Select-Object -First 40 |
        ForEach-Object { Copy-Item -LiteralPath $_.FullName -Destination (Join-Path $PresetsDir $_.Name) -Force }
}
if ($needed -contains "library") {
    $marker = Join-Path $Media.library "done-$LibraryTracks.txt"
    if (-not (Test-Path $marker)) {
        Write-Step "making the library: $LibraryTracks tagged MP3s as hard links (100 per album folder)"
        Get-ChildItem -LiteralPath $Media.library -Force | Remove-Item -Recurse -Force
        $srcDir = Join-Path $WorkDir "media\library-src"
        New-Item -ItemType Directory -Force -Path $srcDir | Out-Null
        $base = Join-Path $srcDir "base.mp3"
        Invoke-Ffmpeg @("-f", "lavfi", "-i", "sine=frequency=440:duration=5", "-ac", "2", "-c:a", "libmp3lame", "-b:a", "64k", "-id3v2_version", "3",
                        "-metadata", "title=Test Title", "-metadata", "artist=Test Artist", "-metadata", "album=Test Album", "-metadata", "date=2024", $base)
        $perArtist = 100
        $artists = [int][math]::Ceiling($LibraryTracks / $perArtist)
        $made = 0
        $src = $null
        for ($a = 0; $a -lt $artists -and $made -lt $LibraryTracks; $a++) {
            if ($a % 10 -eq 0) {   # NTFS allows 1023 links per file: a fresh copy every 1000 tracks
                $src = Join-Path $srcDir ("src{0}.mp3" -f $a)
                Copy-Item -LiteralPath $base -Destination $src -Force
            }
            $d = [System.IO.Path]::Combine($Media.library, ("Artist {0:D4}" -f $a), "Album")
            [System.IO.Directory]::CreateDirectory($d) | Out-Null
            for ($t = 0; $t -lt $perArtist -and $made -lt $LibraryTracks; $t++) {
                $f = [System.IO.Path]::Combine($d, ("{0:D2} Song {1}.mp3" -f $t, $t))
                if (-not [MousikiPerf.Native]::CreateHardLink($f, $src, [IntPtr]::Zero)) {
                    $err = [System.Runtime.InteropServices.Marshal]::GetLastWin32Error()
                    throw "making a hard link failed (Win32 error $err): the results folder must be on an NTFS drive (use -OutDir), or run with -LibraryTracks 0"
                }
                $made++
            }
            if ($a % 100 -eq 99) { Write-Step ("  {0} tracks" -f $made) }
        }
        Write-Utf8NoBom $marker "$made"
    }
}

# ---------------------------------------------------------------------------------------------------------
# one run
# ---------------------------------------------------------------------------------------------------------
$SavedEnv = @{}
foreach ($n in @("HOME", "XDG_CONFIG_HOME", "XDG_CACHE_HOME", "MOUSIKI_PERF_LOG", "MOUSIKI_NULL_AUDIO", "MOUSIKI_NO_YTDLP_CHECK", "WT_SESSION", "WT_PROFILE_ID")) {
    $SavedEnv[$n] = [Environment]::GetEnvironmentVariable($n, "Process")
}
function Restore-Env { foreach ($n in $SavedEnv.Keys) { [Environment]::SetEnvironmentVariable($n, $SavedEnv[$n], "Process") } }

function Invoke-Scenario($s, [int]$run, [string]$homeDir, [bool]$freshHome) {
    # Windows PowerShell turns what a native command writes to stderr ("Mousiki is not running." while a big library is still being
    # scanned) into an error even with 2>$null when the preference is Stop: here it must stay a plain exit code (local to this function)
    $ErrorActionPreference = "Continue"
    $sizeParts = @($s.Size.Split("x") | ForEach-Object { [int]$_ })
    $winCols = $sizeParts[0]; $winRows = $sizeParts[1]
    if ($freshHome -and (Test-Path -LiteralPath $homeDir)) { Remove-Item -LiteralPath $homeDir -Recurse -Force }
    $cfgDir = Join-Path $homeDir ".config\mousiki"
    New-Item -ItemType Directory -Force -Path $cfgDir | Out-Null
    $logFile = Join-Path $homeDir ".cache\mousiki\logs\console.log"
    if (Test-Path -LiteralPath $logFile) { Remove-Item -LiteralPath $logFile -Force }

    $autoPlay = -not ($s.Lines -contains "AutoPlay=false")
    $lines = @("LocalMusicPath=$($Media[$s.Media])", "WizardSeen=true", "UpdateCheck=false", "UseLyrics=false")
    if ($autoPlay) { $lines += "AutoPlay=true" }
    $lines += $s.Lines
    if ($s.ContainsKey("Presets")) { $lines += "MilkDropPresets=$PresetsDir" }
    $cfg = Join-Path $cfgDir "config.txt"
    if ($freshHome -or -not (Test-Path -LiteralPath $cfg)) { Write-Utf8NoBom $cfg (($lines -join "`r`n") + "`r`n") }

    [Environment]::SetEnvironmentVariable("HOME", $homeDir, "Process")
    [Environment]::SetEnvironmentVariable("XDG_CONFIG_HOME", $null, "Process")
    [Environment]::SetEnvironmentVariable("XDG_CACHE_HOME", $null, "Process")
    if ($Terminal -ne "wt") {   # started from Windows Terminal, the classic console window would inherit WT_SESSION and Mousiki would draw Sixel pictures into a console that cannot show them
        [Environment]::SetEnvironmentVariable("WT_SESSION", $null, "Process"); [Environment]::SetEnvironmentVariable("WT_PROFILE_ID", $null, "Process")
    }
    [Environment]::SetEnvironmentVariable("MOUSIKI_PERF_LOG", "1", "Process")
    [Environment]::SetEnvironmentVariable("MOUSIKI_NO_YTDLP_CHECK", "1", "Process")
    if ($RealAudio) { [Environment]::SetEnvironmentVariable("MOUSIKI_NULL_AUDIO", $null, "Process") }
    else { [Environment]::SetEnvironmentVariable("MOUSIKI_NULL_AUDIO", "1", "Process") }

    $launcher = Join-Path $WorkDir "launch.cmd"
    Write-Utf8NoBom $launcher ("@echo off`r`nchcp 65001 >nul`r`nmode con: cols=$winCols lines=$winRows`r`n`"$Exe`"`r`n")

    $before = @{}
    foreach ($p in (Get-Process -Name mousiki -ErrorAction SilentlyContinue)) { $before[$p.Id] = $true }

    $t0 = Get-Date
    if ($Terminal -eq "wt") {
        $hostProc = Start-Process -FilePath "wt.exe" -ArgumentList @("-w", "new", "--size", "$winCols,$winRows", "cmd.exe", "/c", "`"$launcher`"") -PassThru
    } else {
        $hostProc = Start-Process -FilePath (Join-Path $env:WINDIR "System32\conhost.exe") -ArgumentList "cmd.exe /c `"`"$launcher`"`"" -PassThru
        $script:Started.Add($hostProc.Id)
    }

    # find the new player process (mousiki.exe without "--" arguments: not a --status client or a window helper)
    $main = $null
    $deadline = (Get-Date).AddSeconds(60)
    while (-not $main -and (Get-Date) -lt $deadline) {
        Start-Sleep -Milliseconds 100
        foreach ($p in (Get-CimInstance Win32_Process -Filter "Name='mousiki.exe'" -Property ProcessId, CommandLine)) {
            if ($before.ContainsKey([int]$p.ProcessId)) { continue }
            if ($p.CommandLine -and $p.CommandLine -match '\s--') { continue }
            $main = [int]$p.ProcessId
        }
    }
    if (-not $main) { Stop-Tree $hostProc.Id; throw "Mousiki did not start (scenario $($s.Name))" }
    $script:Started.Add($main)
    if ($Terminal -eq "wt") {   # the cmd.exe inside the new Windows Terminal tab: stopped with the run, so no tab is left over
        $parent = @(Get-CimInstance Win32_Process -Filter "ProcessId=$main" -Property ParentProcessId)
        if ($parent.Count -gt 0 -and [int]$parent[0].ParentProcessId -gt 0) { $script:Started.Add([int]$parent[0].ParentProcessId) }
    }

    # ready = it answers --status (with a playing state when AutoPlay is on)
    $ready = $null
    $deadline = (Get-Date).AddSeconds(300)
    while (-not $ready -and (Get-Date) -lt $deadline) {
        $out = & $Exe --status 2>$null
        if ($LASTEXITCODE -eq 0 -and ($out -join "`n") -match "state=(\w+)") {
            if (-not $autoPlay -or $Matches[1] -eq "playing") { $ready = Get-Date }
        }
        if (-not $ready) { Start-Sleep -Milliseconds 100 }
    }
    $startup = if ($ready) { ($ready - $t0).TotalSeconds } else { [double]::NaN }
    if ($RealAudio -and $ready) { & $Exe --cmd volume 5 2>$null | Out-Null }

    $tracks = $null
    if ($s.Kind -in @("library", "libcheck")) {
        # the first scan of the music folders is finished before Mousiki answers, so "ready" above is the moment the list is there
        for ($try = 0; $try -lt 15 -and $null -eq $tracks; $try++) {   # (asked again for a few seconds: one empty answer left the column empty)
            $tv = Get-StatusValue "library_tracks"
            if ($null -ne $tv -and ("$tv").Trim() -match '^\d+$') { $tracks = [int](("$tv").Trim()) } else { Start-Sleep -Seconds 1 }
        }
    }
    $warm = if ($s.Kind -in @("library", "libcheck")) { $LibraryWarmup } else { $Warmup }
    Start-Sleep -Seconds $warm

    # terminal host process(es)
    $hostIds = @()
    if ($Terminal -eq "wt") {
        $hostIds = @(Get-Process -Name WindowsTerminal -ErrorAction SilentlyContinue | ForEach-Object { $_.Id })
    } else {
        $hostIds = @($hostProc.Id)
    }

    # measurement window: CPU of the player, its descendants and the terminal host; memory every second
    $startCpu = @{}; $lastCpu = @{}
    $table = Get-ProcessTable
    $kids = @(Get-Descendants $table $main)
    foreach ($id in @($main) + $kids + $hostIds) { $c = Get-CpuSeconds $id; if ($null -ne $c) { $startCpu[$id] = $c; $lastCpu[$id] = $c } }
    $kidSet = @{}; foreach ($k in $kids) { $kidSet[$k] = $true }
    $maxWs = 0.0; $endWs = 0.0; $endPriv = 0.0; $threads = 0
    $w0 = Get-Date
    $checkSec = [double]::NaN; $checkNote = ""
    if ($s.Kind -eq "libcheck") {
        & $Exe --cmd library-check 2>$null | Out-Null
        $checkDeadline = (Get-Date).AddSeconds(900)
    }
    while ($true) {
        if ($s.Kind -eq "libcheck") {
            if ((Get-Date) -gt $checkDeadline) { $checkNote = "check not done after 900 s"; break }
            $lc = Get-StatusValue "library_check"
            if ($lc -eq "done") { $checkSec = ((Get-Date) - $w0).TotalSeconds; break }
            if ($null -eq $lc -and ((Get-Date) - $w0).TotalSeconds -gt 20) { $checkNote = "this Mousiki has no library check (needs 5.3.0 or newer)"; break }
        } elseif (((Get-Date) - $w0).TotalSeconds -ge $Seconds) { break }
        Start-Sleep -Milliseconds 1000
        $table = Get-ProcessTable
        foreach ($k in (Get-Descendants $table $main)) { $kidSet[$k] = $true }
        foreach ($id in @($main) + @($kidSet.Keys) + $hostIds) {
            $c = Get-CpuSeconds $id
            if ($null -ne $c) { $lastCpu[$id] = $c; if (-not $startCpu.ContainsKey($id)) { $startCpu[$id] = 0.0 } }
        }
        try {
            $mp = [System.Diagnostics.Process]::GetProcessById($main); $mp.Refresh()
            $endWs = $mp.WorkingSet64 / 1MB; $endPriv = $mp.PrivateMemorySize64 / 1MB; $threads = $mp.Threads.Count
            if ($endWs -gt $maxWs) { $maxWs = $endWs }
        } catch { break }
    }
    $wall = ((Get-Date) - $w0).TotalSeconds
    $peakWs = 0.0
    try { $mp = [System.Diagnostics.Process]::GetProcessById($main); $mp.Refresh(); $peakWs = $mp.PeakWorkingSet64 / 1MB } catch {}

    function CpuOf([int[]]$ids) {
        $sum = 0.0
        foreach ($id in $ids) { if ($lastCpu.ContainsKey($id)) { $sum += $lastCpu[$id] - $startCpu[$id] } }
        return 100.0 * $sum / $wall
    }
    $cpuMain = CpuOf @($main)
    $cpuKids = CpuOf @($kidSet.Keys | ForEach-Object { [int]$_ })
    $cpuHost = CpuOf $hostIds

    # still playing? (position moved)
    $statusOk = "-"
    $st = & $Exe --status 2>$null
    if ($LASTEXITCODE -eq 0) {
        $txt = $st -join "`n"
        $m = [regex]::Match($txt, "state=(\w+)")
        if ($autoPlay) { $statusOk = if ($m.Success) { $m.Groups[1].Value } else { "no state" } }
        else { $statusOk = "running" }
        if ($s.Kind -eq "libcheck") { $statusOk = if ($checkNote) { $checkNote } else { "check done" } }
        if ($s.Kind -in @("library", "libcheck") -and $null -ne $tracks -and $tracks -lt $LibraryTracks) { $statusOk += " (only $tracks of $LibraryTracks tracks found)" }
    } else { $statusOk = "not answering" }

    # quit, then make sure nothing is left
    & $Exe --cmd quit 2>$null | Out-Null
    $q = (Get-Date).AddSeconds(8)
    while ((Get-Date) -lt $q -and (Get-Process -Id $main -ErrorAction SilentlyContinue)) { Start-Sleep -Milliseconds 200 }
    Stop-Tree $main
    if ($Terminal -ne "wt") { Stop-Tree $hostProc.Id }

    # Mousiki's own frame log (only written while it draws pictures, e.g. Sixel in Windows Terminal)
    $fps = [double]::NaN; $buildMs = [double]::NaN; $kibFrame = [double]::NaN; $milkMs = [double]::NaN
    if (Test-Path -LiteralPath $logFile) {
        Copy-Item -LiteralPath $logFile -Destination (Join-Path $LogDir ("{0}-run{1}.log" -f $s.Name, $run)) -Force
        $perf = @(Select-String -LiteralPath $logFile -Pattern 'pictures: ([\d.]+)/s, per frame build ([\d.]+) ms.*?, ([\d.]+) KiB;.*?MilkDrop ([\d.]+) ms' | Select-Object -Last 3)
        if ($perf.Count -gt 0) {
            $inv = [System.Globalization.CultureInfo]::InvariantCulture
            $fps = Get-Median ($perf | ForEach-Object { [double]::Parse($_.Matches[0].Groups[1].Value, $inv) })
            $buildMs = Get-Median ($perf | ForEach-Object { [double]::Parse($_.Matches[0].Groups[2].Value, $inv) })
            $kibFrame = Get-Median ($perf | ForEach-Object { [double]::Parse($_.Matches[0].Groups[3].Value, $inv) })
            $milkMs = Get-Median ($perf | ForEach-Object { [double]::Parse($_.Matches[0].Groups[4].Value, $inv) })
        }
    }

    return New-ResultRow @{
        Scenario        = $s.Name
        Run             = $run
        Description     = $s.Desc
        Size            = $s.Size
        Terminal        = $Terminal
        StartupSec      = (Round-OrNull $startup 2)
        CpuPlayerPct    = (Round-OrNull $cpuMain 1)
        CpuChildrenPct  = (Round-OrNull $cpuKids 1)
        CpuTotalPct     = (Round-OrNull ($cpuMain + $cpuKids) 1)
        CpuMachinePct   = (Round-OrNull (($cpuMain + $cpuKids) / $Logical) 2)
        CpuTerminalPct  = (Round-OrNull $cpuHost 1)
        WorkingSetMB    = (Round-OrNull $endWs 0)
        PrivateMB       = (Round-OrNull $endPriv 0)
        MaxWorkingSetMB = (Round-OrNull ([math]::Max($maxWs, $peakWs)) 0)
        Threads         = $threads
        PicturesPerSec  = (Round-OrNull $fps 1)
        FrameBuildMs    = (Round-OrNull $buildMs 1)
        KiBPerFrame     = (Round-OrNull $kibFrame 0)
        MilkDropFrameMs = (Round-OrNull $milkMs 1)
        Tracks          = $tracks
        CheckSec        = (Round-OrNull $checkSec 1)
        Status          = $statusOk
        WindowSec       = (Round-OrNull $wall 1)
    }
}

# ---------------------------------------------------------------------------------------------------------
# run everything
# ---------------------------------------------------------------------------------------------------------
$Results = New-Object System.Collections.Generic.List[object]
Write-Step ("{0} scenario(s) x {1} run(s); results in {2}" -f $Scenarios.Count, $Repeat, $OutDir)
Write-Host "    Please do not use the computer until it is done: each run opens a console window."
try {
    for ($r = 1; $r -le $Repeat; $r++) {
        foreach ($s in $Scenarios) {
            if ($s.Kind -eq "milk" -and -not $HasMilkDrop) { Write-Step "skip $($s.Name): MilkDrop is not installed next to mousiki.exe"; continue }
            $homeDir = Join-Path $WorkDir ("home-" + $s.Name)
            $fresh = $true
            if ($s.Name -eq "library-second") { $homeDir = Join-Path $WorkDir ("home-library-first"); $fresh = $false }
            Write-Step ("run {0}/{1}: {2} ({3}, {4})" -f $r, $Repeat, $s.Name, $s.Desc, $s.Size)
            try {
                $res = Invoke-Scenario $s $r $homeDir $fresh
                $Results.Add($res)
                Write-Host ("    CPU player {0} %, children {1} %, terminal {2} %   memory {3} MB (max {4} MB)   startup {5} s" -f `
                    (Format-Num $res.CpuPlayerPct), (Format-Num $res.CpuChildrenPct), (Format-Num $res.CpuTerminalPct), $res.WorkingSetMB, $res.MaxWorkingSetMB, (Format-Num $res.StartupSec 2))
            } catch {
                Write-Warning ("{0} failed: {1}" -f $s.Name, $_.Exception.Message)
                $Results.Add((New-ResultRow @{ Scenario = $s.Name; Run = $r; Description = $s.Desc; Size = $s.Size; Terminal = $Terminal; Status = "FAILED: " + $_.Exception.Message }))
            }
            foreach ($id in $script:Started) { Stop-Tree $id }   # nothing of this run may still run during the next one
            $script:Started.Clear()
            Start-Sleep -Seconds 2
        }
    }
} finally {
    Restore-Env
    foreach ($id in $script:Started) { Stop-Tree $id }   # (Ctrl+C or an error in the middle of a run)
}

# ---------------------------------------------------------------------------------------------------------
# results
# ---------------------------------------------------------------------------------------------------------
$Results | Export-Csv -Path (Join-Path $OutDir "results.csv") -NoTypeInformation -Encoding UTF8
[ordered]@{ system = $System; results = $Results } | ConvertTo-Json -Depth 5 | Set-Content -Path (Join-Path $OutDir "results.json") -Encoding UTF8

$md = New-Object System.Text.StringBuilder
[void]$md.AppendLine("# Mousiki Plus performance runs (Windows)")
[void]$md.AppendLine("")
[void]$md.AppendLine("Measured with ``mousiki_perf.ps1`` on $(Get-Date -Format 'yyyy-MM-dd HH:mm').")
[void]$md.AppendLine("")
[void]$md.AppendLine("| | |")
[void]$md.AppendLine("|---|---|")
foreach ($k in $System.Keys) { [void]$md.AppendLine("| $k | $($System[$k] -replace '\|', '/') |") }
[void]$md.AppendLine("")
[void]$md.AppendLine("CPU is in % of one logical core (100 % = one core busy), the median over $Repeat run(s); ""machine"" = the same in % of all $Logical threads.")
[void]$md.AppendLine("Memory is mousiki.exe's working set at the end of the window (max = the highest seen during the run).")
[void]$md.AppendLine("Pictures/s, build ms and KiB per frame come from Mousiki's own frame log and only appear while it draws pictures (Sixel).")
[void]$md.AppendLine("")
[void]$md.AppendLine("| Scenario | Shows | Size | Startup s | CPU player | CPU children | CPU total | machine | CPU terminal | Memory MB | max MB | Pictures/s | build ms | KiB/frame | Tracks | Check s | Status |")
[void]$md.AppendLine("|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|")
function Med($group, [string]$prop) {
    $vals = @($group | Where-Object { $null -ne $_.$prop } | ForEach-Object { [double]$_.$prop })
    if ($vals.Count -eq 0) { return [double]::NaN }
    return (Get-Median $vals)
}
foreach ($name in @($Results | ForEach-Object { $_.Scenario } | Select-Object -Unique)) {
    $group = @($Results | Where-Object { $_.Scenario -eq $name -and $null -ne $_.CpuTotalPct })
    $first = @($Results | Where-Object { $_.Scenario -eq $name })[0]
    if ($group.Count -eq 0) { [void]$md.AppendLine("| $name | $($first.Description) | $($first.Size) | | | | | | | | | | | | | | $($first.Status -replace '\|', '/') |"); continue }
    $status = (@($group | ForEach-Object { $_.Status }) | Sort-Object -Unique) -join ", "
    [void]$md.AppendLine(("| {0} | {1} | {2} | {3} | {4} % | {5} % | {6} % | {7} % | {8} % | {9} | {10} | {11} | {12} | {13} | {14} | {15} | {16} |" -f `
        $name, $first.Description, $first.Size, (Format-Num (Med $group "StartupSec") 2), (Format-Num (Med $group "CpuPlayerPct")), (Format-Num (Med $group "CpuChildrenPct")),
        (Format-Num (Med $group "CpuTotalPct")), (Format-Num (Med $group "CpuMachinePct") 2), (Format-Num (Med $group "CpuTerminalPct")), (Format-Num (Med $group "WorkingSetMB") 0),
        (Format-Num (Med $group "MaxWorkingSetMB") 0), (Format-Num (Med $group "PicturesPerSec")), (Format-Num (Med $group "FrameBuildMs")), (Format-Num (Med $group "KiBPerFrame") 0), (Format-Num (Med $group "Tracks") 0), (Format-Num (Med $group "CheckSec") 1), $status))
}
[void]$md.AppendLine("")
# the buffer / spectrogram history / idle aspect: each group against its first row
$aspects = @($AllScenarios | Where-Object { $_.ContainsKey("Aspect") } | ForEach-Object { $_.Aspect } | Select-Object -Unique)
$haveAspect = @($aspects | Where-Object { $a = $_; @($Results | Where-Object { $_.Scenario -in @($AllScenarios | Where-Object { $_.ContainsKey("Aspect") -and $_.Aspect -eq $a } | ForEach-Object { $_.Name }) -and $null -ne $_.CpuTotalPct }).Count -gt 0 })
if ($haveAspect.Count -gt 0) {
    [void]$md.AppendLine("## Buffer, spectrogram history and idle")
    [void]$md.AppendLine("")
    [void]$md.AppendLine("The same track or screen with the setting changed; the differences are against the first row of each group (the old default for the buffer, the history on, Reduce Motion on). Memory = mousiki.exe's working set at the end of the window; ""private"" = its private bytes.")
    [void]$md.AppendLine("")
    foreach ($a in $haveAspect) {
        [void]$md.AppendLine("**$a**")
        [void]$md.AppendLine("")
        [void]$md.AppendLine("| Scenario | Setting | Memory MB | diff MB | private MB | max MB | CPU total | diff CPU | CPU terminal |")
        [void]$md.AppendLine("|---|---|---|---|---|---|---|---|---|")
        $baseMem = $null; $baseCpu = $null
        foreach ($sc in @($AllScenarios | Where-Object { $_.ContainsKey("Aspect") -and $_.Aspect -eq $a })) {
            $g = @($Results | Where-Object { $_.Scenario -eq $sc.Name -and $null -ne $_.CpuTotalPct })
            if ($g.Count -eq 0) { continue }
            $mem = Med $g "WorkingSetMB"; $cpu = Med $g "CpuTotalPct"
            if ($null -eq $baseMem) { $baseMem = $mem; $baseCpu = $cpu }
            $dm = if ($mem -eq $baseMem) { "(base)" } else { "{0:+0;-0}" -f ($mem - $baseMem) }
            $dc = if ($cpu -eq $baseCpu) { "(base)" } else { "{0:+0.0;-0.0}" -f ($cpu - $baseCpu) }
            [void]$md.AppendLine(("| {0} | {1} | {2} | {3} | {4} | {5} | {6} % | {7} | {8} % |" -f $sc.Name, $sc.Desc, (Format-Num $mem 0), $dm, (Format-Num (Med $g "PrivateMB") 0), (Format-Num (Med $g "MaxWorkingSetMB") 0), (Format-Num $cpu), $dc, (Format-Num (Med $g "CpuTerminalPct"))))
        }
        [void]$md.AppendLine("")
    }
    [void]$md.AppendLine("A track whose decoded audio is not bigger than the Track Buffer is held whole (a 3-minute stereo MP3 is about 63 MB decoded: whole at 64 MB, a window at 24 and 8); a bigger one plays from a moving window as long as the buffer holds (20 s to 2 min). Seeking inside the window is instant, a jump outside takes 10-60 ms. SpectroHistory keeps the spectrogram analysing while another visual is on screen (about 11 MB); Low Resource Mode switches it off, caps the buffer at 8 MB and the screen at 15 fps.")
    [void]$md.AppendLine("")
}
[void]$md.AppendLine("Notes")
[void]$md.AppendLine("")
[void]$md.AppendLine("- Every run used a throw-away profile (HOME inside the results folder), lyrics and the update check off, the help wizard skipped.")
[void]$md.AppendLine("- Startup = from starting the terminal window until Mousiki answers ``mousiki --status`` (playing, when the run plays). Mousiki scans its music folders before it answers, so in the library runs this is also the time until the list is there.")
[void]$md.AppendLine("- Not covered by this script: lyrics on, audio books, radio (mousiki_radio), a second MilkDrop window, the wide three-pane layout. Windows' own console (conhost) has no Sixel, so picture runs need Windows Terminal.")
[void]$md.AppendLine("- library-check = time from ``mousiki --cmd library-check`` until the check is done; the library is hard links of a few files, so nearly every file is an identical copy (the worst case for duplicate groups).")
[void]$md.AppendLine("- The library runs use $LibraryTracks tagged MP3s made as hard links of a few files: the disk cache is warm, so a first start from a cold disk or a network share is slower. Windows Defender (realtime: $defender) scans files Mousiki opens the first time.")
if ($Terminal -eq "wt") { [void]$md.AppendLine("- Windows Terminal is one process for all its windows: the terminal CPU also counts other open tabs.") }
[void]$md.AppendLine("- Raw data: results.csv / results.json; each run's Mousiki log: logs\.")
Write-Utf8NoBom (Join-Path $OutDir "report.md") $md.ToString()

if (-not $KeepWorkFiles) {
    Write-Step "removing the generated media and profiles (keep them with -KeepWorkFiles)"
    try { Remove-Item -LiteralPath $WorkDir -Recurse -Force } catch { Write-Warning "could not remove $WorkDir : $($_.Exception.Message)" }
}
Write-Step "done: $(Join-Path $OutDir 'report.md')"
