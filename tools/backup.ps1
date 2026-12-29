# Makes a local backup of the project in .backups/ (never committed).
# Each backup is one zip of the source, config, docs, tools and git history.
# The game itself, extracted game files, downloaded tools and build output are left out.
param([int]$Keep = 48)

$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$dest = Join-Path $root '.backups'
New-Item -ItemType Directory -Force $dest | Out-Null

$exclude = 'game_files', 'orig', 'build', '.tools', '.backups', '.ninja_lock'
$rootPrefix = $root.TrimEnd('\') + '\'
$files = Get-ChildItem $root -Force |
    Where-Object { $exclude -notcontains $_.Name } |
    ForEach-Object { if ($_.PSIsContainer) { Get-ChildItem $_.FullName -Recurse -File -Force } else { $_ } }

$name = 'backup-' + (Get-Date -Format 'yyyyMMdd-HHmmss') + '.zip'
$final = Join-Path $dest $name
$temp = "$final.partial"

Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
$zip = [IO.Compression.ZipFile]::Open($temp, 'Create')
$gone = 0
try {
    foreach ($f in $files) {
        $entry = $f.FullName.Substring($rootPrefix.Length).Replace('\', '/')
        # A build or git may delete its temporary files meanwhile
        if (-not (Test-Path -LiteralPath $f.FullName)) { $gone++; continue }
        [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $f.FullName, $entry, 'Fastest')
    }
} finally { $zip.Dispose() }

# Read the finished zip back before giving it its final name.
$check = [IO.Compression.ZipFile]::OpenRead($temp)
try { $count = $check.Entries.Count } finally { $check.Dispose() }
if ($count -ne @($files).Count - $gone) { throw "Backup is incomplete: $count of $(@($files).Count) files" }
Move-Item $temp $final

# Only prune backups this script made, oldest first.
Get-ChildItem $dest -Filter 'backup-????????-??????.zip' |
    Sort-Object Name -Descending | Select-Object -Skip $Keep | Remove-Item -Confirm:$false

"{0}: {1} files, {2:N1} MB" -f $name, $count, ((Get-Item $final).Length / 1MB)
