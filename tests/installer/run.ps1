# Runs the Windows installer silently into a folder with a space in its
# name, checks what it installed (files, C++ runtime, Start menu shortcut,
# start with Windows, uninstall entry) and that the installed LCDHost runs,
# that an upgrade waits while LCDHost runs, then uninstalls and checks that
# everything is gone but the uninstaller kept by the in-place run.
# Usage: pwsh tests/installer/run.ps1 <setup.exe>
param([Parameter(Mandatory)][string]$Setup)

$ErrorActionPreference = 'Stop'
$Setup = (Resolve-Path $Setup).Path
$dir = Join-Path ([IO.Path]::GetTempPath()) 'LCDHost test\app'
$exe = Join-Path $dir 'bin\LCDHost.exe'
$shortcut = Join-Path $env:APPDATA 'Microsoft\Windows\Start Menu\Programs\LCDHost.lnk'
$runKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'
$uninstallKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\LCDHost'

function Check([bool]$ok, [string]$what) {
    if (-not $ok) { throw "FAIL: $what" }
    Write-Output "ok: $what"
}

# NSIS: /D must come last, unquoted.
function Install {
    $p = Start-Process -FilePath $Setup -ArgumentList "/S /D=$dir" -PassThru -Wait
    return $p.ExitCode
}

function Start-LCDHost {
    $env:QT_QPA_PLATFORM = 'offscreen'
    return Start-Process -FilePath $exe -PassThru
}

Check ((Install) -eq 0) 'the installer succeeds'
foreach ($file in 'bin\LCDHost.exe', 'bin\Qt6Core.dll', 'bin\LH_Text.dll', 'bin\hidapi.dll',
                  'bin\vcruntime140.dll', 'bin\msvcp140.dll', 'layouts', 'uninstall.exe') {
    Check (Test-Path (Join-Path $dir $file)) "$file is installed"
}
Check (-not (Test-Path (Join-Path $dir 'bin\vc_redist.x64.exe'))) 'no vc_redist (the runtime is next to LCDHost)'
Check (Test-Path $shortcut) 'the Start menu shortcut exists'
$run = (Get-ItemProperty $runKey).LCDHost
Check ($run -eq "`"$exe`" --hidden") "LCDHost starts with Windows ($run)"
$entry = Get-ItemProperty $uninstallKey
Check ($entry.InstallLocation -eq $dir) 'the uninstall entry names the folder'
Check ($entry.DisplayVersion -ne $null) "the uninstall entry has the version $($entry.DisplayVersion)"

$p = Start-LCDHost
Start-Sleep -Seconds 20
Check (-not $p.HasExited) 'the installed LCDHost runs for 20 s'

# An upgrade while LCDHost runs gives up (silently) and leaves it installed.
Check ((Install) -ne 0) 'an upgrade gives up while LCDHost runs'
Check (Test-Path $exe) 'LCDHost is still installed'
Stop-Process -Id $p.Id -Force
$p.WaitForExit()
Check ((Install) -eq 0) 'the upgrade succeeds once LCDHost exited'

# _?= runs the uninstaller in place, so that it can be waited for.
$p = Start-Process -FilePath (Join-Path $dir 'uninstall.exe') -ArgumentList "/S _?=$dir" -PassThru -Wait
Check ($p.ExitCode -eq 0) 'the uninstaller succeeds'
Check (-not (Test-Path (Join-Path $dir 'bin'))) 'bin is removed'
Check (-not (Test-Path (Join-Path $dir 'layouts'))) 'layouts is removed'
Check (-not (Test-Path $shortcut)) 'the Start menu shortcut is removed'
Check ($null -eq (Get-ItemProperty $runKey).LCDHost) 'LCDHost no longer starts with Windows'
Check (-not (Test-Path $uninstallKey)) 'the uninstall entry is removed'
Write-Output 'OK: the installer installs, upgrades and uninstalls LCDHost cleanly'
