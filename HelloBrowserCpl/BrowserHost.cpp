#include <strsafe.h>
#include <shlwapi.h>

#include "BrowserHost.h"

extern HINSTANCE g_hInst;

DirectUI::IClassInfo* CHelloBrowserHost::s_pClassInfo = nullptr;

static void LogHr(PCWSTR pszWhere, HRESULT hr)
{
	WCHAR buffer[256];
	StringCchPrintfW(buffer, ARRAYSIZE(buffer), L"CHelloBrowserHost: %s: hr=0x%08X", pszWhere, (unsigned int)hr);
	OutputDebugStringW(buffer);
}

static void LogText(PCWSTR pszWhere, PCWSTR pszText)
{
	WCHAR buffer[1024];
	StringCchPrintfW(buffer, ARRAYSIZE(buffer), L"CHelloBrowserHost: %s: %s", pszWhere, pszText ? pszText : L"(null)");
	OutputDebugStringW(buffer);
}

HRESULT WINAPI CHelloBrowserHost::Create(DirectUI::Element* pParent, DWORD* pdwDeferCookie, DirectUI::Element** ppElement)
{
	*ppElement = nullptr;

	CHelloBrowserHost* pHost = DirectUI::HNewAndZero<CHelloBrowserHost>();
	if (!pHost)
	{
		return E_OUTOFMEMORY;
	}

	HRESULT hr = pHost->Initialize(0, 0, pParent, pdwDeferCookie);
	if (SUCCEEDED(hr))
	{
		*ppElement = pHost;
	}
	else
	{
		pHost->Destroy(false);
	}
	return hr;
}

HRESULT CHelloBrowserHost::Register()
{
	return DirectUI::ClassInfo<CHelloBrowserHost, DirectUI::HWNDHost, DirectUI::StandardCreator<CHelloBrowserHost>>::RegisterGlobal(
		g_hInst, DoGetClassName(), nullptr, 0);
}

DirectUI::IClassInfo* CHelloBrowserHost::GetClassInfoPtr()
{
	return s_pClassInfo;
}

void WINAPI CHelloBrowserHost::SetClassInfoPtr(DirectUI::IClassInfo* pClass)
{
	s_pClassInfo = pClass;
}

DirectUI::IClassInfo* CHelloBrowserHost::GetClassInfoW()
{
	return s_pClassInfo;
}

void CHelloBrowserHost::SetFolderPath(PCWSTR pszFolderPath)
{
	std::wstring newPath = pszFolderPath ? pszFolderPath : L"";
	bool changed = (_folderPath != newPath);
	_folderPath = newPath;
	LogText(L"SetFolderPath", _folderPath.c_str());

	if (_browser && changed)
	{
		NavigateToTarget();
	}
}

HRESULT CHelloBrowserHost::NavigateToTarget()
{
	if (!_browser)
	{
		return E_UNEXPECTED;
	}

	std::wstring target;
	if (!_folderPath.empty())
	{
		std::wstring index = _folderPath;
		if (!index.empty() && index.back() != L'\\')
		{
			index += L'\\';
		}
		index += L"index.html";

		DWORD attrs = GetFileAttributesW(index.c_str());
		if (attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_DIRECTORY))
		{
			target = index;
			LogText(L"using folder page", target.c_str());
		}
		else
		{
			LogText(L"folder index.html missing", index.c_str());
		}
	}
	else
	{
		LogText(L"no folder path", L"using built-in page");
	}

	if (target.empty())
	{
		WCHAR szModule[MAX_PATH];
		DWORD cch = GetModuleFileNameW(g_hInst, szModule, ARRAYSIZE(szModule));
		if (cch == 0 || cch >= ARRAYSIZE(szModule))
		{
			LogHr(L"GetModuleFileNameW", HRESULT_FROM_WIN32(GetLastError()));
			return E_FAIL;
		}
		PathRemoveFileSpecW(szModule);
		target = szModule;
		target += L"\\builtin.html";
		LogText(L"using built-in page", target.c_str());
	}

	WCHAR szUrl[4096];
	DWORD cchUrl = ARRAYSIZE(szUrl);
	HRESULT hr = UrlCreateFromPathW(target.c_str(), szUrl, &cchUrl, 0);
	LogHr(L"UrlCreateFromPathW", hr);
	if (FAILED(hr))
	{
		return hr;
	}

	CComBSTR bstrUrl(szUrl);
	hr = _browser->Navigate(bstrUrl, nullptr, nullptr, nullptr, nullptr);
	LogHr(L"IWebBrowser2::Navigate", hr);
	return hr;
}

HWND CHelloBrowserHost::CreateHWND(HWND hwndParent)
{
	LogText(L"CreateHWND", L"start");

	if (!AtlAxWinInit())
	{
		LogHr(L"AtlAxWinInit", HRESULT_FROM_WIN32(GetLastError()));
		return nullptr;
	}

	HWND hwnd = CreateWindowExW(0, _T(ATLAXWIN_CLASS), L"Shell.Explorer.2",
		WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
		0, 0, 0, 0, hwndParent, nullptr, g_hInst, nullptr);
	if (!hwnd)
	{
		LogHr(L"CreateWindowExW(Shell.Explorer.2)", HRESULT_FROM_WIN32(GetLastError()));
		return nullptr;
	}

	CComPtr<IUnknown> punkCtrl;
	HRESULT hr = AtlAxGetControl(hwnd, &punkCtrl);
	if (FAILED(hr) || !punkCtrl)
	{
		LogHr(L"AtlAxGetControl", hr);
		DestroyWindow(hwnd);
		return nullptr;
	}

	hr = punkCtrl->QueryInterface(IID_PPV_ARGS(&_browser));
	if (FAILED(hr) || !_browser)
	{
		LogHr(L"QueryInterface(IWebBrowser2)", hr);
		_browser.Release();
		DestroyWindow(hwnd);
		return nullptr;
	}

	hr = _browser->put_Silent(VARIANT_TRUE);
	if (FAILED(hr))
	{
		LogHr(L"IWebBrowser2::put_Silent", hr);
	}

	_hwndAx = hwnd;
	NavigateToTarget();
	return hwnd;
}

HRESULT CHelloBrowserHost::AddBehavior(DirectUI::IDuiBehavior* pBehavior)
{
	(void)pBehavior;
	return E_NOTIMPL;
}

HRESULT CHelloBrowserHost::RemoveBehavior(DirectUI::IDuiBehavior* pBehavior)
{
	(void)pBehavior;
	return E_NOTIMPL;
}

void CHelloBrowserHost::OnDestroy()
{
	if (_browser)
	{
		_browser->Stop();
		_browser.Release();
	}
	_hwndAx = nullptr;

	DirectUI::HWNDHost::OnDestroy();
}
