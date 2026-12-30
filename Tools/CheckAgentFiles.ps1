# Copyright (c) 2026 Steven Wright. Licensed under the MIT License.
<#
.SYNOPSIS
    Checks that AI assistants can load the AGENTS.md files and follow their links.

.DESCRIPTION
    By default, Claude Code reads AGENTS.md only if no CLAUDE.md, .claude/CLAUDE.md or CLAUDE.local.md is in the working
    folder or above it. This looks for them in the framework (skipping Intermediate, Binaries and Saved), and in every
    folder above it, which includes the host project's root. The user's own ~/.claude/CLAUDE.md doesn't count.

    It also looks for broken links in the framework's AGENTS.md, AgentDocs and ProjectRules files, and for links from them
    to Docs, which is for people and may change at any time. It warns about an AGENTS.md over 12 KB, or over 32 KiB together
    with those in the folders above it, where some assistants stop reading. The Conventions submodule is left out, except
    as a link target.

    It warns too about a DRS or XR class, a console variable, an asset or a source file named in backticks in those files
    that is no longer in the framework. A name with a wildcard or a placeholder isn't checked.
    Exits 1 if it finds a CLAUDE.md, a broken link or a link to Docs; the warnings don't affect the exit code.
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
$humanDocs = (Join-Path $FrameworkRoot 'Docs') + '\'
$hasConventions = Test-Path -LiteralPath (Join-Path $conventions 'README.md')
$broken = New-Object System.Collections.Generic.List[string]
$toDocs = New-Object System.Collections.Generic.List[string]
$warnings = New-Object System.Collections.Generic.List[string]

$docs = foreach ($file in (Get-ChildItem -Path $FrameworkRoot -Recurse -File -Filter '*.md')) {
    $rel = $file.FullName.Substring($FrameworkRoot.Length + 1).Replace('\', '/')
    if ($rel -match '^Conventions/' -or "/$rel" -match '/(Intermediate|Binaries|Saved)/') { continue }
    if ($file.Name -eq 'AGENTS.md' -or $rel -match '^(AgentDocs|ProjectRules)/') { [pscustomobject]@{ File = $file; Rel = $rel } }
}

# Every word in the framework's source and config, and every file's name, to look names up in.
$known = New-Object System.Collections.Generic.HashSet[string]
$sourceTypes = '.h', '.cpp', '.inl', '.cs', '.ini', '.xml', '.ps1', '.uplugin', '.json'
foreach ($file in (Get-ChildItem -Path $FrameworkRoot -Recurse -File)) {
    if ($file.FullName.Substring($FrameworkRoot.Length) -match '[\\/](Intermediate|Binaries|Saved|Conventions)[\\/]') { continue }
    [void]$known.Add($file.Name)
    [void]$known.Add($file.BaseName)
    if ($sourceTypes -notcontains $file.Extension) { continue }
    foreach ($word in [regex]::Matches([System.IO.File]::ReadAllText($file.FullName), '\w+(?:\.\w+)*')) {
        [void]$known.Add($word.Value)
        foreach ($part in $word.Value.Split('.')) { [void]$known.Add($part) }
    }
}

# DRS and XR types, plugins and modules; console variables and tests; assets; and source files.
$namePattern = '^(?:[UAFTEIS]?(?:Drs|Xr)[A-Z]\w*|Drs(?:\.\w+)+|(?:A?BP|DA|IMC|M|SM|SK|AS)_\w+|[\w.]+\.(?:h|cpp|ps1|ini|xml|uplugin))$'

foreach ($doc in $docs) {
    # Links in code blocks and inline code are examples.
    $text = [System.IO.File]::ReadAllText($doc.File.FullName) -replace '(?s)```.*?```', ''
    foreach ($link in [regex]::Matches($text, '\]\(([^)\s]+)\)')) {
        $target = ($link.Groups[1].Value -split '#')[0]
        if (-not $target -or $target -match '^[a-z]+:') { continue }
        $path = [System.IO.Path]::GetFullPath((Join-Path $doc.File.DirectoryName ([uri]::UnescapeDataString($target))))
        if ("$path\".StartsWith($humanDocs, 'OrdinalIgnoreCase')) { $toDocs.Add("$($doc.Rel): $target"); continue }
        # Without the submodule, its files can't be checked.
        if (-not $hasConventions -and $path.StartsWith($conventions)) { continue }
        if (-not (Test-Path -LiteralPath $path)) { $broken.Add("$($doc.Rel): $target") }
    }

    foreach ($span in ([regex]::Matches($text, '`([^`\r\n]+)`') | ForEach-Object { $_.Groups[1].Value } | Sort-Object -Unique)) {
        # A placeholder, a wildcard, or a name of the host project's or another repository's can't be looked up.
        if ($span -match '[*<>]' -or $span -match '^(DrsXr(Test)?(Project|Content)|Default(Editor|Engine|Game|Input|DeviceProfiles)\.ini)$') { continue }
        $name = (($span -replace '\(.*$', '') -split '::|/|\s')[-1]
        if ($name -cnotmatch $namePattern -or $known.Contains($name)) { continue }
        # A group of tests or console variables, such as Drs.XrGame, is only the start of their names.
        $prefix = "$name."
        if ($name -like 'Drs.*' -and ($known | Where-Object { $_.StartsWith($prefix) } | Select-Object -First 1)) { continue }
        $warnings.Add("$($doc.Rel) names '$span', which is not in the framework.")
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
    Write-Host "$($broken.Count) broken link(s) in the AGENTS.md, AgentDocs and ProjectRules files."
}
if ($toDocs.Count -gt 0) {
    $toDocs | ForEach-Object { Write-Host $_ }
    Write-Host "$($toDocs.Count) link(s) to Docs, which is for people. State the rule in the file, or point to the source or config."
}
if ($found.Count -gt 0 -or $broken.Count -gt 0 -or $toDocs.Count -gt 0) { exit 1 }
Write-Host 'No CLAUDE.md files hide the AGENTS.md files, and their links work.'
exit 0
