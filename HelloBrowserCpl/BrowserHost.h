#pragma once

#include <windows.h>
#include <atlbase.h>
#include <atlwin.h>
#include <atlhost.h>
#include <exdisp.h>

#include <string>

#include "..\DirectUI\DirectUI\DirectUI.h"

class CHelloBrowserHost : public DirectUI::HWNDHost
{
public:
	static HRESULT WINAPI Create(DirectUI::Element* pParent, DWORD* pdwDeferCookie, DirectUI::Element** ppElement);

	static HRESULT Register();
	void SetFolderPath(PCWSTR pszFolderPath);
	static DirectUI::IClassInfo* GetClassInfoPtr();
	static void WINAPI SetClassInfoPtr(DirectUI::IClassInfo* pClass);
	static const WCHAR* DoGetClassName() { return L"HelloBrowserHost"; }

	DirectUI::IClassInfo* GetClassInfoW() override;
	void OnDestroy() override;
	// The submodule headers declare IDuiBehavior inside DirectUI, while the real
	// dui70.dll exports Element::AddBehavior/RemoveBehavior with a global
	// IDuiBehavior. Override both so our vtable does not import the mismatched
	// decorated names. This host never uses behaviors.
	HRESULT AddBehavior(DirectUI::IDuiBehavior* pBehavior) override;
	HRESULT RemoveBehavior(DirectUI::IDuiBehavior* pBehavior) override;

protected:
	HWND CreateHWND(HWND hwndParent) override;
	HRESULT NavigateToTarget();

private:
	static DirectUI::IClassInfo* s_pClassInfo;

	CComPtr<IWebBrowser2> _browser;
	HWND _hwndAx = nullptr;
	std::wstring _folderPath;
};
