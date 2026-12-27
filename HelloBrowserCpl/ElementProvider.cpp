#include <strsafe.h>
#include <servprov.h>
#include <shlguid.h>
#include <shobjidl.h>

#include "ElementProvider.h"
#include "BrowserHost.h"
#include "Guid.h"

extern HINSTANCE g_hInst;
void DllAddRef();
void DllRelease();

static void LogProviderHr(PCWSTR pszWhere, HRESULT hr)
{
	WCHAR buffer[256];
	StringCchPrintfW(buffer, ARRAYSIZE(buffer), L"CElementProvider: %s: hr=0x%08X", pszWhere, (unsigned int)hr);
	OutputDebugStringW(buffer);
}

static void LogProviderText(PCWSTR pszWhere, PCWSTR pszText)
{
	WCHAR buffer[1024];
	StringCchPrintfW(buffer, ARRAYSIZE(buffer), L"CElementProvider: %s: %s", pszWhere, pszText ? pszText : L"(null)");
	OutputDebugStringW(buffer);
}

static HRESULT GetFolderViewFromSite(IUnknown* site, IFolderView** ppfv)
{
	if (!site || !ppfv)
	{
		return E_INVALIDARG;
	}
	*ppfv = nullptr;

	HRESULT hr = site->QueryInterface(IID_PPV_ARGS(ppfv));
	LogProviderHr(L"site->QueryInterface(IFolderView)", hr);
	if (SUCCEEDED(hr) && *ppfv)
	{
		return S_OK;
	}

	CComPtr<IServiceProvider> sp;
	hr = site->QueryInterface(IID_PPV_ARGS(&sp));
	LogProviderHr(L"site->QueryInterface(IServiceProvider)", hr);
	if (SUCCEEDED(hr) && sp)
	{
		CComPtr<IShellBrowser> sb;
		hr = sp->QueryService(SID_STopLevelBrowser, IID_PPV_ARGS(&sb));
		LogProviderHr(L"site QueryService(SID_STopLevelBrowser, IShellBrowser)", hr);
		if (SUCCEEDED(hr) && sb)
		{
			CComPtr<IShellView> sv;
			hr = sb->QueryActiveShellView(&sv);
			LogProviderHr(L"IShellBrowser::QueryActiveShellView", hr);
			if (SUCCEEDED(hr) && sv)
			{
				hr = sv->QueryInterface(IID_PPV_ARGS(ppfv));
				LogProviderHr(L"IShellView->QueryInterface(IFolderView)", hr);
				if (SUCCEEDED(hr) && *ppfv)
				{
					return S_OK;
				}
			}
		}

		hr = sp->QueryService(SID_STopLevelBrowser, IID_PPV_ARGS(ppfv));
		LogProviderHr(L"site QueryService(SID_STopLevelBrowser, IFolderView)", hr);
		if (SUCCEEDED(hr) && *ppfv)
		{
			return S_OK;
		}
	}

	CComPtr<IShellBrowser> sbDirect;
	hr = site->QueryInterface(IID_PPV_ARGS(&sbDirect));
	LogProviderHr(L"site->QueryInterface(IShellBrowser)", hr);
	if (SUCCEEDED(hr) && sbDirect)
	{
		CComPtr<IShellView> sv;
		hr = sbDirect->QueryActiveShellView(&sv);
		LogProviderHr(L"direct IShellBrowser::QueryActiveShellView", hr);
		if (SUCCEEDED(hr) && sv)
		{
			hr = sv->QueryInterface(IID_PPV_ARGS(ppfv));
			LogProviderHr(L"direct IShellView->QueryInterface(IFolderView)", hr);
			if (SUCCEEDED(hr) && *ppfv)
			{
				return S_OK;
			}
		}
	}

	CComPtr<IShellView> svDirect;
	hr = site->QueryInterface(IID_PPV_ARGS(&svDirect));
	LogProviderHr(L"site->QueryInterface(IShellView)", hr);
	if (SUCCEEDED(hr) && svDirect)
	{
		hr = svDirect->QueryInterface(IID_PPV_ARGS(ppfv));
		LogProviderHr(L"direct IShellView->QueryInterface(IFolderView)", hr);
		if (SUCCEEDED(hr) && *ppfv)
		{
			return S_OK;
		}
	}

	return E_FAIL;
}

