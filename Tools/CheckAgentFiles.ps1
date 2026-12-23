# Copyright (c) 2026 Steven Wright. Licensed under the MIT License.
<#
.SYNOPSIS
    Checks that AI assistants can load the AGENTS.md files and follow their links.

.DESCRIPTION
    By default, Claude Code reads AGENTS.md only if no CLAUDE.md, .claude/CLAUDE.md or CLAUDE.local.md is in the working
    folder or above it. This looks for them in the framework (skipping Intermediate, Binaries and Saved), and in every
    folder above it, which includes the host project's root. The user's own ~/.claude/CLAUDE.md doesn't count.

    It also looks for broken links in the framework's AGENTS.md and AgentDocs files, and warns about an AGENTS.md over
    12 KB, or over 32 KiB together with those in the folders above it, where some assistants stop reading. The
    Conventions submodule is left out, except as a link target.
    Exits 1 if it finds a CLAUDE.md or a broken link; the size warnings don't affect the exit code.
    Works with Windows PowerShell 5.1 and PowerShell 7.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File Tools/CheckAgentFiles.ps1
#>
[CmdletBinding()]
param(
    [string]$FrameworkRoot,

    # Also check this folder and those above it, for a project that doesn't contain the framework's folder.
    [string]$ProjectRoot
)

$ErrorActionPreference = 'Stop'
if (-not $FrameworkRoot) { $FrameworkRoot = Split-Path -Parent $PSScriptRoot }
$FrameworkRoot = (Resolve-Path $FrameworkRoot).Path

$names = 'CLAUDE.md', 'CLAUDE.local.md'
$found = New-Object System.Collections.Generic.List[string]

foreach ($file in (Get-ChildItem -Path $FrameworkRoot -Recurse -File -Force -Filter 'CLAUDE*.md')) {
    $rel = $file.FullName.Substring($FrameworkRoot.Length).Replace('\', '/')
    if ($names -contains $file.Name -and $rel -notmatch '/(Intermediate|Binaries|Saved)/') { $found.Add($file.FullName) }
}

$userFile = Join-Path $HOME '.claude\CLAUDE.md'
$starts = @(Split-Path -Parent $FrameworkRoot)
if ($ProjectRoot) { $starts += (Resolve-Path $ProjectRoot).Path }
foreach ($start in $starts) {
    for ($folder = $start; $folder; $folder = Split-Path -Parent $folder) {
        foreach ($name in ($names + '.claude\CLAUDE.md')) {
            $path = Join-Path $folder $name
            if ((Test-Path -LiteralPath $path -PathType Leaf) -and $path -ne $userFile -and -not $found.Contains($path)) {
                $found.Add($path)
            }
        }
    }
}

$maxFileBytes = 12KB
$maxChainBytes = 32KB
$conventions = Join-Path $FrameworkRoot 'Conventions'
$hasConventions = Test-Path -LiteralPath (Join-Path $conventions 'README.md')
$broken = New-Object System.Collections.Generic.List[string]
$warnings = New-Object System.Collections.Generic.List[string]

$docs = foreach ($file in (Get-ChildItem -Path $FrameworkRoot -Recurse -File -Filter '*.md')) {
    $rel = $file.FullName.Substring($FrameworkRoot.Length + 1).Replace('\', '/')
    if ($rel -match '^Conventions/' -or "/$rel" -match '/(Intermediate|Binaries|Saved)/') { continue }
    if ($file.Name -eq 'AGENTS.md' -or $rel -match '^AgentDocs/') { [pscustomobject]@{ File = $file; Rel = $rel } }
}

foreach ($doc in $docs) {
    # Links in code blocks and inline code are examples.
    $text = [System.IO.File]::ReadAllText($doc.File.FullName) -replace '(?s)```.*?```', ''
    foreach ($link in [regex]::Matches($text, '\]\(([^)\s]+)\)')) {
        $target = ($link.Groups[1].Value -split '#')[0]
        if (-not $target -or $target -match '^[a-z]+:') { continue }
        $path = [System.IO.Path]::GetFullPath((Join-Path $doc.File.DirectoryName ([uri]::UnescapeDataString($target))))
        # Without the submodule, its files can't be checked.
        if (-not $hasConventions -and $path.StartsWith($conventions)) { continue }
        if (-not (Test-Path -LiteralPath $path)) { $broken.Add("$($doc.Rel): $target") }
    }

    if ($doc.File.Name -ne 'AGENTS.md') { continue }
    if ($doc.File.Length -gt $maxFileBytes) {
        $warnings.Add(('{0} is {1:N1} KB, over {2:N0} KB.' -f $doc.Rel, ($doc.File.Length / 1KB), ($maxFileBytes / 1KB)))
    }
    $chain = 0
    for ($folder = $doc.File.DirectoryName; $folder; $folder = Split-Path -Parent $folder) {
        $parent = Join-Path $folder 'AGENTS.md'
        if (Test-Path -LiteralPath $parent -PathType Leaf) { $chain += (Get-Item -LiteralPath $parent).Length }
    }
    if ($chain -gt $maxChainBytes) {
        $warnings.Add(('{0} is {1:N1} KB with the AGENTS.md files above it, over {2:N0} KB.' -f `
            $doc.Rel, ($chain / 1KB), ($maxChainBytes / 1KB)))
    }
}

foreach ($warning in $warnings) { Write-Host "Warning: $warning" }
if ($found.Count -gt 0) {
    $found | ForEach-Object { Write-Host $_ }
    Write-Host "$($found.Count) file(s) stop Claude Code reading AGENTS.md. Move their guidance to an AGENTS.md, then delete them."
}
if ($broken.Count -gt 0) {
    $broken | ForEach-Object { Write-Host $_ }
    Write-Host "$($broken.Count) broken link(s) in the AGENTS.md and AgentDocs files."
}
if ($found.Count -gt 0 -or $broken.Count -gt 0) { exit 1 }
Write-Host 'No CLAUDE.md files hide the AGENTS.md files, and their links work.'
exit 0
