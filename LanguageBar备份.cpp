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
#include "TextService.h"
#include "Resource.h"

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
// CLangBarItemStatus 实现
//----------------------------------------------------------------------------

#define TEXTSERVICE_LANGBARITEMSTATUS_COOKIE 0x0fab0fac

CLangBarItemStatus::CLangBarItemStatus(CTextService* pTextService)
{
    DllAddRef();

    _tfLangBarItemInfo.clsidService = c_clsidTextService;
    _tfLangBarItemInfo.guidItem = c_guidLangBarItemStatus;
    _tfLangBarItemInfo.dwStyle = TF_LBI_STYLE_BTN_BUTTON | TF_LBI_STYLE_SHOWNINTRAY;  // 普通按钮（点击切换）
    _tfLangBarItemInfo.ulSort = 1;  // 排在前面
    StringCchCopy(_tfLangBarItemInfo.szDescription,
        ARRAYSIZE(_tfLangBarItemInfo.szDescription),
        L"输入状态");

    _pLangBarItemSink = NULL;
    _pTextService = pTextService;
    _pTextService->AddRef();
    _cRef = 1;
}

CLangBarItemStatus::~CLangBarItemStatus()
{
    DllRelease();
    _pTextService->Release();
}

STDAPI CLangBarItemStatus::QueryInterface(REFIID riid, void** ppvObj)
{
    if (ppvObj == NULL)
        return E_INVALIDARG;

    *ppvObj = NULL;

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

STDAPI_(ULONG) CLangBarItemStatus::AddRef()
{
    return ++_cRef;
}

STDAPI_(ULONG) CLangBarItemStatus::Release()
{
    LONG cr = --_cRef;
    if (_cRef == 0)
    {
        delete this;
    }
    return cr;
}

STDAPI CLangBarItemStatus::GetInfo(TF_LANGBARITEMINFO* pInfo)
{
    _tfLangBarItemInfo.dwStyle = TF_LBI_STYLE_BTN_BUTTON | TF_LBI_STYLE_SHOWNINTRAY;
    *pInfo = _tfLangBarItemInfo;
    return S_OK;
}

STDAPI CLangBarItemStatus::GetStatus(DWORD* pdwStatus)
{
    *pdwStatus = 0;
    return S_OK;
}

STDAPI CLangBarItemStatus::Show(BOOL fShow) // 
{
    return S_OK; //E_NOTIMPL;
}

STDAPI CLangBarItemStatus::GetTooltipString(BSTR* pbstrToolTip)
{
    if (_pTextService->_IsKeyboardOpen())
        *pbstrToolTip = SysAllocString(L"中文模式 - 点击切换");
    else
        *pbstrToolTip = SysAllocString(L"英文模式 - 点击切换");

    return (*pbstrToolTip == NULL) ? E_OUTOFMEMORY : S_OK;
}

STDAPI CLangBarItemStatus::OnClick(TfLBIClick click, POINT pt, const RECT* prcArea)
{
    // 点击时切换中/英文状态
    BOOL fOpen = _pTextService->_IsKeyboardOpen();
    _pTextService->_SetKeyboardOpen(fOpen ? FALSE : TRUE);
    return S_OK;
}

// ---------------------------------------------------------------------------
//
// CLangBarItemStatus::Update
//
// 告诉系统：我的状态变了，请刷新图标和文字！
//
// ---------------------------------------------------------------------------

void CLangBarItemStatus::Update()
{
    OutputDebugString(L"[IME] Update 函数被调用了！\n");
    // _pLangBarItemSink 是我们在这个类里保存的“信使”
    // 用来跟 TSF 系统通信
    if (_pLangBarItemSink)
    {
        OutputDebugString(L"[IME] Sink 指针有效，正在发送 OnUpdate 信号...\n");
        // TF_LBI_ICON 表示图标变了
        // TF_LBI_TEXT 表示文字变了
        _pLangBarItemSink->OnUpdate(TF_LBI_ICON);// | TF_LBI_TEXT
    }
    else
    {
        // === 重点怀疑对象 ===
        OutputDebugString(L"[IME] ！！！严重警告：_pLangBarItemSink 是 NULL，信号发不出去！\n");
    }
}

STDAPI CLangBarItemStatus::InitMenu(ITfMenu* pMenu)
{
    return S_OK;  // 状态按钮不需要菜单
}

STDAPI CLangBarItemStatus::OnMenuSelect(UINT wID)
{
    return S_OK;
}
/*
STDAPI CLangBarItemStatus::GetIcon(HICON* phIcon)
{
    // 根据状态显示不同图标
    if (_pTextService->_IsKeyboardOpen())
    {
        // 中文模式图标
        *phIcon = (HICON)LoadImage(g_hInst,
            MAKEINTRESOURCE(IDI_STATUS_CHINESE),
            IMAGE_ICON, 16, 16, 0);
    }
    else
    {
        // 英文模式图标
        *phIcon = (HICON)LoadImage(g_hInst,
            MAKEINTRESOURCE(IDI_STATUS_ENGLISH),
            IMAGE_ICON, 16, 16, 0);
    }

    return (*phIcon != NULL) ? S_OK : E_FAIL;
}
*/
STDAPI CLangBarItemStatus::GetText(BSTR* pbstrText)
{
    if (_pTextService->_IsKeyboardOpen())
        *pbstrText = SysAllocString(L"中");
    else
        *pbstrText = SysAllocString(L"英");

    return (*pbstrText == NULL) ? E_OUTOFMEMORY : S_OK;
}

STDAPI CLangBarItemStatus::AdviseSink(REFIID riid, IUnknown* punk, DWORD* pdwCookie)
{
    if (!IsEqualIID(IID_ITfLangBarItemSink, riid))
        return CONNECT_E_CANNOTCONNECT;

    if (_pLangBarItemSink != NULL)
        return CONNECT_E_ADVISELIMIT;

    if (punk->QueryInterface(IID_ITfLangBarItemSink, (void**)&_pLangBarItemSink) != S_OK)
    {
        _pLangBarItemSink = NULL;
        return E_NOINTERFACE;
    }

    *pdwCookie = (DWORD)(UINT_PTR)_pLangBarItemSink; //TEXTSERVICE_LANGBARITEMSTATUS_COOKIE;
    return S_OK;
}

STDAPI CLangBarItemStatus::UnadviseSink(DWORD dwCookie)
{
    if (dwCookie != TEXTSERVICE_LANGBARITEMSTATUS_COOKIE)
        return CONNECT_E_NOCONNECTION;

    if (_pLangBarItemSink == NULL)
        return CONNECT_E_NOCONNECTION;

    _pLangBarItemSink->Release();
    _pLangBarItemSink = NULL;

    return S_OK;
}
//+---------------------------------------------------------------------------
//
// CLangBarItemButton class
//
//----------------------------------------------------------------------------

class CLangBarItemButton : public ITfLangBarItemButton,
                           public ITfSource
{
public:
    CLangBarItemButton(CTextService *pTextService);
    ~CLangBarItemButton();

    // IUnknown
    STDMETHODIMP QueryInterface(REFIID riid, void **ppvObj);
    STDMETHODIMP_(ULONG) AddRef(void);
    STDMETHODIMP_(ULONG) Release(void);

    // ITfLangBarItem
    STDMETHODIMP GetInfo(TF_LANGBARITEMINFO *pInfo);
    STDMETHODIMP GetStatus(DWORD *pdwStatus);
    STDMETHODIMP Show(BOOL fShow);
    STDMETHODIMP GetTooltipString(BSTR *pbstrToolTip);

    // ITfLangBarItemButton
    STDMETHODIMP OnClick(TfLBIClick click, POINT pt, const RECT *prcArea);
    STDMETHODIMP InitMenu(ITfMenu *pMenu);
    STDMETHODIMP OnMenuSelect(UINT wID);
    STDMETHODIMP GetIcon(HICON *phIcon);
    STDMETHODIMP GetText(BSTR *pbstrText);

    // ITfSource
    STDMETHODIMP AdviseSink(REFIID riid, IUnknown *punk, DWORD *pdwCookie);
    STDMETHODIMP UnadviseSink(DWORD dwCookie);

private:
    ITfLangBarItemSink *_pLangBarItemSink;
    TF_LANGBARITEMINFO _tfLangBarItemInfo;

    CTextService *_pTextService;
    LONG _cRef;
};

//+---------------------------------------------------------------------------
//
// ctor
//
//----------------------------------------------------------------------------

CLangBarItemButton::CLangBarItemButton(CTextService *pTextService)
{
    DllAddRef();

    //
    // initialize TF_LANGBARITEMINFO structure.
    //
    _tfLangBarItemInfo.clsidService = c_clsidTextService;    // This LangBarItem belongs to this TextService.
    _tfLangBarItemInfo.guidItem = c_guidLangBarItemButton;   // GUID of this LangBarItem.
    _tfLangBarItemInfo.dwStyle = TF_LBI_STYLE_BTN_MENU;      // This LangBar is a button type with a menu.
    _tfLangBarItemInfo.ulSort = 0;                           // The position of this LangBar Item is not specified.
    StringCchCopy(_tfLangBarItemInfo.szDescription, ARRAYSIZE(_tfLangBarItemInfo.szDescription), LANGBAR_ITEM_DESC);                        // Set the description of this LangBar Item.

    // Initialize the sink pointer to NULL.
    _pLangBarItemSink = NULL;

    _pTextService = pTextService;
    _pTextService->AddRef();

    _cRef = 1;
}

//+---------------------------------------------------------------------------
//
// dtor
//
//----------------------------------------------------------------------------

CLangBarItemButton::~CLangBarItemButton()
{
    DllRelease();
    _pTextService->Release();
}

//+---------------------------------------------------------------------------
//
// QueryInterface
//
//----------------------------------------------------------------------------

STDAPI CLangBarItemButton::QueryInterface(REFIID riid, void **ppvObj)
{
    if (ppvObj == NULL)
        return E_INVALIDARG;

    *ppvObj = NULL;

    if (IsEqualIID(riid, IID_IUnknown) ||
        IsEqualIID(riid, IID_ITfLangBarItem) ||
        IsEqualIID(riid, IID_ITfLangBarItemButton))
    {
        *ppvObj = (ITfLangBarItemButton *)this;
    }
    else if (IsEqualIID(riid, IID_ITfSource))
    {
        *ppvObj = (ITfSource *)this;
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

STDAPI_(ULONG) CLangBarItemButton::AddRef()
{
    return ++_cRef;
}

//+---------------------------------------------------------------------------
//
// Release
//
//----------------------------------------------------------------------------

STDAPI_(ULONG) CLangBarItemButton::Release()
{
    LONG cr = --_cRef;

    assert(_cRef >= 0);

    if (_cRef == 0)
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

STDAPI CLangBarItemButton::GetInfo(TF_LANGBARITEMINFO *pInfo)
{
    *pInfo = _tfLangBarItemInfo;
    return S_OK;
}

//+---------------------------------------------------------------------------
//
// GetStatus
//
//----------------------------------------------------------------------------

STDAPI CLangBarItemButton::GetStatus(DWORD *pdwStatus)
{
    *pdwStatus = 0;
    return S_OK;
}

//+---------------------------------------------------------------------------
//
// Show
//
//----------------------------------------------------------------------------

STDAPI CLangBarItemButton::Show(BOOL fShow)
{
    return S_OK; //E_NOTIMPL;
}

//+---------------------------------------------------------------------------
//
// GetTooltipString
//
//----------------------------------------------------------------------------

STDAPI CLangBarItemButton::GetTooltipString(BSTR *pbstrToolTip)
{
    *pbstrToolTip = SysAllocString(LANGBAR_ITEM_DESC);

    return (*pbstrToolTip == NULL) ? E_OUTOFMEMORY : S_OK;
}

//+---------------------------------------------------------------------------
//
// OnClick
//
//----------------------------------------------------------------------------

STDAPI CLangBarItemButton::OnClick(TfLBIClick click, POINT pt, const RECT *prcArea)
{
    return S_OK;
}

//+---------------------------------------------------------------------------
//
// InitMenu
//
//----------------------------------------------------------------------------

STDAPI CLangBarItemButton::InitMenu(ITfMenu *pMenu)
{
    // 
    // Add the fisrt menu item.
    // 
    pMenu->AddMenuItem(MENUITEM_INDEX_0,
                       0, 
                       NULL, 
                       NULL, 
                       c_szMenuItemDescription0, 
                       (ULONG)wcslen(c_szMenuItemDescription0), 
                       NULL);

    // 
    // Add the second menu item.
    // 
    pMenu->AddMenuItem(MENUITEM_INDEX_1,
                       0, 
                       NULL, 
                       NULL, 
                       c_szMenuItemDescription1, 
                       (ULONG)wcslen(c_szMenuItemDescription1), 
                       NULL);

    // 
    // Add the keyboard open close item.
    // 
    DWORD dwFlags = 0;
    if (_pTextService->_IsKeyboardDisabled())
        dwFlags |= TF_LBMENUF_GRAYED;
    else if (_pTextService->_IsKeyboardOpen())
        dwFlags |= TF_LBMENUF_CHECKED;

    pMenu->AddMenuItem(MENUITEM_INDEX_OPENCLOSE,
                       dwFlags, 
                       NULL, 
                       NULL, 
                       c_szMenuItemDescriptionOpenClose, 
                       (ULONG)wcslen(c_szMenuItemDescriptionOpenClose), 
                       NULL);

    return S_OK;
}

STDAPI CLangBarItemButton::GetIcon(HICON* phIcon)
{
    OutputDebugString(L"[IME] CLangBarItemButton::GetIcon 被调用\n");

    *phIcon = (HICON)LoadImage(g_hInst,
        MAKEINTRESOURCE(IDI_TEXTSERVICE),
        IMAGE_ICON, 16, 16, 0);

    return (*phIcon != NULL) ? S_OK : E_FAIL;
}
//+---------------------------------------------------------------------------
//
// OnMenuSelect
//
//----------------------------------------------------------------------------

STDAPI CLangBarItemButton::OnMenuSelect(UINT wID)
{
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

    return S_OK;
}

//+---------------------------------------------------------------------------
//
// GetIcon
//
//----------------------------------------------------------------------------
/*
STDAPI CLangBarItemButton::GetIcon(HICON *phIcon)
{
    //OutputDebugString(L"[IME] CLangBarItemStatus::GetIcon 被调用\n");
    *phIcon = (HICON)LoadImage(g_hInst, MAKEINTRESOURCE(IDI_TEXTSERVICE), IMAGE_ICON, 16, 16, 0);
 
    return (*phIcon != NULL) ? S_OK : E_FAIL;
}

STDAPI CLangBarItemStatus::GetIcon(HICON* phIcon)
{
    OutputDebugString(L"[IME] CLangBarItemStatus::GetIcon 被调用\n");

    if (phIcon == NULL)
        return E_INVALIDARG;

    *phIcon = NULL;

    UINT iconId = _pTextService->_IsKeyboardOpen()? IDI_STATUS_CHINESE : IDI_STATUS_ENGLISH;

    WCHAR buf[200];
    swprintf_s(buf, L"[IME] 尝试加载图标 ID=%d, g_hInst=%p\n", iconId, g_hInst);
    OutputDebugString(buf);

    // 尝试方法1：指定24x24
    *phIcon = (HICON)LoadImage(
        g_hInst,
        MAKEINTRESOURCE(iconId),
        IMAGE_ICON,
        24, 24,
        0
    );

    if (*phIcon == NULL)
    {
        DWORD err = GetLastError();
        swprintf_s(buf, L"[IME] 24x24加载失败, Error=%d, 尝试系统尺寸\n", err);
        OutputDebugString(buf);

        // 尝试方法2：系统尺寸
        *phIcon = (HICON)LoadImage(
            g_hInst,
            MAKEINTRESOURCE(iconId),
            IMAGE_ICON,
            GetSystemMetrics(SM_CXSMICON),
            GetSystemMetrics(SM_CYSMICON),
            0
        );
    }

    if (*phIcon == NULL)
    {
        DWORD err = GetLastError();
        swprintf_s(buf, L"[IME] 系统尺寸也失败, Error=%d, 尝试LoadIcon\n", err);
        OutputDebugString(buf);

        // 尝试方法3：LoadIcon
        *phIcon = LoadIcon(g_hInst, MAKEINTRESOURCE(iconId));
    }

    if (*phIcon == NULL)
    {
        OutputDebugString(L"[IME] 所有方法都失败！\n");
        return E_FAIL;
    }

    swprintf_s(buf, L"[IME] 图标加载成功！phIcon=%p\n", *phIcon);
    OutputDebugString(buf);

    return S_OK;
}
*/
STDAPI CLangBarItemStatus::GetIcon(HICON* phIcon)
{
    // 1. 基本检查
    if (phIcon == NULL) return E_INVALIDARG;
    *phIcon = NULL;

    // 2. 决定要用哪个 ID
    // 如果您想换回原来的图标，就改这里
    // UINT iconId = IDI_TEXTSERVICE;  // <--- 换回原来的 ID 试试
    UINT iconId = _pTextService->_IsKeyboardOpen() ? IDI_STATUS_CHINESE : IDI_STATUS_ENGLISH;

    // 3. 打印日志：我们要开始加载了
    WCHAR buf[128];
    swprintf_s(buf, L"[IME] GetIcon: 正在尝试加载 ID=%d\n", iconId);
    OutputDebugString(buf);

    // 4. === 第一招：尝试加载 16x16 (任务栏标准小图标) ===
    *phIcon = (HICON)LoadImage(g_hInst, MAKEINTRESOURCE(iconId), IMAGE_ICON, 16, 16, 0);

    // 5. === 第二招：如果第一招失败，尝试系统默认尺寸 ===
    if (*phIcon == NULL)
    {
        OutputDebugString(L"[IME] 警告：16x16 加载失败，尝试系统默认尺寸...\n");
        *phIcon = (HICON)LoadImage(g_hInst, MAKEINTRESOURCE(iconId), IMAGE_ICON, 0, 0, LR_DEFAULTSIZE);
    }

    // 6. === 第三招：如果还失败，用最古老的 LoadIcon ===
    if (*phIcon == NULL)
    {
        OutputDebugString(L"[IME] 警告：默认尺寸也失败，尝试 LoadIcon...\n");
        *phIcon = LoadIcon(g_hInst, MAKEINTRESOURCE(iconId));
    }

    // 7. === 最终审判 ===
    if (*phIcon != NULL)
    {
        OutputDebugString(L"[IME] 成功：图标加载成功！\n");
        return S_OK;
    }
    else
    {
        // 如果这里打印出来了，说明您的资源文件 IDI_TEXTSERVICE 有大问题！
        // 比如 ID 写错了，或者 ICO 文件损坏了
        DWORD err = GetLastError();
        swprintf_s(buf, L"[IME] 严重错误：所有加载尝试都失败了！错误代码=%d\n", err);
        OutputDebugString(buf);
        return E_FAIL;
    }
}
//+---------------------------------------------------------------------------
//
// GetText
//
//----------------------------------------------------------------------------

STDAPI CLangBarItemButton::GetText(BSTR *pbstrText)
{
    *pbstrText = SysAllocString(LANGBAR_ITEM_DESC);

    return (*pbstrText == NULL) ? E_OUTOFMEMORY : S_OK;
}

//+---------------------------------------------------------------------------
//
// AdviseSink
//
//----------------------------------------------------------------------------

STDAPI CLangBarItemButton::AdviseSink(REFIID riid, IUnknown *punk, DWORD *pdwCookie)
{
    OutputDebugString(L"[IME] AdviseSink 被系统调用了！连接成功！\n");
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
    *pdwCookie = (DWORD)(UINT_PTR)_pLangBarItemSink;
    //*pdwCookie = TEXTSERVICE_LANGBARITEMSINK_COOKIE;
    return S_OK;
}

//+---------------------------------------------------------------------------
//
// UnadviseSink
//
//----------------------------------------------------------------------------

STDAPI CLangBarItemButton::UnadviseSink(DWORD dwCookie)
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

//+---------------------------------------------------------------------------
//
// _InitLanguageBar
//
//----------------------------------------------------------------------------
/*
BOOL CTextService::_InitLanguageBar()
{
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
}

//+---------------------------------------------------------------------------
//
// _UninitLanguageBar
//
//----------------------------------------------------------------------------

void CTextService::_UninitLanguageBar()
{
    ITfLangBarItemMgr *pLangBarItemMgr;

    if (_pLangBarItem == NULL)
        return;

    if (_pThreadMgr->QueryInterface(IID_ITfLangBarItemMgr, (void **)&pLangBarItemMgr) == S_OK)
    {
        pLangBarItemMgr->RemoveItem(_pLangBarItem);
        pLangBarItemMgr->Release();
    }

    _pLangBarItem->Release();
    _pLangBarItem = NULL;
}
*/
BOOL CTextService::_InitLanguageBar()
{
    ITfLangBarItemMgr* pLangBarItemMgr;
    BOOL fRet = FALSE;
    OutputDebugString(L"[IME] _InitLanguageBar 开始\n");

    if (_pThreadMgr->QueryInterface(IID_ITfLangBarItemMgr, (void**)&pLangBarItemMgr) != S_OK)
    {
        OutputDebugString(L"[IME] 获取 LangBarItemMgr 失败\n");

        return FALSE;
    }
    // 创建菜单按钮
    if ((_pLangBarItem = new CLangBarItemButton(this)) == NULL)
    {
        OutputDebugString(L"[IME] new CLangBarItemButton 失败\n");
        goto Exit;
    }
    if (pLangBarItemMgr->AddItem(_pLangBarItem) != S_OK)
    {
        OutputDebugString(L"[IME] AddItem(LangBarItem) 失败\n");
        _pLangBarItem->Release();
        _pLangBarItem = NULL;
        goto Exit;
    }

    // 创建状态按钮
    if ((_pLangBarItemStatus = new CLangBarItemStatus(this)) == NULL)
    {
        OutputDebugString(L"[IME] new CLangBarItemStatus 失败\n");
        goto Exit;
    }
    if (pLangBarItemMgr->AddItem(_pLangBarItemStatus) != S_OK)
    {
        OutputDebugString(L"[IME] AddItem(LangBarItemStatus) 失败\n");
        _pLangBarItemStatus->Release();
        _pLangBarItemStatus = NULL;
        goto Exit;
    }

    fRet = TRUE;

Exit:
    pLangBarItemMgr->Release();
    return fRet;
}

void CTextService::_UninitLanguageBar()
{
    ITfLangBarItemMgr* pLangBarItemMgr;

    if (_pThreadMgr->QueryInterface(IID_ITfLangBarItemMgr, (void**)&pLangBarItemMgr) == S_OK)
    {
        if (_pLangBarItem != NULL)
            pLangBarItemMgr->RemoveItem(_pLangBarItem);

        if (_pLangBarItemStatus != NULL)
            pLangBarItemMgr->RemoveItem(_pLangBarItemStatus);

        pLangBarItemMgr->Release();
    }

    if (_pLangBarItem != NULL)
    {
        _pLangBarItem->Release();
        _pLangBarItem = NULL;
    }

    if (_pLangBarItemStatus != NULL)
    {
        _pLangBarItemStatus->Release();
        _pLangBarItemStatus = NULL;
    }
}