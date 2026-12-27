param(
    [string]$Parent = [Environment]::GetFolderPath('Desktop'),
    [string]$Name = 'Hello DirectUI'
)

# Folder CLSID from HelloCpl\Guid.h (CLSID_HelloFolder)
$clsid = '{33266D85-6035-474C-B85C-ABF5A504AA03}'

$target = [IO.Path]::Combine($Parent, "$Name.$clsid")

if ([IO.Directory]::Exists($target) -or [IO.File]::Exists($target)) {
    Write-Host "Already exists; nothing created: $target"
    return
}

[void][IO.Directory]::CreateDirectory($target)
Write-Host "Created: $target"
