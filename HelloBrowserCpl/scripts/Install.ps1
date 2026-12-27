[CmdletBinding()]
param(
    [string]$DllPath = ''
)

$ErrorActionPreference = 'Stop'

$identity = [Security.Principal.WindowsIdentity]::GetCurrent()
$principal = New-Object Security.Principal.WindowsPrincipal($identity)
if (-not $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
    [Console]::Error.WriteLine('Error: Run Install.ps1 as Administrator.')
    exit 1
}

function Fail([string]$Message) {
    [Console]::Error.WriteLine('Error: ' + $Message)
    exit 1
}

$Clsid = '{0CA01306-F614-480E-BEB7-5261E6DC32A4}'
$ProviderClsid = '{F158AEFF-1848-493D-8DB6-639A3F86E43A}'
$installDir = Join-Path $env:ProgramFiles 'HelloBrowserCpl'
$destDll = Join-Path $installDir 'HelloBrowserCpl.dll'
$destBuiltin = Join-Path $installDir 'builtin.html'

try {
    $scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
    $repoRoot = Split-Path -Parent (Split-Path -Parent $scriptDir)

    if ([string]::IsNullOrWhiteSpace($DllPath)) {
        $candidates = @(
            (Join-Path $repoRoot 'build\Release-x64\HelloBrowserCpl\HelloBrowserCpl.dll'),
            (Join-Path $repoRoot 'build\Debug-x64\HelloBrowserCpl\HelloBrowserCpl.dll')
        )
        foreach ($candidate in $candidates) {
            if (Test-Path -LiteralPath $candidate -PathType Leaf) {
                $DllPath = $candidate
                break
            }
        }
    }

    if ([string]::IsNullOrWhiteSpace($DllPath) -or -not (Test-Path -LiteralPath $DllPath -PathType Leaf)) {
        Fail 'HelloBrowserCpl.dll not found. Build the project or pass -DllPath.'
    }

    $srcDir = Split-Path -Parent ([IO.Path]::GetFullPath($DllPath))
    $srcBuiltin = Join-Path $srcDir 'builtin.html'
    if (-not (Test-Path -LiteralPath $srcBuiltin -PathType Leaf)) {
        Fail "builtin.html not found next to the DLL: $srcBuiltin"
    }

    New-Item -ItemType Directory -Path $installDir -Force | Out-Null
    Copy-Item -LiteralPath $DllPath -Destination $destDll -Force
    Copy-Item -LiteralPath $srcBuiltin -Destination $destBuiltin -Force

    $proc = Start-Process -FilePath (Join-Path $env:windir 'System32\regsvr32.exe') -ArgumentList @('/s', "`"$destDll`"") -Wait -PassThru -NoNewWindow
    if ($proc.ExitCode -ne 0) {
        Fail "regsvr32 failed with exit code $($proc.ExitCode)."
    }

    foreach ($key in @(
        "Registry::HKEY_CLASSES_ROOT\CLSID\$Clsid\InprocServer32",
        "Registry::HKEY_CLASSES_ROOT\CLSID\$ProviderClsid\InprocServer32"
    )) {
        if (-not (Test-Path -LiteralPath $key -PathType Container)) {
            Fail "Registration check failed: $key not found."
        }
    }

    Write-Host "Installed HelloBrowserCpl to $installDir and registered it."
    Write-Host 'Restart Explorer before opening an activated folder.'
    exit 0
}
catch {
    Fail $_.Exception.Message
}
