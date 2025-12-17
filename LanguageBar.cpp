//////////////////////////////////////////////////////////////////////
//
//  THIS CODE AND INFORMATION IS PROVIDED "AS IS" WITHOUT WARRANTY OF
//  ANY KIND, EITHER EXPRESSED OR IMPLIED, INCLUDING BUT NOT LIMITED
//  TO THE IMPLIED WARRANTIES OF MERCHANTABILITY AND/OR FITNESS FOR A
//  PARTICULAR PURPOSE.
//
//  Copyright (C) 2003  Microsoft Corporation.  All rights reserved.
//
//  LanguageBar.cpp
//
//          Language Bar UI code.
//
//////////////////////////////////////////////////////////////////////

#include "Globals.h"
#include "LanguageBar.h"
#include "TextService.h"
#include "Resource.h"
#include <msctf.h>
#include <ctffunc.h>
//#include <msctfpl.h>
#include <initguid.h>

//DEFINE_GUID(GUID_LBI_INPUTMODE,
//    0xc1234567, 0x89ab, 0x4cde, 0x81, 0x23, 0x45, 0x67, 0x89, 0xab, 0xcd, 0xef);
//
// The cookie for the sink to CLangBarItemButton.
//
#define TEXTSERVICE_LANGBARITEMSINK_COOKIE 0x0fab0fab

//
// The ids of the menu item of the language bar button.
//
#define MENUITEM_INDEX_0 0
#define MENUITEM_INDEX_1 1
#define MENUITEM_INDEX_OPENCLOSE 2

//
// The descriptions of the menu item of the language bar button.
//
static WCHAR c_szMenuItemDescription0[] = L"Menu Item Description 0";
static WCHAR c_szMenuItemDescription1[] = L"Menu Item Description 1";
static WCHAR c_szMenuItemDescriptionOpenClose[] = L"Open";

//+---------------------------------------------------------------------------
//
// CLangBarItemButton class
//
//----------------------------------------------------------------------------

enum class LanguageBarItemUI {
    kInputModeButton = 0,
};

struct LanguageBarInfo {
    GUID guidLangBar;
    const wchar_t* description;
    const wchar_t* tooltip;
    DWORD onIconIndex;
    DWORD offIconIndex;
};

static const LanguageBarInfo kLanguageBarInfos[] = {
    { GUID_LBI_INPUTMODE,//IDI_TEXTSERVICE
      L"BiaoYin IME",
      L"开启/关闭输入法",
      IDI_STATUS_CHINESE,
      IDI_STATUS_ENGLISH },
};
//+---------------------------------------------------------------------------
//
// ctor
//
//----------------------------------------------------------------------------

LanguageBar::LanguageBar(REFGUID guidLangBar, LPCWSTR description, LPCWSTR tooltip, DWORD onIconIndex, DWORD offIconIndex)
{
    DWORD bufLen = 0;

    DllAddRef();

    // initialize TF_LANGBARITEMINFO structure.
    _tfLangBarItemInfo.clsidService = c_clsidTextService;															// This LangBarItem belongs to this TextService.
    _tfLangBarItemInfo.guidItem = GUID_LBI_INPUTMODE;															        // GUID of this LangBarItem.
    _tfLangBarItemInfo.dwStyle = (TF_LBI_STYLE_BTN_BUTTON | TF_LBI_STYLE_SHOWNINTRAY);							// This LangBar is a button type.
    _tfLangBarItemInfo.ulSort = 0;	
    StringCchCopy(_tfLangBarItemInfo.szDescription, ARRAYSIZE(_tfLangBarItemInfo.szDescription), description);  // Set the description of this LangBar Item.

    // Initialize the sink pointer to NULL.
    _pLangBarItemSink = nullptr;

    // Initialize ICON index and file name.
    _onIconIndex = onIconIndex;
    _offIconIndex = offIconIndex;

    /*
    // Initialize compartment.
    _pCompartment = nullptr;
    _pCompartmentEventSink = nullptr;
    */

    _status = 0;

    _refCount = 1;

    // Initialize Tooltip
    _pTooltipText = nullptr;
    if (tooltip)
    {
        size_t len = 0;
        if (StringCchLength(tooltip, STRSAFE_MAX_CCH, &len) != S_OK)
        {
            len = 0;
        }
        bufLen = static_cast<DWORD>(len) + 1;
        _pTooltipText = (LPCWSTR) new WCHAR[bufLen];
        if (_pTooltipText)
        {
            StringCchCopy((LPWSTR)_pTooltipText, bufLen, tooltip);
        }
    }

    SetStatus(TF_LBI_STATUS_BTN_TOGGLED, FALSE);
}

