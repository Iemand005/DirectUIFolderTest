#include <strsafe.h>
#include <shlwapi.h>

#include "BrowserHost.h"

extern HINSTANCE g_hInst;

DirectUI::IClassInfo* CHelloBrowserHost::s_pClassInfo = nullptr;

static void LogHr(PCWSTR pszWhere, HRESULT hr)
{
	WCHAR buffer[160];
	StringCchPrintfW(buffer, ARRAYSIZE(buffer), L"CHelloBrowserHost: %s failed: 0x%08X", pszWhere, (unsigned int)hr);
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

HWND CHelloBrowserHost::CreateHWND(HWND hwndParent)
{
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

	WCHAR szPath[MAX_PATH];
	DWORD cch = GetModuleFileNameW(g_hInst, szPath, ARRAYSIZE(szPath));
	if (cch == 0 || cch >= ARRAYSIZE(szPath))
	{
		LogHr(L"GetModuleFileNameW", HRESULT_FROM_WIN32(GetLastError()));
	}
	else
	{
		PathRemoveFileSpecW(szPath);
		PathAppendW(szPath, L"index.html");

		WCHAR szUrl[4096];
		DWORD cchUrl = ARRAYSIZE(szUrl);
		hr = UrlCreateFromPathW(szPath, szUrl, &cchUrl, 0);
		if (SUCCEEDED(hr))
		{
			CComBSTR bstrUrl(szUrl);
			hr = _browser->Navigate(bstrUrl, nullptr, nullptr, nullptr, nullptr);
			if (FAILED(hr))
			{
				LogHr(L"IWebBrowser2::Navigate", hr);
			}
		}
		else
		{
			LogHr(L"UrlCreateFromPathW", hr);
		}
	}

	_hwndAx = hwnd;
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