static HRESULT GetFolderPathFromSite(IUnknown* site, LPWSTR pszPath, DWORD cchPath)
{
	if (!pszPath || cchPath == 0)
	{
		return E_INVALIDARG;
	}
	pszPath[0] = 0;

	if (!site)
	{
		LogProviderHr(L"site is null", E_FAIL);
		return E_FAIL;
	}

	CComPtr<IFolderView> pfv;
	HRESULT hr = GetFolderViewFromSite(site, &pfv);
	if (FAILED(hr) || !pfv)
	{
		LogProviderHr(L"no IFolderView from site", FAILED(hr) ? hr : E_FAIL);
		return FAILED(hr) ? hr : E_FAIL;
	}

	CComPtr<IPersistFolder2> pf2;
	hr = pfv->GetFolder(IID_PPV_ARGS(&pf2));
	LogProviderHr(L"IFolderView::GetFolder(IPersistFolder2)", hr);
	if (FAILED(hr) || !pf2)
	{
		return FAILED(hr) ? hr : E_FAIL;
	}

	PIDLIST_ABSOLUTE pidl = nullptr;
	hr = pf2->GetCurFolder(&pidl);
	LogProviderHr(L"IPersistFolder2::GetCurFolder", hr);
	if (FAILED(hr) || !pidl)
	{
		return FAILED(hr) ? hr : E_FAIL;
	}

	BOOL ok = SHGetPathFromIDListW(pidl, pszPath);
	DWORD lastError = ok ? 0 : GetLastError();
	CoTaskMemFree(pidl);
	if (!ok || !pszPath[0])
	{
		HRESULT hrPath = ok ? E_FAIL : HRESULT_FROM_WIN32(lastError);
		LogProviderHr(L"SHGetPathFromIDListW", hrPath);
		return hrPath;
	}

	LogProviderText(L"folder path", pszPath);
	return S_OK;
}

CElementProvider::CElementProvider() : _site(nullptr), _processInit(false), _threadInit(false)
{
	HRESULT hr = DirectUI::InitProcessPriv(14, g_hInst, true, true, true);
	if (FAILED(hr))
	{
		WCHAR buffer[96];
		StringCchPrintfW(buffer, ARRAYSIZE(buffer), L"CElementProvider: InitProcessPriv failed: 0x%08X", (unsigned int)hr);
		OutputDebugStringW(buffer);
	}
	else
	{
		_processInit = true;

		hr = CHelloBrowserHost::Register();
		if (FAILED(hr))
		{
			WCHAR buffer[96];
			StringCchPrintfW(buffer, ARRAYSIZE(buffer), L"CElementProvider: CHelloBrowserHost::Register failed: 0x%08X", (unsigned int)hr);
			OutputDebugStringW(buffer);
		}
	}

	hr = DirectUI::InitThread(2);
	if (FAILED(hr))
	{
		WCHAR buffer[96];
		StringCchPrintfW(buffer, ARRAYSIZE(buffer), L"CElementProvider: InitThread failed: 0x%08X", (unsigned int)hr);
		OutputDebugStringW(buffer);
	}
	else
	{
		_threadInit = true;
	}

	DllAddRef();
}

CElementProvider::~CElementProvider()
{
	IUnknown_Set(&_site, nullptr);

	if (_threadInit)
	{
		DirectUI::UnInitThread();
	}
	if (_processInit)
	{
		DirectUI::UnInitProcessPriv(g_hInst);
	}

	DllRelease();
}

HRESULT CElementProvider::QueryInterface(REFIID riid, void** ppv)
{
	static const QITAB qit[] = {
		QITABENT(CElementProvider, IDUIElementProviderInit),
		QITABENT(CElementProvider, IFrameNotificationClient),
		QITABENT(CElementProvider, IFrameShellViewClient),
		QITABENT(CElementProvider, IObjectWithSite),
		{ 0 },
	};

	HRESULT hr = QISearch(this, qit, riid, ppv);
	if (FAILED(hr))
	{
		hr = DirectUI::XProvider::QueryInterface(riid, ppv);
	}
	return hr;
}

ULONG CElementProvider::AddRef()
{
	return DirectUI::XProvider::AddRef();
}

ULONG CElementProvider::Release()
{
	ULONG old = _cRef--;
	if (old == 1)
	{
		delete this;
	}
	return old - 1;
}

STDMETHODIMP CElementProvider::CreateDUI(DirectUI::IXElementCP* pcp, HWND* phwnd)
{
	HRESULT hr = DirectUI::XProvider::CreateDUI(pcp, phwnd);
	if (FAILED(hr))
	{
		WCHAR buffer[96];
		StringCchPrintfW(buffer, ARRAYSIZE(buffer), L"CElementProvider::CreateDUI failed: 0x%08X", (unsigned int)hr);
		MessageBoxW(nullptr, buffer, L"HelloBrowserCpl", MB_ICONERROR);
	}
	return hr;
}

