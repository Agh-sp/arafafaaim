# watch_proxy.ps1 - run BEFORE starting the game (separate admin terminal).
# Records into C:\Users\Public\che2323at.log whether zula.exe loaded our DLL
# (d3dx9_47.dll / d3dx9_42.dll / d3dx9_43.dll) and from which path.
# Usage:  powershell -ExecutionPolicy Bypass -File .\watch_proxy.ps1
# Stop:   Ctrl+C

$log = "C:\Users\Public\che2323at.log"
$seenPid = 0
$seenTime = $null
$reported = @{}

function Log([string]$m) {
    $line = "{0} [watch] {1}" -f (Get-Date -Format "HH:mm:ss"), $m
    Add-Content -Path $log -Value $line -ErrorAction SilentlyContinue
    Write-Host $line
}

$isAdmin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
Log "watcher started (Ctrl+C to stop). admin=$isAdmin"
Log "watching for zula.exe + d3dx9_47 / d3dx9_42 / d3dx9_43 modules"

while ($true) {
    $p = Get-Process zula -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($p) {
        if ($p.Id -ne $seenPid) {
            $seenPid = $p.Id
            $seenTime = Get-Date
            $reported = @{}
            Log "zula.exe STARTED pid=$($p.Id)"
        }

        try {
            $mods = $p.Modules
            foreach ($m in $mods) {
                $interesting = ($m.ModuleName -match '^(d3dx9_47|d3dx9|che2323at)') -or ($m.FileName -like 'F:\Zula\Game\*')
                if ($interesting) {
                    $key = $m.ModuleName + '@' + $m.FileName
                    if (-not $reported.ContainsKey($key)) {
                        $reported[$key] = $true
                        Log "LOADED: $($m.ModuleName)  <-  $($m.FileName)"
                    }
                }
            }

            # one-shot summary 15s after game start: which candidate DLLs are in?
            if (-not $reported.ContainsKey('summary') -and $seenTime -and ((Get-Date) - $seenTime).TotalSeconds -gt 15) {
                $reported['summary'] = $true
                $hasRef = [bool]($mods | Where-Object { $_.ModuleName -eq 'd3dx9_47.dll' })
                $has42  = [bool]($mods | Where-Object { $_.ModuleName -eq 'd3dx9_42.dll' })
                $has43  = [bool]($mods | Where-Object { $_.ModuleName -eq 'd3dx9_43.dll' })
                $gameDir = ($mods | Where-Object { $_.FileName -like 'F:\Zula\Game\*' } | ForEach-Object { $_.ModuleName }) -join ', '
                Log "SUMMARY@15s: d3dx9_47=$hasRef d3dx9_42=$has42 d3dx9_43=$has43"
                Log "game-folder modules: $gameDir"
                if (-not $hasRef -and -not $has42 -and -not $has43) {
                    Log "VERDICT: game loaded NONE of the candidates - wrong name or load blocked (next: dumpbin /imports zula.exe)"
                }
                if ($hasRef) {
                    Log "VERDICT: d3dx9_47.dll IS loaded - check DLL log lines below for DllMain/GU progress"
                }
            }
        } catch {
            if (-not $reported.ContainsKey('moderr')) {
                $reported['moderr'] = $true
                Log "cannot read modules (run watcher as Administrator): $($_.Exception.Message)"
            }
        }
    } else {
        if ($seenPid -ne 0) {
            Log "zula.exe EXITED pid=$seenPid"
            $seenPid = 0
            $seenTime = $null
            $reported = @{}
        }
    }
    Start-Sleep -Seconds 2
}