//+---------------------------------------------------------------------------
//
// dtor
//
//----------------------------------------------------------------------------

LanguageBar::~LanguageBar()
{
    DllRelease();

    if (_pTooltipText)
    {
        delete[] _pTooltipText;
        _pTooltipText = nullptr;
    }
}

HRESULT LanguageBar::CreateInstance(LanguageBar** ppItem,REFGUID guidLangBar,LPCWSTR description,LPCWSTR tooltip,DWORD onIconIndex,DWORD offIconIndex)
{
    if (!ppItem)
        return E_INVALIDARG;

    *ppItem = nullptr;

    LanguageBar* item = new (std::nothrow)LanguageBar(guidLangBar, description, tooltip, onIconIndex, offIconIndex);
    if (!item)
        return E_OUTOFMEMORY;

    *ppItem = item;
    return S_OK;
}

//+---------------------------------------------------------------------------
//
// QueryInterface
//
//----------------------------------------------------------------------------

STDAPI LanguageBar::QueryInterface(REFIID riid, _Outptr_ void **ppvObj)
{
    if (ppvObj == nullptr)
    {
        return E_INVALIDARG;
    }

    *ppvObj = nullptr;

    if (IsEqualIID(riid, IID_IUnknown) ||
        IsEqualIID(riid, IID_ITfLangBarItem) ||
        IsEqualIID(riid, IID_ITfLangBarItemButton))
    {
        *ppvObj = (ITfLangBarItemButton*)this;
    }
    else if (IsEqualIID(riid, IID_ITfSource))
    {
        *ppvObj = (ITfSource*)this;
    }

    if (*ppvObj)
    {
        AddRef();
        return S_OK;
    }

    return E_NOINTERFACE;
}


//+---------------------------------------------------------------------------
//
// AddRef
//
//----------------------------------------------------------------------------

STDAPI_(ULONG) LanguageBar::AddRef()
{
    return ++_refCount;
}

//+---------------------------------------------------------------------------
//
// Release
//
//----------------------------------------------------------------------------

STDAPI_(ULONG) LanguageBar::Release()
{
    LONG cr = --_refCount;

    assert(_refCount >= 0);

    if (_refCount == 0)
    {
        delete this;
    }

    return cr;
}

//+---------------------------------------------------------------------------
//
// GetInfo
//
//----------------------------------------------------------------------------

STDAPI LanguageBar::GetInfo(_Out_ TF_LANGBARITEMINFO *pInfo)
{
    _tfLangBarItemInfo.dwStyle |= TF_LBI_STYLE_BTN_BUTTON;
    *pInfo = _tfLangBarItemInfo;
    pInfo->guidItem = GUID_LBI_INPUTMODE;
    return S_OK;
}

//+---------------------------------------------------------------------------
//
// GetStatus
//
//----------------------------------------------------------------------------

STDAPI LanguageBar::GetStatus(_Out_ DWORD* pdwStatus)
{
    if (pdwStatus == nullptr)
    {
        E_INVALIDARG;
    }

    *pdwStatus = _status;
    return S_OK;
}

