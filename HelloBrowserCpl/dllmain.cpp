#include <windows.h>
#include <olectl.h>
#include <shlwapi.h>
#include <atlbase.h>
#include <atlwin.h>
#include <atlhost.h>
#include <exdisp.h>

#include "ClassFactory.h"
#include "Guid.h"
#include "resource.h"

HINSTANCE g_hInst = nullptr;
LONG g_cRefModule = 0;

static const WCHAR c_szFolderGuid[]          = L"{0CA01306-F614-480E-BEB7-5261E6DC32A4}";
static const WCHAR c_szFolderKey[]           = L"CLSID\\{0CA01306-F614-480E-BEB7-5261E6DC32A4}";
static const WCHAR c_szProviderKey[]         = L"CLSID\\{F158AEFF-1848-493D-8DB6-639A3F86E43A}";
static const WCHAR c_szFolderDefaultIcon[]   = L"CLSID\\{0CA01306-F614-480E-BEB7-5261E6DC32A4}\\DefaultIcon";
static const WCHAR c_szFolderInproc[]        = L"CLSID\\{0CA01306-F614-480E-BEB7-5261E6DC32A4}\\InprocServer32";
static const WCHAR c_szFolderShellFolder[]   = L"CLSID\\{0CA01306-F614-480E-BEB7-5261E6DC32A4}\\ShellFolder";
static const WCHAR c_szFolderInstance[]      = L"CLSID\\{0CA01306-F614-480E-BEB7-5261E6DC32A4}\\Instance";
static const WCHAR c_szFolderInitPropBag[]   = L"CLSID\\{0CA01306-F614-480E-BEB7-5261E6DC32A4}\\Instance\\InitPropertyBag";
static const WCHAR c_szProviderInproc[]      = L"CLSID\\{F158AEFF-1848-493D-8DB6-639A3F86E43A}\\InprocServer32";
static const WCHAR c_szNamespaceKey[]        = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\ControlPanel\\NameSpace\\{0CA01306-F614-480E-BEB7-5261E6DC32A4}";
static const WCHAR c_szApprovedKey[]         = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Shell Extensions\\Approved";

class CHelloBrowserModule : public CAtlDllModuleT<CHelloBrowserModule>
{
};

static CHelloBrowserModule _AtlModule;

void DllAddRef()
{
	InterlockedIncrement(&g_cRefModule);
}

void DllRelease()
{
	InterlockedDecrement(&g_cRefModule);
}

BOOL APIENTRY DllMain(HINSTANCE hInstance, DWORD dwReason, void* lpReserved)
{
	if (dwReason == DLL_PROCESS_ATTACH)
	{
		g_hInst = hInstance;
		DisableThreadLibraryCalls(hInstance);
	}
	return _AtlModule.DllMain(dwReason, lpReserved);
}

STDAPI DllGetClassObject(REFCLSID rclsid, REFIID riid, void** ppv)
{
	*ppv = nullptr;
	if (rclsid != CLSID_HelloBrowserProvider)
	{
		return CLASS_E_CLASSNOTAVAILABLE;
	}

	CClassFactory* factory = new CClassFactory(rclsid);
	if (!factory)
	{
		return E_OUTOFMEMORY;
	}

	HRESULT hr = factory->QueryInterface(riid, ppv);
	factory->Release();
	return hr;
}

STDAPI DllCanUnloadNow()
{
	return g_cRefModule ? S_FALSE : S_OK;
}

static HRESULT SetStringValue(HKEY hRoot, PCWSTR pszSubKey, PCWSTR pszValueName, PCWSTR pszData, DWORD dwType = REG_SZ)
{
	HKEY hKey = nullptr;
	LSTATUS ls = RegCreateKeyExW(hRoot, pszSubKey, 0, nullptr, REG_OPTION_NON_VOLATILE,
		KEY_WRITE, nullptr, &hKey, nullptr);
	if (ls != ERROR_SUCCESS)
	{
		return HRESULT_FROM_WIN32(ls);
	}

	ls = RegSetValueExW(hKey, pszValueName, 0, dwType,
		reinterpret_cast<const BYTE*>(pszData),
		static_cast<DWORD>((lstrlenW(pszData) + 1) * sizeof(WCHAR)));
	RegCloseKey(hKey);
	return HRESULT_FROM_WIN32(ls);
}

static HRESULT SetDwordValue(HKEY hRoot, PCWSTR pszSubKey, PCWSTR pszValueName, DWORD dwData)
{
	HKEY hKey = nullptr;
	LSTATUS ls = RegCreateKeyExW(hRoot, pszSubKey, 0, nullptr, REG_OPTION_NON_VOLATILE,
		KEY_WRITE, nullptr, &hKey, nullptr);
	if (ls != ERROR_SUCCESS)
	{
		return HRESULT_FROM_WIN32(ls);
	}

	ls = RegSetValueExW(hKey, pszValueName, 0, REG_DWORD,
		reinterpret_cast<const BYTE*>(&dwData), sizeof(dwData));
	RegCloseKey(hKey);
	return HRESULT_FROM_WIN32(ls);
}

