# Copyright (c) 2026 Steven Wright. Licensed under the MIT License.
<#
.SYNOPSIS
    Finds CLAUDE.md files that stop Claude Code reading the AGENTS.md files.

.DESCRIPTION
    By default, Claude Code reads AGENTS.md only if no CLAUDE.md, .claude/CLAUDE.md or CLAUDE.local.md is in the working
    folder or above it. This looks for them in the framework (skipping Intermediate, Binaries and Saved), and in every
    folder above it, which includes the host project's root. The user's own ~/.claude/CLAUDE.md doesn't count.
    Exits 1 if it finds any.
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

if ($found.Count -gt 0) {
    $found | ForEach-Object { Write-Host $_ }
    Write-Host "$($found.Count) file(s) stop Claude Code reading AGENTS.md. Move their guidance to an AGENTS.md, then delete them."
    exit 1
}
Write-Host 'No CLAUDE.md files hide the AGENTS.md files.'
exit 0
