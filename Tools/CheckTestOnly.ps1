# Copyright (c) 2026 Steven Wright. Licensed under the MIT License.
<#
.SYNOPSIS
    Checks that test-only code is used only in test modules.

.DESCRIPTION
    Scans the framework's .h and .cpp files (skipping Platform/External, Intermediate, Binaries and Saved) and fails if
    DrsCounterfeitBadge.h or Drs::CounterfeitBadge appears outside a module whose name ends in Tests. CounterfeitBadge can
    make any badge, so code that used it could call any badged function. DrsBadge.h and DrsCounterfeitBadge.h themselves
    are allowed.
    See ProjectRules/Testing.md. Works with Windows PowerShell 5.1 and PowerShell 7.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File Tools/CheckTestOnly.ps1
#>
[CmdletBinding()]
param(
    [string]$FrameworkRoot
)

$ErrorActionPreference = 'Stop'
if (-not $FrameworkRoot) { $FrameworkRoot = Split-Path -Parent $PSScriptRoot }
$FrameworkRoot = (Resolve-Path $FrameworkRoot).Path
$errors = New-Object System.Collections.Generic.List[string]

function Get-RelativePath([string]$Path) {
    return $Path.Substring($FrameworkRoot.Length).TrimStart('\', '/').Replace('\', '/')
}

$skip = '/(Platform/External|Intermediate|Binaries|Saved)/'
$testModule = '/Source/\w+Tests/'
$allowed = @(
    'Base/DrsBase/Source/DrsBase/Public/DrsBase/Patterns/DrsBadge.h',
    'Base/DrsBase/Source/DrsBase/Public/DrsBase/Patterns/DrsCounterfeitBadge.h'
)
$files = Get-ChildItem -Path $FrameworkRoot -Recurse -File -Include *.h, *.cpp |
    Where-Object {
        $rel = Get-RelativePath $_.FullName
        ('/' + $rel) -notmatch $skip -and ('/' + $rel) -notmatch $testModule -and $allowed -notcontains $rel
    }

$pattern = '\bDrsCounterfeitBadge\.h\b|\bCounterfeitBadge\b'
foreach ($file in $files) {
    $rel = Get-RelativePath $file.FullName
    $lineNo = 0
    foreach ($line in (Get-Content $file.FullName)) {
        $lineNo++
        if ($line -cmatch $pattern) {
            $errors.Add("${rel}:${lineNo}: Test-only code outside a Tests module: $($line.Trim())")
        }
    }
}

if ($errors.Count -gt 0) {
    $errors | ForEach-Object { Write-Host $_ }
    Write-Host "$($errors.Count) test-only violation(s)."
    exit 1
}
Write-Host "Checked $($files.Count) non-test files under $FrameworkRoot"
Write-Host 'No test-only code outside test modules.'
