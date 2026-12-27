# HelloBrowserCpl — DirectUI folder/preview page hosting IWebBrowser2

A Control Panel folder page rendered by Explorer's built-in layout folder
`{328B0346-7EAF-4BBE-A479-7CB88A095F5B}` (`dui70.dll`). The page hosts an ATL
`Shell.Explorer.2` (Internet Explorer) control that shows the opened folder's
`index.html`.

Folder CLSID: `{0CA01306-F614-480E-BEB7-5261E6DC32A4}`
Element provider CLSID: `{F158AEFF-1848-493D-8DB6-639A3F86E43A}`

## Folder preview mode

Activating a folder renames it from `Name` to `Name.{0CA01306-F614-480E-BEB7-5261E6DC32A4}`.
When Explorer opens that folder, the page loads `index.html` from the folder.

- If the folder has no `index.html`, the built-in page next to the DLL explains how to add one.
- Relative links from `index.html` to other local HTML files in the same folder work.
- Each opened folder uses its own path. Two activated folders can be open at the same time.
- The folder's files stay where they are. The scripts never delete or move folder contents.

### Warning

Activated folders run their HTML in the Internet Explorer engine inside Explorer, so only
activate folders whose files you trust.

### Scripts (outside the content folder)

The scripts live in `HelloBrowserCpl\scripts\` and are not copied into the preview content folder.

```powershell
# Turn preview mode on or off for one folder
.\Set-PreviewMode.ps1 -Folder "C:\Path\To\MyPage" -Mode On
.\Set-PreviewMode.ps1 -Folder "C:\Path\To\MyPage.{0CA01306-F614-480E-BEB7-5261E6DC32A4}" -Mode Off
```

`On` checks that the DLL is registered and renames the folder to `Name.{CLSID}`. `Off` strips
only our own CLSID suffix and renames it back. Both modes refuse drive roots, the user profile,
Desktop, Documents, Windows, Program Files, an already-target state, or an existing target path.

You can also drag a folder onto `Activate.cmd` or `Deactivate.cmd`. They call
`Set-PreviewMode.ps1` with the dropped folder.

### Install on another PC (admin)

Build or copy the DLL and `builtin.html` together. `Install.ps1` copies them to
`C:\Program Files\HelloBrowserCpl\` (or `%ProgramFiles%\HelloBrowserCpl\`) and registers the
copied DLL with `regsvr32`. It does not copy the stub `dui70.dll` or `DUser.dll`.

From an elevated prompt in the `HelloBrowserCpl\scripts` folder:

```powershell
.\Install.ps1
# or point at a specific DLL:
.\Install.ps1 -DllPath "C:\Path\To\HelloBrowserCpl.dll"
```

Restart Explorer after installing.

To remove it, switch activated folders back Off first, then from an elevated prompt:

```powershell
.\Uninstall.ps1
```

`Uninstall.ps1` explains which folders should be switched Off, unregisters the DLL in
`C:\Program Files\HelloBrowserCpl\`, and removes that fixed install folder. Restart Explorer
afterwards.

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
while only `v145` is installed locally; this global property overrides them without editing
the submodule. Output:

- `build\Debug-x64\HelloBrowserCpl\HelloBrowserCpl.dll` (or `build\Release-x64\HelloBrowserCpl\HelloBrowserCpl.dll`)
- `builtin.html` and `index.html` are copied next to the DLL after build.
- stub libraries live separately under `build\<Config>-x64\DirectUI\` and `...\DUser\`.

Important build setting: `TreatWChar_tAsBuiltInType=false` (`/Zc:wchar_t-`), so the
`dui70` imports use `unsigned short` (`PEBG`) and match the real system `dui70.dll` exports.
The runtime is static (`MultiThreaded` / `MultiThreadedDebug`).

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
Run `.\tools\New-HelloFolder.ps1` to create an empty
`Hello Browser.{0CA01306-F614-480E-BEB7-5261E6DC32A4}` folder on your Desktop (`-Parent` /
`-Name` to customize); double-click it to open the page, and delete only that folder to
remove it. Use `Set-PreviewMode.ps1` to activate a folder that has your own `index.html`.

## Debug

The DLL logs `IFolderView` -> `IPersistFolder2::GetCurFolder` -> `SHGetPathFromIDListW`
HRESULTs and results with `OutputDebugString`. Attach Visual Studio to `explorer.exe` and set
breakpoints in `DllGetClassObject`, `CElementProvider::SetResourceID`,
`CElementProvider::UpdateFolderPath`, and `CHelloBrowserHost::CreateHWND`. Restart Explorer
before rebuilding, because Explorer holds a lock on `HelloBrowserCpl.dll`.

## Unregister (admin)

```cmd
regsvr32 /u "C:\Users\Lasse\Documents\Projects\DirectUIFolderTest\build\Debug-x64\HelloBrowserCpl\HelloBrowserCpl.dll"
```

Restart Explorer afterwards. This removes the exact keys and values created by
`DllRegisterServer`: the folder and provider CLSIDs under `HKCR\CLSID`, the
`ControlPanel\NameSpace` key, and the named value under `Shell Extensions\Approved`.
