# HelloBrowserCpl — minimal DirectUI Control Panel page

A Hello World Control Panel folder rendered by Explorer's built-in layout folder
`{328B0346-7EAF-4BBE-A479-7CB88A095F5B}` (`dui70.dll`). This DLL supplies only the
page definition (`XMLFILE` 100), the DirectUI markup (`UIFILE` 1001), and the element
provider COM object `{F158AEFF-1848-493D-8DB6-639A3F86E43A}`.

Folder CLSID: `{0CA01306-F614-480E-BEB7-5261E6DC32A4}`

## Build (x64 only)

The DirectUI submodule supplies headers and a stub implementation used only to generate
`dui70.lib`; at runtime Explorer loads the real `C:\Windows\System32\dui70.dll`.
Never copy the stub `dui70.dll` or `DUser.dll` next to `HelloBrowserCpl.dll` or into a system folder.

From a Developer Command Prompt (Visual Studio with the installed v145 toolset):

```cmd
msbuild HelloBrowserCpl.sln /p:Configuration=Debug /p:Platform=x64 /p:PlatformToolset=v145 /m
```

or for Release:

```cmd
msbuild HelloBrowserCpl.sln /p:Configuration=Release /p:Platform=x64 /p:PlatformToolset=v145 /m
```

`/p:PlatformToolset=v145` is needed because the submodule project files pin `v143`
while only `v145` is installed locally; this global property overrides them without
editing the submodule. Output:

- `build\Debug-x64\HelloBrowserCpl\HelloBrowserCpl.dll` (or `build\Release-x64\HelloBrowserCpl\HelloBrowserCpl.dll`)
- stub libraries live separately under `build\<Config>-x64\DirectUI\` and `...\DUser\`.

Important build setting: `TreatWChar_tAsBuiltInType=false` (`/Zc:wchar_t-`), so the
`dui70` imports use `unsigned short` (`PEBG`) and match the real system `dui70.dll` exports.

Before registering, check the imports:

```cmd
dumpbin /imports build\Debug-x64\HelloBrowserCpl\HelloBrowserCpl.dll
dumpbin /exports C:\Windows\System32\dui70.dll
```

Every `dui70.dll` import must appear in the system DLL's export list with the same
decorated name.

## Register (admin)

From an elevated Command Prompt, passing the full path of the built DLL:

```cmd
regsvr32 "C:\Users\Lasse\Documents\Projects\DirectUIFolderTest\build\Debug-x64\HelloBrowserCpl\HelloBrowserCpl.dll"
```

Then restart Explorer (sign out/in, or restart `explorer.exe` from Task Manager).

## Open

```powershell
explorer "shell:::{0CA01306-F614-480E-BEB7-5261E6DC32A4}"
```

It also appears in Control Panel under `System.ApplicationName` = `Lasse.HelloBrowser`.
Run `.\tools\New-HelloFolder.ps1` to create an empty `Hello Browser.{0CA01306-F614-480E-BEB7-5261E6DC32A4}` folder on your Desktop (`-Parent` / `-Name` to customize); double-click it to open the page, and delete only that folder to remove it.
Keep the folder empty: any files inside it would be hidden behind the page.

## Debug

Attach Visual Studio to `explorer.exe` and set breakpoints in `DllGetClassObject`,
`CElementProvider::SetResourceID`, and `CElementProvider::CreateDUI`. Restart Explorer
before rebuilding, because Explorer holds a lock on `HelloBrowserCpl.dll`.

## Unregister (admin)

```cmd
regsvr32 /u "C:\Users\Lasse\Documents\Projects\DirectUIFolderTest\build\Debug-x64\HelloBrowserCpl\HelloBrowserCpl.dll"
```

Restart Explorer afterwards. This removes the exact keys and values created by
`DllRegisterServer`: the folder and provider CLSIDs under `HKCR\CLSID`, the
`ControlPanel\NameSpace` key, and the named value under `Shell Extensions\Approved`.