void LanguageBar::SetStatus(DWORD dwStatus, BOOL fSet)
{
    BOOL isChange = FALSE;

    if (fSet)
    {
        if (!(_status & dwStatus))
        {
            _status |= dwStatus;
            isChange = TRUE;
        }
    }
    else
    {
        if (_status & dwStatus)
        {
            _status &= ~dwStatus;
            isChange = TRUE;
        }
    }

    if (isChange && _pLangBarItemSink)
    {
        _pLangBarItemSink->OnUpdate(TF_LBI_STATUS | TF_LBI_ICON);
    }

    return;
}

//+---------------------------------------------------------------------------
//
// Show
//
//----------------------------------------------------------------------------

STDAPI LanguageBar::Show(BOOL fShow)
{
    if (_pLangBarItemSink)
    {
        _pLangBarItemSink->OnUpdate(TF_LBI_STATUS);
    }
    return S_OK;
}

//+---------------------------------------------------------------------------
//
// GetTooltipString
//
//----------------------------------------------------------------------------

STDAPI LanguageBar::GetTooltipString(_Out_ BSTR *pbstrToolTip)
{
    *pbstrToolTip = SysAllocString(LANGBAR_ITEM_DESC);

    return (*pbstrToolTip == NULL) ? E_OUTOFMEMORY : S_OK;
}

//+---------------------------------------------------------------------------
//
// OnClick
//
//----------------------------------------------------------------------------

STDAPI LanguageBar::OnClick(TfLBIClick click, POINT pt, _In_ const RECT *prcArea)
{
    /*
    BOOL isOn = FALSE;
    _pCompartment->_GetCompartmentBOOL(isOn);
    _pCompartment->_SetCompartmentBOOL(isOn ? FALSE : TRUE);
    */
    //DebugLogFile(L"%s\n", L"LanguageBar::OnClick");

    switch (click)
    {
    case TF_LBI_CLK_RIGHT:
        break;
    case TF_LBI_CLK_LEFT:
        ToggleStatus();
        break;
    default:
        break;
    }

    return S_OK;
}

//+---------------------------------------------------------------------------
//
// InitMenu
//
//----------------------------------------------------------------------------

STDAPI LanguageBar::InitMenu(_In_ ITfMenu *pMenu)
{
    /*
    if (pMenu == nullptr)
    {
        return E_INVALIDARG;
    }

#if 0	//  InitMenu? ? ?? ????? ???? ???. ??? ????.
    ImeMenu* pImeMenu = gNavilIME.GetImeMenu();
    for (int i = 0; i < IME_MENUNUM_MAX_NUM; i++)
    {
        if (pImeMenu[i].id == -1) {
            break;
        }

        pMenu->AddMenuItem(pImeMenu[i].id,
            TF_LBMENUF_CHECKED,
            nullptr,
            nullptr,
            pImeMenu[i].text,
            (ULONG)wcslen(pImeMenu[i].text),
            nullptr);
    }
    pMenu->AddMenuItem(1001,
        TF_LBMENUF_CHECKED,
        nullptr,
        nullptr,
        L"adsfef",
        (ULONG)wcslen(L"adsfef"),
        nullptr);
    pMenu->AddMenuItem(1002,
        TF_LBMENUF_CHECKED,
        nullptr,
        nullptr,
        L"adsfefkkk",
        (ULONG)wcslen(L"adsfefkkk"),
        nullptr);

#endif
*/

    return S_OK;
}

//+---------------------------------------------------------------------------
//
// OnMenuSelect
//
//----------------------------------------------------------------------------

STDAPI LanguageBar::OnMenuSelect(UINT wID)
{
    /*
    BOOL fOpen;

    //
    // This is callback when the menu item is selected.
    //
    switch (wID)
    {
        case MENUITEM_INDEX_0:
            break;

        case MENUITEM_INDEX_1:
            break;

        case MENUITEM_INDEX_OPENCLOSE:
            fOpen = _pTextService->_IsKeyboardOpen();
            _pTextService->_SetKeyboardOpen(fOpen ? FALSE : TRUE);
            break;
    }
    */
    return S_OK;
}

//+---------------------------------------------------------------------------
//
// GetIcon
//
//----------------------------------------------------------------------------

