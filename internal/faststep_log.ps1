# ============================================================================
# faststep_log.ps1 - one-shot session reporter
# Everything about a run (state BEFORE, kminject console, kdmapper text,
# logs, bugcheck history) goes into ONE text file you can copy/paste.
#
# Run as Administrator from the repo root:
#   powershell -ExecutionPolicy Bypass -File .\internal\faststep_log.ps1
#
# Flow: report starts -> kminject runs (driver first) -> start the game when
# kminject asks -> injection -> report finishes.
# After ANY event (success or BSOD): send  C:\Users\Public\faststep_session.txt
# If a BSOD kills this script: reboot, run it AGAIN, then send the file
# (the new bugcheck will be in the history section).
# ============================================================================

$out = "C:\Users\Public\faststep_session.txt"
function WL($s) { Add-Content -LiteralPath $out -Value ([string]$s) -Encoding UTF8 }

WL ""
WL "===================== SESSION $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss') ====================="

# --- repo / build state ---
try { WL ("git: " + (git log -1 --oneline 2>&1)) } catch { WL "git: n/a" }
$repo = (Get-Location).Path
WL ("cwd: " + $repo)
foreach ($name in @("internal\d3dref9.dll", "internal\kminject.exe")) {
    $p = Join-Path $repo $name
    if (Test-Path -LiteralPath $p) {
        $i = Get-Item -LiteralPath $p
        WL ("file: " + $i.FullName + " | " + $i.Length + " bytes | " + $i.LastWriteTime)
    } else {
        WL ("file MISSING: " + $p + "  (run internal\build_internal.bat)")
    }
}
$drv = Get-ChildItem -LiteralPath $repo -Recurse -Filter "drv.sys" -ErrorAction SilentlyContinue | Select-Object -First 1
if ($drv) { WL ("file: " + $drv.FullName + " | " + $drv.Length + " bytes | " + $drv.LastWriteTime) }
else      { WL "file: drv.sys NOT FOUND in repo" }

# --- bugcheck history (a BSOD stays here forever) ---
WL "--- bugcheck history (last 5) ---"
try {
    Get-WinEvent -FilterHashtable @{LogName = 'System'; Id = 1001} -MaxEvents 5 -ErrorAction Stop | ForEach-Object {
        WL ("BUGCHECK " + $_.TimeCreated + " :: " + ($_.Message -replace "\s+", " "))
    }
} catch { WL "bugcheck history: none/unavailable" }

# --- manual kdmapper run capture (if the user ran kdmapper_logged style) ---
$km = "C:\Users\Public\faststep_kdmapper.txt"
if (Test-Path -LiteralPath $km) {
    WL "--- faststep_kdmapper.txt (manual kdmapper run, tail 60) ---"
    Get-Content -LiteralPath $km -Tail 60 | ForEach-Object { WL $_ }
}

# --- kminject.log BEFORE this run ---
$kl = Join-Path $repo "internal\kminject.log"
if (Test-Path -LiteralPath $kl) {
    WL "--- kminject.log (tail 80 BEFORE this run) ---"
    Get-Content -LiteralPath $kl -Tail 80 | ForEach-Object { WL $_ }
}

# --- RUN kminject: stream every line into the report ---
WL ("--- RUN kminject START " + (Get-Date -Format 'HH:mm:ss') + " ---")
$kexe = Join-Path $repo "internal\kminject.exe"
if (-not (Test-Path -LiteralPath $kexe)) {
    WL "kminject.exe MISSING - run internal\build_internal.bat first"
} else {
    & $kexe 2>&1 | ForEach-Object { WL $_; Write-Host $_ }
    WL ("--- RUN kminject END " + (Get-Date -Format 'HH:mm:ss') + " exit=" + $LASTEXITCODE + " ---")
}

# --- AFTER: logs again ---
if (Test-Path -LiteralPath $kl) {
    WL "--- kminject.log (tail 80 AFTER run) ---"
    Get-Content -LiteralPath $kl -Tail 80 | ForEach-Object { WL $_ }
}
$pub = "C:\Users\Public\che2323at.log"
if (Test-Path -LiteralPath $pub) {
    WL "--- C:\Users\Public\che2323at.log (tail 60) ---"
    Get-Content -LiteralPath $pub -Tail 60 | ForEach-Object { WL $_ }
}
$glog = "F:\Zula\Game\che2323at.log"
if (Test-Path -LiteralPath $glog) {
    WL "--- game log F:\Zula\Game\che2323at.log (tail 60) ---"
    Get-Content -LiteralPath $glog -Tail 60 | ForEach-Object { WL $_ }
}

WL "--- bugcheck history after run (last 3) ---"
try {
    Get-WinEvent -FilterHashtable @{LogName = 'System'; Id = 1001} -MaxEvents 3 -ErrorAction Stop | ForEach-Object {
        WL ("BUGCHECK " + $_.TimeCreated + " :: " + ($_.Message -replace "\s+", " "))
    }
} catch { WL "none" }

WL "===================== END SESSION ====================="
Write-Host ""
Write-Host "REPORT FILE: $out"
Write-Host "Open it, copy everything, and send it."