static HRESULT WriteApproved()
{
	HKEY hKey = nullptr;
	LSTATUS ls = RegCreateKeyExW(HKEY_LOCAL_MACHINE, c_szApprovedKey, 0, nullptr,
		REG_OPTION_NON_VOLATILE, KEY_WRITE, nullptr, &hKey, nullptr);
	if (ls != ERROR_SUCCESS)
	{
		return HRESULT_FROM_WIN32(ls);
	}

	ls = RegSetValueExW(hKey, c_szFolderGuid, 0, REG_SZ,
		reinterpret_cast<const BYTE*>(L"Hello Browser"),
		static_cast<DWORD>((lstrlenW(L"Hello Browser") + 1) * sizeof(WCHAR)));
	RegCloseKey(hKey);
	return HRESULT_FROM_WIN32(ls);
}

STDAPI DllUnregisterServer();

STDAPI DllRegisterServer()
{
	WCHAR szModulePath[MAX_PATH];
	DWORD cch = GetModuleFileNameW(g_hInst, szModulePath, ARRAYSIZE(szModulePath));
	if (cch == 0 || cch >= ARRAYSIZE(szModulePath))
	{
		return SELFREG_E_CLASS;
	}

	HRESULT hr = S_OK;

	// Control Panel folder CLSID
	if (SUCCEEDED(hr)) hr = SetStringValue(HKEY_CLASSES_ROOT, c_szFolderKey, nullptr, L"Hello Browser");
	if (SUCCEEDED(hr)) hr = SetStringValue(HKEY_CLASSES_ROOT, c_szFolderKey, L"InfoTip", L"DirectUI hello world");
	if (SUCCEEDED(hr)) hr = SetStringValue(HKEY_CLASSES_ROOT, c_szFolderKey, L"System.ControlPanel.Category", L"1,5");
	if (SUCCEEDED(hr)) hr = SetStringValue(HKEY_CLASSES_ROOT, c_szFolderKey, L"System.ApplicationName", L"Lasse.HelloBrowser");
	if (SUCCEEDED(hr)) hr = SetStringValue(HKEY_CLASSES_ROOT, c_szFolderDefaultIcon, nullptr,
		L"%SystemRoot%\\System32\\imageres.dll,-3", REG_EXPAND_SZ);
	if (SUCCEEDED(hr)) hr = SetStringValue(HKEY_CLASSES_ROOT, c_szFolderInproc, nullptr, szModulePath);
	if (SUCCEEDED(hr)) hr = SetStringValue(HKEY_CLASSES_ROOT, c_szFolderInproc, L"ThreadingModel", L"Apartment");
	if (SUCCEEDED(hr)) hr = SetDwordValue(HKEY_CLASSES_ROOT, c_szFolderShellFolder, L"Attributes", 0xA0000000);
	if (SUCCEEDED(hr)) hr = SetStringValue(HKEY_CLASSES_ROOT, c_szFolderInstance, L"CLSID",
		L"{328B0346-7EAF-4BBE-A479-7CB88A095F5B}");
	if (SUCCEEDED(hr)) hr = SetStringValue(HKEY_CLASSES_ROOT, c_szFolderInitPropBag, L"ResourceDLL", szModulePath);
	if (SUCCEEDED(hr)) hr = SetDwordValue(HKEY_CLASSES_ROOT, c_szFolderInitPropBag, L"ResourceID", IDR_PAGEDEF);

	// Element provider CLSID
	if (SUCCEEDED(hr)) hr = SetStringValue(HKEY_CLASSES_ROOT, c_szProviderInproc, nullptr, szModulePath);
	if (SUCCEEDED(hr)) hr = SetStringValue(HKEY_CLASSES_ROOT, c_szProviderInproc, L"ThreadingModel", L"Apartment");

	// Control Panel namespace and approved shell extension
	if (SUCCEEDED(hr)) hr = SetStringValue(HKEY_LOCAL_MACHINE, c_szNamespaceKey, nullptr, L"Hello Browser");
	if (SUCCEEDED(hr)) hr = WriteApproved();

	if (FAILED(hr))
	{
		DllUnregisterServer();
	}
	return hr;
}

STDAPI DllUnregisterServer()
{
	LSTATUS ls = SHDeleteKeyW(HKEY_CLASSES_ROOT, c_szFolderKey);
	if (ls != ERROR_SUCCESS && ls != ERROR_FILE_NOT_FOUND)
	{
		return HRESULT_FROM_WIN32(ls);
	}

	ls = SHDeleteKeyW(HKEY_CLASSES_ROOT, c_szProviderKey);
	if (ls != ERROR_SUCCESS && ls != ERROR_FILE_NOT_FOUND)
	{
		return HRESULT_FROM_WIN32(ls);
	}

	ls = SHDeleteKeyW(HKEY_LOCAL_MACHINE, c_szNamespaceKey);
	if (ls != ERROR_SUCCESS && ls != ERROR_FILE_NOT_FOUND)
	{
		return HRESULT_FROM_WIN32(ls);
	}

	HKEY hKey = nullptr;
	ls = RegOpenKeyExW(HKEY_LOCAL_MACHINE, c_szApprovedKey, 0, KEY_WRITE, &hKey);
	if (ls == ERROR_SUCCESS)
	{
		ls = RegDeleteValueW(hKey, c_szFolderGuid);
		RegCloseKey(hKey);
	}
	if (ls != ERROR_SUCCESS && ls != ERROR_FILE_NOT_FOUND)
	{
		return HRESULT_FROM_WIN32(ls);
	}

	return S_OK;
}
