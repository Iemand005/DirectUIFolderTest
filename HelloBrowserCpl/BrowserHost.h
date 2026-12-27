#pragma once

#include <windows.h>
#include <atlbase.h>
#include <atlwin.h>
#include <atlhost.h>
#include <exdisp.h>

#include "..\DirectUI\DirectUI\DirectUI.h"

class CHelloBrowserHost : public DirectUI::HWNDHost
{
public:
	static HRESULT WINAPI Create(DirectUI::Element* pParent, DWORD* pdwDeferCookie, DirectUI::Element** ppElement);

	static HRESULT Register();
	static DirectUI::IClassInfo* GetClassInfoPtr();
	static void WINAPI SetClassInfoPtr(DirectUI::IClassInfo* pClass);
	static const WCHAR* DoGetClassName() { return L"HelloBrowserHost"; }

	DirectUI::IClassInfo* GetClassInfoW() override;
	void OnDestroy() override;

protected:
	HWND CreateHWND(HWND hwndParent) override;

private:
	CComPtr<IWebBrowser2> _browser;
	HWND _hwndAx = nullptr;
};
