[CmdletBinding()]
param(
    [switch]$Force
)

$ErrorActionPreference = 'Stop'

$identity = [Security.Principal.WindowsIdentity]::GetCurrent()
$principal = New-Object Security.Principal.WindowsPrincipal($identity)
if (-not $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
    [Console]::Error.WriteLine('Error: Run Uninstall.ps1 as Administrator.')
    exit 1
}

function Fail([string]$Message) {
    [Console]::Error.WriteLine('Error: ' + $Message)
    exit 1
}

$installDir = Join-Path $env:ProgramFiles 'HelloBrowserCpl'
$destDll = Join-Path $installDir 'HelloBrowserCpl.dll'

try {
    Write-Host 'Activated folders should be switched Off with Deactivate.cmd or Set-PreviewMode.ps1 -Mode Off before uninstalling.'
    Write-Host 'Otherwise their names keep the CLSID suffix and they open as ordinary folders.'

    if (-not $Force) {
        $answer = Read-Host 'Continue uninstall? (y/N)'
        if ($answer -notmatch '^(y|yes)$') {
            Write-Host 'Uninstall cancelled.'
            exit 0
        }
    }

    if (-not (Test-Path -LiteralPath $destDll -PathType Leaf)) {
        Fail "Installed DLL not found: $destDll"
    }

    $proc = Start-Process -FilePath (Join-Path $env:windir 'System32\regsvr32.exe') -ArgumentList @('/s', '/u', "`"$destDll`"") -Wait -PassThru -NoNewWindow
    if ($proc.ExitCode -ne 0) {
        Fail "regsvr32 /u failed with exit code $($proc.ExitCode)."
    }

    Remove-Item -LiteralPath $installDir -Recurse -Force -ErrorAction Stop
    Write-Host "Uninstalled HelloBrowserCpl from $installDir."
    Write-Host 'Restart Explorer to finish.'
    exit 0
}
catch {
    Fail $_.Exception.Message
}
