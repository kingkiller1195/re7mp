# (12.158) THE STEAM CLOUD TEST for co-op saves (docs/superpowers/specs/2026-12-17-coop-saves-design.md, "Check first").
# Question: when the launcher takes the single-player saves out of the folder, does Steam download them again, or show its conflict window?
#   -Step start   copy everything to a safe place, check the copy, then leave ONE save in the folder (your newest save, as row 1)
#   -Step look    write down what is in the folder now (changes nothing)
#   -Step end     put your saves back (game options stay as they are now)
#   -Step undo    put EVERY file back exactly as it was before "start"
# Nothing is removed before the copy was read back the same. The backup is never deleted by this script.
param(
    [Parameter(Mandatory = $true)][ValidateSet('start', 'look', 'end', 'undo')][string]$Step,
    [string]$SaveDir = '',
    [string]$Store = 'C:\Mods\re7mpresources\save-cloud-test'
)
$ErrorActionPreference = 'Stop'
$SetPattern = '^data(000|\d{3}Slot)\.bin$'   # the autosave and the manual saves: the files that will be swapped

function Find-SaveDir {
    $steam = (Get-ItemProperty 'HKCU:\Software\Valve\Steam').SteamPath
    $all = @(Get-ChildItem (Join-Path $steam 'userdata') -Directory | ForEach-Object { Join-Path $_.FullName '418370\remote\win64_save' } | Where-Object { Test-Path $_ })
    if ($all.Count -gt 1) {   # two Steam accounts on this PC: RE7 uses the folder of the one that is signed in
        $id = (Get-ItemProperty 'HKCU:\Software\Valve\Steam\ActiveProcess' -ErrorAction SilentlyContinue).ActiveUser
        if (-not $id) { throw 'This PC has RE7 saves of more than one Steam account. Start Steam, sign in with the account you play RE7 on, then run this again.' }
        $all = @($all | Where-Object { $_ -like "*\userdata\$id\*" })
    }
    if ($all.Count -ne 1) { throw "Found $($all.Count) RE7 save folders. Run again with -SaveDir and the right one: $($all -join ' ; ')" }
    $all[0]
}
function Get-Hashes([string]$Dir) {
    $h = @{}
    foreach ($f in Get-ChildItem $Dir -File) { $h[$f.Name] = (Get-FileHash $f.FullName -Algorithm SHA256).Hash }
    $h
}
function Assert-Same([string]$From, [string]$To, [string[]]$Names) {
    foreach ($n in $Names) {
        $a = (Get-FileHash (Join-Path $From $n) -Algorithm SHA256).Hash
        $b = (Get-FileHash (Join-Path $To $n) -Algorithm SHA256).Hash
        if ($a -ne $b) { throw "The copy of $n is not the same as the original." }
    }
}
function Write-Report([string]$Title) {
    $was = Get-Hashes $Backup
    $now = Get-Hashes $SaveDir
    $lines = @("== $Title  $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')")
    foreach ($n in (@($was.Keys) + @($now.Keys) | Sort-Object -Unique)) {
        if (-not $now.ContainsKey($n)) { $s = 'not in the folder' }
        elseif (-not $was.ContainsKey($n)) { $s = 'NEW' }
        elseif ($now[$n] -eq $was[$n]) { $s = 'same as the original' }
        else { $s = 'different from the original' }
        $lines += ('{0,-18} {1}' -f $n, $s)
    }
    $lines | Out-File (Join-Path $Store 'report.txt') -Append -Encoding utf8
    $lines
}

if (Get-Process re7 -ErrorAction SilentlyContinue) { throw 'Resident Evil 7 is running. Close it first.' }
$Which = Join-Path $Store 'save-folder.txt'   # written by "start", so every later step uses the same folder whoever is signed in by then
if (Test-Path $Which) {
    $first = (Get-Content $Which -Encoding UTF8 | Select-Object -First 1).Trim()
    if ($SaveDir -and ($SaveDir -ne $first)) { throw "This test was started with $first. Leave -SaveDir out." }
    $SaveDir = $first
}
if (-not $SaveDir) { $SaveDir = Find-SaveDir }
"Save folder: $SaveDir"
$Backup = Join-Path $Store 'original'
$Done = Join-Path $Store 'original.checked'

if ($Step -eq 'start') {
    if (Test-Path $Backup) { throw "A test was already started: $Backup exists. Use -Step end or -Step undo, then rename that folder." }
    $names = @(Get-ChildItem $SaveDir -File | ForEach-Object { $_.Name })
    $slots = @(Get-ChildItem $SaveDir -File | Where-Object { $_.Name -match '^data\d{3}Slot\.bin$' } | Sort-Object LastWriteTime)
    if ($slots.Count -lt 2) { throw 'At least two manual saves are needed for this test.' }
    New-Item -ItemType Directory -Path $Backup -Force | Out-Null
    $SaveDir | Out-File $Which -Encoding utf8
    foreach ($n in $names) { Copy-Item (Join-Path $SaveDir $n) $Backup }
    Assert-Same $SaveDir $Backup $names
    "$($names.Count) files, $(Get-Date)" | Out-File $Done -Encoding utf8
    foreach ($n in $names) { if ($n -match $SetPattern) { Remove-Item (Join-Path $SaveDir $n) } }
    Copy-Item (Join-Path $Backup $slots[-1].Name) (Join-Path $SaveDir 'data001Slot.bin')
    Write-Report 'START: one save left in the folder'
    "`nYour saves are safe in $Backup. Now start RE7 from Steam."
    return
}
if (-not (Test-Path $Done)) { throw "There is no checked copy in $Store. Run -Step start first." }
if ($Step -eq 'look') { Write-Report 'LOOK'; return }

# end / undo: keep what is there now, then put the originals back
$aside = Join-Path $Store ("before-$Step " + (Get-Date -Format 'yyyy-MM-dd HH-mm-ss'))
New-Item -ItemType Directory -Path $aside | Out-Null
$now = @(Get-ChildItem $SaveDir -File | ForEach-Object { $_.Name })
foreach ($n in $now) { Copy-Item (Join-Path $SaveDir $n) $aside }
Assert-Same $SaveDir $aside $now
Write-Report "BEFORE $($Step.ToUpper())"
$names = @(Get-ChildItem $Backup -File | ForEach-Object { $_.Name })
if ($Step -eq 'end') { $names = @($names | Where-Object { $_ -match $SetPattern }) }
foreach ($n in $now) { if (($n -match $SetPattern) -and ($names -notcontains $n)) { Remove-Item (Join-Path $SaveDir $n) } }
foreach ($n in $names) { Copy-Item (Join-Path $Backup $n) (Join-Path $SaveDir $n) -Force }
Assert-Same $Backup $SaveDir $names
Write-Report "AFTER $($Step.ToUpper())"
"`nYour saves are back and checked."
