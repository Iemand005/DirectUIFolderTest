[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$Folder,

    [Parameter(Mandatory = $true)]
    [ValidateSet('On', 'Off')]
    [string]$Mode
)

$ErrorActionPreference = 'Stop'

$Clsid = '{0CA01306-F614-480E-BEB7-5261E6DC32A4}'
$ProviderClsid = '{F158AEFF-1848-493D-8DB6-639A3F86E43A}'
$Suffix = '.' + $Clsid

function Fail([string]$Message) {
    [Console]::Error.WriteLine('Error: ' + $Message)
    exit 1
}

function Normalize-Path([string]$Path) {
    $full = [IO.Path]::GetFullPath($Path)
    if ($full.Length -gt 3) {
        $full = $full.TrimEnd('\')
    }
    return $full
}

function Get-ProtectedReason([string]$Path) {
    $norm = Normalize-Path $Path
    $root = [IO.Path]::GetPathRoot($norm)
    if ($norm -ieq $root.TrimEnd('\')) {
        return 'a drive root'
    }

    $protected = @(
        @('the user profile', $env:USERPROFILE),
        @('Desktop', [Environment]::GetFolderPath([Environment+SpecialFolder]::DesktopDirectory)),
        @('Desktop', [Environment]::GetFolderPath([Environment+SpecialFolder]::Desktop)),
        @('Documents', [Environment]::GetFolderPath([Environment+SpecialFolder]::MyDocuments)),
        @('Windows', $env:windir),
        @('Program Files', $env:ProgramFiles),
        @('Program Files', ${env:ProgramFiles(x86)})
    )

    foreach ($entry in $protected) {
        if (-not [string]::IsNullOrWhiteSpace($entry[1])) {
            if ($norm -ieq (Normalize-Path $entry[1])) {
                return $entry[0]
            }
        }
    }
    return $null
}

function Test-DllRegistered() {
    $keys = @(
        "Registry::HKEY_CLASSES_ROOT\CLSID\$Clsid\InprocServer32",
        "Registry::HKEY_CLASSES_ROOT\CLSID\$ProviderClsid\InprocServer32"
    )
    foreach ($key in $keys) {
        if (-not (Test-Path -LiteralPath $key -PathType Container)) {
            return $false
        }
        $dllPath = (Get-Item -LiteralPath $key).GetValue('')
        if ([string]::IsNullOrWhiteSpace($dllPath)) {
            return $false
        }
        if (-not (Test-Path -LiteralPath $dllPath -PathType Leaf)) {
            return $false
        }
    }
    return $true
}

try {
    if (-not (Test-Path -LiteralPath $Folder)) {
        Fail "Folder not found: $Folder"
    }

    $item = Get-Item -LiteralPath $Folder -Force
    if (-not $item.PSIsContainer) {
        Fail "Not a folder: $Folder"
    }

    $fullPath = Normalize-Path $item.FullName
    $protectedReason = Get-ProtectedReason $fullPath
    if ($protectedReason) {
        Fail "Refusing to change protected folder ($protectedReason): $fullPath"
    }

    $name = [IO.Path]::GetFileName($fullPath)
    $parent = [IO.Path]::GetDirectoryName($fullPath)
    if ([string]::IsNullOrEmpty($name) -or [string]::IsNullOrEmpty($parent)) {
        Fail "Cannot determine folder name: $fullPath"
    }

    if ($Mode -ieq 'On') {
        if (-not (Test-DllRegistered)) {
            Fail 'HelloBrowserCpl.dll is not registered. Run Install.ps1 first.'
        }
        if ($name.EndsWith($Suffix, [StringComparison]::OrdinalIgnoreCase)) {
            Fail "Folder is already in preview mode: $name"
        }

        $newName = $name + $Suffix
        $targetPath = Join-Path $parent $newName
        if (Test-Path -LiteralPath $targetPath) {
            Fail "Target already exists: $targetPath"
        }

        Rename-Item -LiteralPath $fullPath -NewName $newName -ErrorAction Stop
        Write-Host "Preview mode On: $newName"
        exit 0
    }

    if (-not $name.EndsWith($Suffix, [StringComparison]::OrdinalIgnoreCase)) {
        Fail "Folder is not in preview mode (name does not end with $Suffix): $name"
    }

    $baseName = $name.Substring(0, $name.Length - $Suffix.Length)
    if ([string]::IsNullOrWhiteSpace($baseName)) {
        Fail "Cannot remove the CLSID suffix from this folder name: $name"
    }

    $targetPath = Join-Path $parent $baseName
    if (Test-Path -LiteralPath $targetPath) {
        Fail "Target already exists: $targetPath"
    }

    $protectedTarget = Get-ProtectedReason $targetPath
    if ($protectedTarget) {
        Fail "Refusing to rename to protected folder ($protectedTarget): $targetPath"
    }

    Rename-Item -LiteralPath $fullPath -NewName $baseName -ErrorAction Stop
    Write-Host "Preview mode Off: $baseName"
    exit 0
}
catch {
    Fail $_.Exception.Message
}