STDAPI LanguageBar::GetIcon(_Out_ HICON *phIcon)
{
    /*
    BOOL isOn = FALSE;
    if (!_pCompartment)
    {
        return E_FAIL;
    }
    */
    if (!phIcon)
    {
        return E_FAIL;
    }
    *phIcon = nullptr;

    //_pCompartment->_GetCompartmentBOOL(isOn);

    DWORD status = 0;
    GetStatus(&status);

    // If IME is working on the UAC mode, the size of ICON should be 24 x 24.
    int desiredSize = 24;// 16;
    /*
    if (_isSecureMode) // detect UAC mode
    {
        desiredSize = _isSecureMode ? 24 : 16;
    }
    */

    //if (isOn && !(status & TF_LBI_STATUS_DISABLED))
    if (!(status & TF_LBI_STATUS_BTN_TOGGLED))
    {
        if (g_hInst)
        {
            *phIcon = reinterpret_cast<HICON>(LoadImage(g_hInst, MAKEINTRESOURCE(_onIconIndex), IMAGE_ICON, desiredSize, desiredSize, 0));
            //先 暂时 试着 注销掉 这条 语句 _pTextService->_SetKeyboardOpen(true);
        }
    }
    else
    {
        if (g_hInst)
        {
            *phIcon = reinterpret_cast<HICON>(LoadImage(g_hInst, MAKEINTRESOURCE(_offIconIndex), IMAGE_ICON, desiredSize, desiredSize, 0));
            //先 暂时 试着 注销掉 这条 语句 _pTextService->_IsKeyboardOpen(false);
        }
    }

    return (*phIcon != NULL) ? S_OK : E_FAIL;
}

//+---------------------------------------------------------------------------
//
// GetText
//
//----------------------------------------------------------------------------

STDAPI LanguageBar::GetText(_Out_ BSTR *pbstrText)
{
    *pbstrText = SysAllocString(LANGBAR_ITEM_DESC);

    return (*pbstrText == NULL) ? E_OUTOFMEMORY : S_OK;
}

//+---------------------------------------------------------------------------
//
// AdviseSink
//
//----------------------------------------------------------------------------

STDAPI LanguageBar::AdviseSink(__RPC__in REFIID riid, __RPC__in_opt IUnknown *punk, __RPC__out DWORD *pdwCookie)
{
    //
    // We allow only ITfLangBarItemSink interface.
    //
    if (!IsEqualIID(IID_ITfLangBarItemSink, riid))
        return CONNECT_E_CANNOTCONNECT;

    //
    // We support only one sink once.
    //
    if (_pLangBarItemSink != NULL)
        return CONNECT_E_ADVISELIMIT;

    //
    // Query the ITfLangBarItemSink interface and store it into _pLangBarItemSink.
    //
    if (punk->QueryInterface(IID_ITfLangBarItemSink, (void **)&_pLangBarItemSink) != S_OK)
    {
        _pLangBarItemSink = NULL;
        return E_NOINTERFACE;
    }

    //
    // return our cookie.
    //
    *pdwCookie = TEXTSERVICE_LANGBARITEMSINK_COOKIE;
    return S_OK;
}

//+---------------------------------------------------------------------------
//
// UnadviseSink
//
//----------------------------------------------------------------------------

STDAPI LanguageBar::UnadviseSink(DWORD dwCookie)
{
    // 
    // Check the given cookie.
    // 
    if (dwCookie != TEXTSERVICE_LANGBARITEMSINK_COOKIE)
        return CONNECT_E_NOCONNECTION;

    //
    // If there is nno connected sink, we just fail.
    //
    if (_pLangBarItemSink == NULL)
        return CONNECT_E_NOCONNECTION;

    _pLangBarItemSink->Release();
    _pLangBarItemSink = NULL;

    return S_OK;
}