#pragma warning(push)
#pragma warning(disable : 4312)
HRESULT STDMETHODCALLTYPE CElementProvider::SetResourceID(UINT id)
{
	DirectUI::XResourceProvider* prov = nullptr;
	HRESULT hr = DirectUI::XResourceProvider::Create(g_hInst, MAKEINTRESOURCEW(id), L"main", nullptr, &prov);
	if (SUCCEEDED(hr))
	{
		hr = DirectUI::XProvider::Initialize(nullptr, prov);
	}
	return hr;
}
#pragma warning(pop)

HRESULT STDMETHODCALLTYPE CElementProvider::OptionallyTakeInitialFocus(BOOL* result)
{
	*result = FALSE;
	return S_OK;
}

static CHelloBrowserHost* FindHostInTree(DirectUI::Element* pe)
{
	if (!pe)
	{
		return nullptr;
	}
	if (pe->GetClassInfoW() && pe->GetClassInfoW() == CHelloBrowserHost::GetClassInfoPtr())
	{
		return static_cast<CHelloBrowserHost*>(pe);
	}

	DirectUI::Value* pvChildren = nullptr;
	DirectUI::ElementList* children = pe->GetChildren(&pvChildren);
	CHelloBrowserHost* found = nullptr;
	if (children)
	{
		for (UINT i = 0; i < children->GetSize(); ++i)
		{
			found = FindHostInTree(children->GetItem(i));
			if (found)
			{
				break;
			}
		}
	}
	if (pvChildren)
	{
		pvChildren->Release();
	}
	return found;
}

CHelloBrowserHost* CElementProvider::FindBrowserHost()
{
	DirectUI::Element* root = GetRoot();
	if (!root && _peRoot)
	{
		root = _peRoot->GetXBabyElement();
	}
	if (!root)
	{
		LogProviderText(L"FindBrowserHost", L"no root element");
		return nullptr;
	}

	CHelloBrowserHost* pHost = FindHostInTree(root);
	if (!pHost)
	{
		LogProviderText(L"FindBrowserHost", L"HelloBrowserHost element not found");
	}
	return pHost;
}

void CElementProvider::UpdateFolderPath()
{
	WCHAR szPath[MAX_PATH];
	HRESULT hr = GetFolderPathFromSite(_site, szPath, ARRAYSIZE(szPath));
	if (FAILED(hr))
	{
		LogProviderText(L"UpdateFolderPath", L"no usable folder path");
		return;
	}

	CHelloBrowserHost* pHost = FindBrowserHost();
	if (!pHost)
	{
		LogProviderText(L"UpdateFolderPath", L"browser host not found");
		return;
	}
	pHost->SetFolderPath(szPath);
}

HRESULT STDMETHODCALLTYPE CElementProvider::LayoutInitialized()
{
	UpdateFolderPath();
	return S_OK;
}

HRESULT STDMETHODCALLTYPE CElementProvider::Notify(WORD* param)
{
	return S_OK;
}

HRESULT STDMETHODCALLTYPE CElementProvider::OnNavigateAway()
{
	SetHandleEnterKey(false);
	_pprovCP = nullptr;
	_peRoot = nullptr;
	_pe = nullptr;
	return S_OK;
}

HRESULT STDMETHODCALLTYPE CElementProvider::OnInnerElementDestroyed()
{
	_pprovCP = nullptr;
	_peRoot = nullptr;
	_pe = nullptr;
	return S_OK;
}

HRESULT STDMETHODCALLTYPE CElementProvider::OnSelectedItemChanged()
{
	return S_OK;
}

HRESULT STDMETHODCALLTYPE CElementProvider::OnSelectionChanged()
{
	return S_OK;
}

HRESULT STDMETHODCALLTYPE CElementProvider::OnContentsChanged()
{
	return S_OK;
}

HRESULT STDMETHODCALLTYPE CElementProvider::OnFolderChanged()
{
	UpdateFolderPath();
	return S_OK;
}

HRESULT STDMETHODCALLTYPE CElementProvider::SetSite(IUnknown* pUnkSite)
{
	IUnknown_Set(&_site, pUnkSite);
	if (_site)
	{
		UpdateFolderPath();
	}
	return S_OK;
}

HRESULT STDMETHODCALLTYPE CElementProvider::GetSite(REFIID riid, void** ppvSite)
{
	if (!_site)
	{
		return E_FAIL;
	}
	return _site->QueryInterface(riid, ppvSite);
}