void LanguageBar::ToggleStatus()
{
    DWORD status = 0;
    GetStatus(&status);

    // 添加这行调试输出
    OutputDebugStringW((status & TF_LBI_STATUS_BTN_TOGGLED) ?
        L"切换到英文图标\n" : L"切换到中文图标\n");

    SetStatus(TF_LBI_STATUS_BTN_TOGGLED, ((status & TF_LBI_STATUS_BTN_TOGGLED) ? FALSE : TRUE));
}

const WCHAR LangbarImeModeDescription[] = L"中文 开/管";
const WCHAR ImeModeDescription[] = L"中/英 输入 (Shift+Space)";

//+---------------------------------------------------------------------------
//
// _InitLanguageBar
//
//----------------------------------------------------------------------------

BOOL CTextService::_InitLanguageBar()
{
    if (_pLangBarItem != nullptr)
        return TRUE;

    _pLangBarItem = new LanguageBar(GUID_LBI_INPUTMODE,LangbarImeModeDescription,ImeModeDescription,IDI_STATUS_CHINESE,IDI_STATUS_ENGLISH);
    if (_pLangBarItem == nullptr)
        return FALSE;

    ITfLangBarItemMgr* mgr = nullptr;
    HRESULT hr = _pThreadMgr->QueryInterface(IID_ITfLangBarItemMgr,
        reinterpret_cast<void**>(&mgr));
    if (SUCCEEDED(hr))
    {
        hr = mgr->AddItem(_pLangBarItem);
        mgr->Release();
    }

    if (FAILED(hr))
    {
        _pLangBarItem->Release();
        _pLangBarItem = nullptr;
    }
    return hr == S_OK;
}
    /*
    ITfLangBarItemMgr* pLangBarItemMgr = nullptr;
    BOOL fRet = FALSE;

    if (_pThreadMgr->QueryInterface(IID_ITfLangBarItemMgr,
        reinterpret_cast<void**>(&pLangBarItemMgr)) != S_OK)
        return FALSE;

    const LanguageBarInfo* info =
        LanguageBar::GetLanguageBarInfo(LanguageBarItemUI::kInputModeButton);
    if (!info)
        goto Exit;

    if (LanguageBar::CreateInstance(this,
        &_pLangBarItem,
        info->guidLangBar,
        info->description,
        info->tooltip,
        info->onIconIndex,
        info->offIconIndex) != S_OK)
        goto Exit;

    if (pLangBarItemMgr->AddItem(_pLangBarItem) != S_OK)
    {
        _pLangBarItem->Release();
        _pLangBarItem = nullptr;
        goto Exit;
    }

    fRet = TRUE;

Exit:
    if (!fRet && _pLangBarItem)
    {
        _pLangBarItem->Release();
        _pLangBarItem = nullptr;
    }

    if (pLangBarItemMgr)
        pLangBarItemMgr->Release();

    return fRet;


    ITfLangBarItemMgr *pLangBarItemMgr;
    BOOL fRet;

    if (_pThreadMgr->QueryInterface(IID_ITfLangBarItemMgr, (void **)&pLangBarItemMgr) != S_OK)
        return FALSE;

    fRet = FALSE;

    if ((_pLangBarItem = new CLangBarItemButton(this)) == NULL)
        goto Exit;

    if (pLangBarItemMgr->AddItem(_pLangBarItem) != S_OK)
    {
        _pLangBarItem->Release();
        _pLangBarItem = NULL;
        goto Exit;
    }

    fRet = TRUE;

Exit:
    pLangBarItemMgr->Release();
    return fRet;
    */


//+---------------------------------------------------------------------------
//
// _UninitLanguageBar
//
//----------------------------------------------------------------------------

void CTextService::_UninitLanguageBar()
{
    if (_pLangBarItem == nullptr)
        return;

    ITfLangBarItemMgr* mgr = nullptr;
    if (_pThreadMgr->QueryInterface(IID_ITfLangBarItemMgr,
        reinterpret_cast<void**>(&mgr)) == S_OK)
    {
        mgr->RemoveItem(_pLangBarItem);
        mgr->Release();
    }

    _pLangBarItem->Release();
    _pLangBarItem = nullptr;
}
