//////////////////////////////////////////////////////////////////////
//
//  THIS CODE AND INFORMATION IS PROVIDED "AS IS" WITHOUT WARRANTY OF
//  ANY KIND, EITHER EXPRESSED OR IMPLIED, INCLUDING BUT NOT LIMITED
//  TO THE IMPLIED WARRANTIES OF MERCHANTABILITY AND/OR FITNESS FOR A
//  PARTICULAR PURPOSE.
//
//  Copyright (C) 2003  Microsoft Corporation.  All rights reserved.
//
//  TextService.cpp
//
//          IUnknown, ITfTextInputProcessor implementation.
//
//////////////////////////////////////////////////////////////////////

#include "globals.h"
#include "TextService.h"

//+---------------------------------------------------------------------------
//
// CreateInstance
//
//----------------------------------------------------------------------------

/* static */
HRESULT CTextService::CreateInstance(IUnknown *pUnkOuter, REFIID riid, void **ppvObj)
{
    CTextService *pCase;
    HRESULT hr;

    if (ppvObj == NULL)
        return E_INVALIDARG;

    *ppvObj = NULL;

    if (NULL != pUnkOuter)
        return CLASS_E_NOAGGREGATION;

    if ((pCase = new CTextService) == NULL)
        return E_OUTOFMEMORY;

    hr = pCase->QueryInterface(riid, ppvObj);

    pCase->Release(); // caller still holds ref if hr == S_OK

    return hr;
}

//+---------------------------------------------------------------------------
//
// ctor
//
//----------------------------------------------------------------------------

CTextService::CTextService()
{
    DllAddRef();

    //
    // Initialize the thread manager pointer.
    //
    _pThreadMgr = NULL;
	_pLangBarItem = nullptr;
	_pLangBarItemStatus = nullptr;

    //
    // Initialize the numbers for ThreadMgrEventSink.
    //
    _dwThreadMgrEventSinkCookie = TF_INVALID_COOKIE;

    //
    // Initialize the numbers for TextEditSink.
    //
    _pTextEditSinkContext = NULL;
    _dwTextEditSinkCookie = TF_INVALID_COOKIE;

    //
    // Initialize the composition object pointer.
    //
    _pComposition = NULL;

    _cRef = 1;

    m_bChineseMode = TRUE; // 【新增】默认开启中文(表音)模式

	_InitPhoneticMap();
	m_combinationWnd.Create(NULL);
	m_bCompositionPosSet = FALSE;  // ← 这个是"标志位"，表示"还没获取位置"
	m_compositionStartPos.x = 0;
	m_compositionStartPos.y = 0;
}

//+---------------------------------------------------------------------------
//
// dtor
//
//----------------------------------------------------------------------------

CTextService::~CTextService()
{
    DllRelease();
}

//+---------------------------------------------------------------------------
//
// QueryInterface
//
//----------------------------------------------------------------------------

STDAPI CTextService::QueryInterface(REFIID riid, void **ppvObj)
{
    if (ppvObj == NULL)
        return E_INVALIDARG;

    *ppvObj = NULL;

    if (IsEqualIID(riid, IID_IUnknown) ||
        IsEqualIID(riid, IID_ITfTextInputProcessor))
    {
        *ppvObj = (ITfTextInputProcessor *)this;
    }
    else if (IsEqualIID(riid, IID_ITfThreadMgrEventSink))
    {
        *ppvObj = (ITfThreadMgrEventSink *)this;
    }
    else if (IsEqualIID(riid, IID_ITfTextEditSink))
    {
        *ppvObj = (ITfTextEditSink *)this;
    }
    else if (IsEqualIID(riid, IID_ITfKeyEventSink))
    {
        *ppvObj = (ITfKeyEventSink *)this;
    }
    else if (IsEqualIID(riid, IID_ITfCompositionSink))
    {
        *ppvObj = (ITfKeyEventSink *)this;
    }
    else if (IsEqualIID(riid, IID_ITfDisplayAttributeProvider))
    {
        *ppvObj = (ITfDisplayAttributeProvider *)this;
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

STDAPI_(ULONG) CTextService::AddRef()
{
    return ++_cRef;
}

//+---------------------------------------------------------------------------
//
// Release
//
//----------------------------------------------------------------------------

STDAPI_(ULONG) CTextService::Release()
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
// Activate
//
//----------------------------------------------------------------------------

STDAPI CTextService::Activate(ITfThreadMgr *pThreadMgr, TfClientId tfClientId)
{
	OutputDebugString(L"[IME] Activate 开始\n");
	wchar_t buf[128];
	swprintf_s(buf, L"[IME] Activate 开始, this = %p\n", this);
	OutputDebugString(buf);


    _pThreadMgr = pThreadMgr;
    _pThreadMgr->AddRef();
    _tfClientId = tfClientId;

    //
    // Initialize ThreadMgrEventSink.
    //
	if (!_InitThreadMgrEventSink())
	{
		OutputDebugString(L"[IME] _InitThreadMgrEventSink 失败\n");
		goto ExitError;
	}
	OutputDebugString(L"[IME] _InitThreadMgrEventSink 成功\n");
    // 
    //  If there is the focus document manager already,
    //  we advise the TextEditSink.
    // 
    ITfDocumentMgr *pDocMgrFocus;
    if ((_pThreadMgr->GetFocus(&pDocMgrFocus) == S_OK) &&
        (pDocMgrFocus != NULL))
    {
        _InitTextEditSink(pDocMgrFocus);
        pDocMgrFocus->Release();
    }

    //
    // Initialize Language Bar.
    //
    if (!_InitLanguageBar())
	{
		OutputDebugString(L"[IME] _InitLanguageBar 失败\n");
        goto ExitError;
	}
	OutputDebugString(L"[IME] _InitLanguageBar 成功\n");

    //
    // Initialize KeyEventSink
    //
    if (!_InitKeyEventSink())
        goto ExitError;
	OutputDebugString(L"[IME] _InitKeyEventSink 成功\n");

    //
    // Initialize PreservedKeys
    //
    if (!_InitPreservedKey())
        goto ExitError;
	OutputDebugString(L"[IME] _InitPreservedKey 成功\n");

    //
    // Initialize display guid atom
    //
    if (!_InitDisplayAttributeGuidAtom())
        goto ExitError;
	OutputDebugString(L"[IME] _InitDisplayAttributeGuidAtom 成功\n");

	if (_pLangBarItem)
	{
		//OutputDebugString(L"[IME] ===== 开始图标切换测试 =====\n");

		//OutputDebugString(L"[IME] 设置为英文模式（灰色图标）\n");
		//_pLangBarItem->SetStatus(TF_LBI_STATUS_BTN_TOGGLED, TRUE);
		//Sleep(3000);  // 等待3秒

		//OutputDebugString(L"[IME] 设置为中文模式（彩色图标）\n");
		//_pLangBarItem->SetStatus(TF_LBI_STATUS_BTN_TOGGLED, FALSE);
		//Sleep(3000);  // 等待3秒

		//OutputDebugString(L"[IME] 再次设置为英文模式\n");
		//_pLangBarItem->SetStatus(TF_LBI_STATUS_BTN_TOGGLED, TRUE);

		//OutputDebugString(L"[IME] ===== 图标切换测试结束 =====\n");
	}
	else
	{
		OutputDebugString(L"[IME] 错误：_pLangBarItem 为空，无法测试！\n");
	}

	return S_OK;

ExitError:
	OutputDebugString(L"[IME] Activate 出错，执行清理\n");
    Deactivate(); // cleanup any half-finished init
    return E_FAIL;
}

//+---------------------------------------------------------------------------
//
// Deactivate
//
//----------------------------------------------------------------------------

STDAPI CTextService::Deactivate()
{
    //
    // Unadvise TextEditSink if it is advised.
    //
    _InitTextEditSink(NULL);

    //
    // Uninitialize ThreadMgrEventSink.
    //
    _UninitThreadMgrEventSink();

    //
    // Uninitialize Language Bar.
    //
    _UninitLanguageBar();

    //
    // Uninitialize KeyEventSink
    //
    _UninitKeyEventSink();

    //
    // Uninitialize PreservedKeys
    //
    _UninitPreservedKey();

    // we MUST release all refs to _pThreadMgr in Deactivate
    if (_pThreadMgr != NULL)
    {
        _pThreadMgr->Release();
        _pThreadMgr = NULL;
    }

    _tfClientId = TF_CLIENTID_NULL;

    return S_OK;
}

bool CTextService::_ConvertPinyinSequence(const std::wstring& src, std::wstring& dst)
{
	bool replaced = false;
	size_t pos = 0;

	while (pos < src.size())
	{
		if (iswalpha(src[pos]))
		{
			size_t bestLen = 0;
			WCHAR bestChar = 0;

			for (size_t end = pos + 1; end <= src.size() && iswalpha(src[end - 1]); ++end)
			{
				std::wstring key = src.substr(pos, end - pos);
				for (auto& ch : key) ch = towlower(ch);

				auto it = m_PhoneticMap.find(key);
				if (it != m_PhoneticMap.end())
				{
					bestLen = key.size();
					bestChar = static_cast<WCHAR>(it->second);
				}
			}

			if (bestLen)
			{
				dst.push_back(bestChar);
				pos += bestLen;
				replaced = true;
				continue;
			}
		}

		dst.push_back(src[pos++]);
	}

	return replaced;
}

void CTextService::_InitPhoneticMap()
{
	m_PhoneticMap[std::wstring(L"a")] = 0xE200;
	m_PhoneticMap[std::wstring(L"ai")] = 0xE201;
	m_PhoneticMap[std::wstring(L"an")] = 0xE202;
	m_PhoneticMap[std::wstring(L"ang")] = 0xE203;
	m_PhoneticMap[std::wstring(L"ao")] = 0xE204;
	m_PhoneticMap[std::wstring(L"b")] = 0xE000;
	m_PhoneticMap[std::wstring(L"ba")] = 0xE205;
	m_PhoneticMap[std::wstring(L"bai")] = 0xE206;
	m_PhoneticMap[std::wstring(L"ban")] = 0xE207;
	m_PhoneticMap[std::wstring(L"bang")] = 0xE208;
	m_PhoneticMap[std::wstring(L"bao")] = 0xE209;
	m_PhoneticMap[std::wstring(L"bei")] = 0xE20A;
	m_PhoneticMap[std::wstring(L"ben")] = 0xE20B;
	m_PhoneticMap[std::wstring(L"beng")] = 0xE20C;
	m_PhoneticMap[std::wstring(L"bi")] = 0xE20D;
	m_PhoneticMap[std::wstring(L"biao")] = 0xE20E;
	m_PhoneticMap[std::wstring(L"bie")] = 0xE20F;
	m_PhoneticMap[std::wstring(L"bin")] = 0xE210;
	m_PhoneticMap[std::wstring(L"bing")] = 0xE211;
	m_PhoneticMap[std::wstring(L"bo")] = 0xE212;
	m_PhoneticMap[std::wstring(L"bu")] = 0xE213;
	m_PhoneticMap[std::wstring(L"c")] = 0xE001;
	m_PhoneticMap[std::wstring(L"ca")] = 0xE214;
	m_PhoneticMap[std::wstring(L"cai")] = 0xE215;
	m_PhoneticMap[std::wstring(L"can")] = 0xE216;
	m_PhoneticMap[std::wstring(L"cang")] = 0xE217;
	m_PhoneticMap[std::wstring(L"cao")] = 0xE218;
	m_PhoneticMap[std::wstring(L"ce")] = 0xE219;
	m_PhoneticMap[std::wstring(L"cen")] = 0xE21A;
	m_PhoneticMap[std::wstring(L"ceng")] = 0xE21B;
	m_PhoneticMap[std::wstring(L"ch")] = 0xE002;
	m_PhoneticMap[std::wstring(L"cha")] = 0xE21C;
	m_PhoneticMap[std::wstring(L"chai")] = 0xE21D;
	m_PhoneticMap[std::wstring(L"chan")] = 0xE21E;
	m_PhoneticMap[std::wstring(L"chang")] = 0xE21F;
	m_PhoneticMap[std::wstring(L"chao")] = 0xE220;
	m_PhoneticMap[std::wstring(L"che")] = 0xE221;
	m_PhoneticMap[std::wstring(L"chen")] = 0xE222;
	m_PhoneticMap[std::wstring(L"cheng")] = 0xE223;
	m_PhoneticMap[std::wstring(L"chi")] = 0xE224;
	m_PhoneticMap[std::wstring(L"chong")] = 0xE225;
	m_PhoneticMap[std::wstring(L"chou")] = 0xE226;
	m_PhoneticMap[std::wstring(L"chu")] = 0xE227;
	m_PhoneticMap[std::wstring(L"chua")] = 0xE228;
	m_PhoneticMap[std::wstring(L"chuai")] = 0xE229;
	m_PhoneticMap[std::wstring(L"chuan")] = 0xE22A;
	m_PhoneticMap[std::wstring(L"chuang")] = 0xE22B;
	m_PhoneticMap[std::wstring(L"chui")] = 0xE22C;
	m_PhoneticMap[std::wstring(L"chuen")] = 0xE22D;
	m_PhoneticMap[std::wstring(L"chuo")] = 0xE22E;
	m_PhoneticMap[std::wstring(L"ci")] = 0xE22F;
	m_PhoneticMap[std::wstring(L"cong")] = 0xE230;
	m_PhoneticMap[std::wstring(L"cou")] = 0xE231;
	m_PhoneticMap[std::wstring(L"cu")] = 0xE232;
	m_PhoneticMap[std::wstring(L"cuan")] = 0xE233;
	m_PhoneticMap[std::wstring(L"cui")] = 0xE234;
	m_PhoneticMap[std::wstring(L"cun")] = 0xE235;
	m_PhoneticMap[std::wstring(L"cuo")] = 0xE236;
	m_PhoneticMap[std::wstring(L"d")] = 0xE003;
	m_PhoneticMap[std::wstring(L"da")] = 0xE237;
	m_PhoneticMap[std::wstring(L"dai")] = 0xE238;
	m_PhoneticMap[std::wstring(L"dan")] = 0xE239;
	m_PhoneticMap[std::wstring(L"dang")] = 0xE23A;
	m_PhoneticMap[std::wstring(L"de")] = 0xE23B;
	m_PhoneticMap[std::wstring(L"dei")] = 0xE23C;
	m_PhoneticMap[std::wstring(L"den")] = 0xE23D;
	m_PhoneticMap[std::wstring(L"deng")] = 0xE23E;
	m_PhoneticMap[std::wstring(L"di")] = 0xE23F;
	m_PhoneticMap[std::wstring(L"dia")] = 0xE240;
	m_PhoneticMap[std::wstring(L"dian")] = 0xE241;
	m_PhoneticMap[std::wstring(L"diao")] = 0xE242;
	m_PhoneticMap[std::wstring(L"ding")] = 0xE244;
	m_PhoneticMap[std::wstring(L"diu")] = 0xE245;
	m_PhoneticMap[std::wstring(L"dong")] = 0xE246;
	m_PhoneticMap[std::wstring(L"dou")] = 0xE247;
	m_PhoneticMap[std::wstring(L"du")] = 0xE248;
	m_PhoneticMap[std::wstring(L"duan")] = 0xE249;
	m_PhoneticMap[std::wstring(L"dui")] = 0xE24A;
	m_PhoneticMap[std::wstring(L"dun")] = 0xE24B;
	m_PhoneticMap[std::wstring(L"duo")] = 0xE24C;
	m_PhoneticMap[std::wstring(L"e")] = 0xE24D;
	m_PhoneticMap[std::wstring(L"ei")] = 0xE24E;
	m_PhoneticMap[std::wstring(L"en")] = 0xE24F;
	m_PhoneticMap[std::wstring(L"eng")] = 0xE250;
	m_PhoneticMap[std::wstring(L"er")] = 0xE251;
	m_PhoneticMap[std::wstring(L"f")] = 0xE004;
	m_PhoneticMap[std::wstring(L"fa")] = 0xE252;
	m_PhoneticMap[std::wstring(L"fan")] = 0xE253;
	m_PhoneticMap[std::wstring(L"fang")] = 0xE254;
	m_PhoneticMap[std::wstring(L"fei")] = 0xE255;
	m_PhoneticMap[std::wstring(L"fen")] = 0xE256;
	m_PhoneticMap[std::wstring(L"feng")] = 0xE257;
	m_PhoneticMap[std::wstring(L"fo")] = 0xE258;
	m_PhoneticMap[std::wstring(L"fou")] = 0xE259;
	m_PhoneticMap[std::wstring(L"fu")] = 0xE25A;
	m_PhoneticMap[std::wstring(L"g")] = 0xE005;
	m_PhoneticMap[std::wstring(L"ga")] = 0xE25B;
	m_PhoneticMap[std::wstring(L"gai")] = 0xE25C;
	m_PhoneticMap[std::wstring(L"gan")] = 0xE25D;
	m_PhoneticMap[std::wstring(L"gang")] = 0xE25E;
	m_PhoneticMap[std::wstring(L"gao")] = 0xE25F;
	m_PhoneticMap[std::wstring(L"ge")] = 0xE260;
	m_PhoneticMap[std::wstring(L"gei")] = 0xE261;
	m_PhoneticMap[std::wstring(L"gen")] = 0xE262;
	m_PhoneticMap[std::wstring(L"geng")] = 0xE263;
	m_PhoneticMap[std::wstring(L"gong")] = 0xE264;
	m_PhoneticMap[std::wstring(L"gou")] = 0xE265;
	m_PhoneticMap[std::wstring(L"gu")] = 0xE266;
	m_PhoneticMap[std::wstring(L"gua")] = 0xE267;
	m_PhoneticMap[std::wstring(L"guai")] = 0xE268;
	m_PhoneticMap[std::wstring(L"guan")] = 0xE269;
	m_PhoneticMap[std::wstring(L"guang")] = 0xE26A;
	m_PhoneticMap[std::wstring(L"gui")] = 0xE26B;
	m_PhoneticMap[std::wstring(L"gun")] = 0xE26C;
	m_PhoneticMap[std::wstring(L"guo")] = 0xE26D;
	m_PhoneticMap[std::wstring(L"h")] = 0xE006;
	m_PhoneticMap[std::wstring(L"ha")] = 0xE26E;
	m_PhoneticMap[std::wstring(L"hai")] = 0xE26F;
	m_PhoneticMap[std::wstring(L"han")] = 0xE270;
	m_PhoneticMap[std::wstring(L"hang")] = 0xE271;
	m_PhoneticMap[std::wstring(L"hao")] = 0xE272;
	m_PhoneticMap[std::wstring(L"he")] = 0xE273;
	m_PhoneticMap[std::wstring(L"hei")] = 0xE274;
	m_PhoneticMap[std::wstring(L"hen")] = 0xE275;
	m_PhoneticMap[std::wstring(L"heng")] = 0xE276;
	m_PhoneticMap[std::wstring(L"hong")] = 0xE277;
	m_PhoneticMap[std::wstring(L"hou")] = 0xE278;
	m_PhoneticMap[std::wstring(L"hu")] = 0xE279;
	m_PhoneticMap[std::wstring(L"hua")] = 0xE27A;
	m_PhoneticMap[std::wstring(L"huai")] = 0xE27B;
	m_PhoneticMap[std::wstring(L"huan")] = 0xE27C;
	m_PhoneticMap[std::wstring(L"huang")] = 0xE27D;
	m_PhoneticMap[std::wstring(L"hui")] = 0xE27E;
	m_PhoneticMap[std::wstring(L"hun")] = 0xE27F;
	m_PhoneticMap[std::wstring(L"huo")] = 0xE280;
	m_PhoneticMap[std::wstring(L"j")] = 0xE007;
	m_PhoneticMap[std::wstring(L"ji")] = 0xE280;
	m_PhoneticMap[std::wstring(L"jia")] = 0xE281;
	m_PhoneticMap[std::wstring(L"jian")] = 0xE282;
	m_PhoneticMap[std::wstring(L"jiang")] = 0xE283;
	m_PhoneticMap[std::wstring(L"jiao")] = 0xE284;
	m_PhoneticMap[std::wstring(L"jie")] = 0xE285;
	m_PhoneticMap[std::wstring(L"jin")] = 0xE286;
	m_PhoneticMap[std::wstring(L"jing")] = 0xE287;
	m_PhoneticMap[std::wstring(L"jiong")] = 0xE288;
	m_PhoneticMap[std::wstring(L"jou")] = 0xE289;
	m_PhoneticMap[std::wstring(L"ju")] = 0xE28A;
	m_PhoneticMap[std::wstring(L"juan")] = 0xE28B;
	m_PhoneticMap[std::wstring(L"jue")] = 0xE28C;
	m_PhoneticMap[std::wstring(L"jun")] = 0xE28D;
	m_PhoneticMap[std::wstring(L"k")] = 0xE008;	//
	m_PhoneticMap[std::wstring(L"ka")] = 0xE28E;
	m_PhoneticMap[std::wstring(L"kai")] = 0xE28F;
	m_PhoneticMap[std::wstring(L"kan")] = 0xE290;
	m_PhoneticMap[std::wstring(L"kang")] = 0xE291;
	m_PhoneticMap[std::wstring(L"kao")] = 0xE292;
	m_PhoneticMap[std::wstring(L"ke")] = 0xE293;
	m_PhoneticMap[std::wstring(L"ken")] = 0xE294;
	m_PhoneticMap[std::wstring(L"keng")] = 0xE295;
	m_PhoneticMap[std::wstring(L"kong")] = 0xE296;
	m_PhoneticMap[std::wstring(L"kou")] = 0xE297;
	m_PhoneticMap[std::wstring(L"ku")] = 0xE298;
	m_PhoneticMap[std::wstring(L"kua")] = 0xE299;
	m_PhoneticMap[std::wstring(L"kuai")] = 0xE29A;
	m_PhoneticMap[std::wstring(L"kuan")] = 0xE29B;
	m_PhoneticMap[std::wstring(L"kuang")] = 0xE29C;
	m_PhoneticMap[std::wstring(L"kui")] = 0xE29D;
	m_PhoneticMap[std::wstring(L"kun")] = 0xE29E;
	m_PhoneticMap[std::wstring(L"kuo")] = 0xE29F;
	m_PhoneticMap[std::wstring(L"l")] = 0xE009;	//
	m_PhoneticMap[std::wstring(L"la")] = 0xE2A0;
	m_PhoneticMap[std::wstring(L"lai")] = 0xE2A1;
	m_PhoneticMap[std::wstring(L"lan")] = 0xE2A2;
	m_PhoneticMap[std::wstring(L"lang")] = 0xE2A3;
	m_PhoneticMap[std::wstring(L"lao")] = 0xE2A4;
	m_PhoneticMap[std::wstring(L"le")] = 0xE2A5;
	m_PhoneticMap[std::wstring(L"lei")] = 0xE2A6;
	m_PhoneticMap[std::wstring(L"len")] = 0xE2A7;
	m_PhoneticMap[std::wstring(L"li")] = 0xE2A8;
	m_PhoneticMap[std::wstring(L"lia")] = 0xE2A9;
	m_PhoneticMap[std::wstring(L"lian")] = 0xE2AA;
	m_PhoneticMap[std::wstring(L"liang")] = 0xE2AB;
	m_PhoneticMap[std::wstring(L"liao")] = 0xE2AC;
	m_PhoneticMap[std::wstring(L"lie")] = 0xE2AD;
	m_PhoneticMap[std::wstring(L"lin")] = 0xE2AE;
	m_PhoneticMap[std::wstring(L"ling")] = 0xE2AF;
	m_PhoneticMap[std::wstring(L"liu")] = 0xE2B0;
	m_PhoneticMap[std::wstring(L"lo")] = 0xE2B1;
	m_PhoneticMap[std::wstring(L"long")] = 0xE2B2;
	m_PhoneticMap[std::wstring(L"lou")] = 0xE2B3;
	m_PhoneticMap[std::wstring(L"lu")] = 0xE2B4;
	m_PhoneticMap[std::wstring(L"luan")] = 0xE2B5;
	m_PhoneticMap[std::wstring(L"lun")] = 0xE2B6;
	m_PhoneticMap[std::wstring(L"luo")] = 0xE2B7;
	m_PhoneticMap[std::wstring(L"lv")] = 0xE2B8;
	m_PhoneticMap[std::wstring(L"lve")] = 0xE2B9;
	m_PhoneticMap[std::wstring(L"m")] = 0xE00A;	//
	m_PhoneticMap[std::wstring(L"mai")] = 0xE2BB;
	m_PhoneticMap[std::wstring(L"man")] = 0xE2BC;
	m_PhoneticMap[std::wstring(L"mang")] = 0xE2BD;
	m_PhoneticMap[std::wstring(L"mao")] = 0xE2BE;
	m_PhoneticMap[std::wstring(L"me")] = 0xE2BF;
	m_PhoneticMap[std::wstring(L"mei")] = 0xE2C0;
	m_PhoneticMap[std::wstring(L"men")] = 0xE2C1;
	m_PhoneticMap[std::wstring(L"meng")] = 0xE2C2;
	m_PhoneticMap[std::wstring(L"mi")] = 0xE2C3;
	m_PhoneticMap[std::wstring(L"mian")] = 0xE2C4;
	m_PhoneticMap[std::wstring(L"miao")] = 0xE2C5;
	m_PhoneticMap[std::wstring(L"mie")] = 0xE2C6;
	m_PhoneticMap[std::wstring(L"min")] = 0xE2C7;
	m_PhoneticMap[std::wstring(L"ming")] = 0xE2C8;
	m_PhoneticMap[std::wstring(L"miu")] = 0xE2C9;
	m_PhoneticMap[std::wstring(L"mo")] = 0xE2CA;
	m_PhoneticMap[std::wstring(L"mou")] = 0xE2CB;
	m_PhoneticMap[std::wstring(L"mu")] = 0xE2CC;
	m_PhoneticMap[std::wstring(L"n")] = 0xE00B;	//
	m_PhoneticMap[std::wstring(L"na")] = 0xE2CD;
	m_PhoneticMap[std::wstring(L"nai")] = 0xE2CE;
	m_PhoneticMap[std::wstring(L"nan")] = 0xE2CF;
	m_PhoneticMap[std::wstring(L"nang")] = 0xE2D0;
	m_PhoneticMap[std::wstring(L"nao")] = 0xE2D1;
	m_PhoneticMap[std::wstring(L"ne")] = 0xE2D2;
	m_PhoneticMap[std::wstring(L"nei")] = 0xE2D3;
	m_PhoneticMap[std::wstring(L"nen")] = 0xE2D4;
	m_PhoneticMap[std::wstring(L"neng")] = 0xE2D5;
	m_PhoneticMap[std::wstring(L"ni")] = 0xE2D6;
	m_PhoneticMap[std::wstring(L"nian")] = 0xE2D7;
	m_PhoneticMap[std::wstring(L"niang")] = 0xE2D8;
	m_PhoneticMap[std::wstring(L"niao")] = 0xE2D9;
	m_PhoneticMap[std::wstring(L"nie")] = 0xE2DA;
	m_PhoneticMap[std::wstring(L"nin")] = 0xE2DB;
	m_PhoneticMap[std::wstring(L"ning")] = 0xE2DC;
	m_PhoneticMap[std::wstring(L"niu")] = 0xE2DD;
	m_PhoneticMap[std::wstring(L"nong")] = 0xE2DE;
	m_PhoneticMap[std::wstring(L"nou")] = 0xE2DF;
	m_PhoneticMap[std::wstring(L"nu")] = 0xE2E0;
	m_PhoneticMap[std::wstring(L"nuan")] = 0xE2E1;
	m_PhoneticMap[std::wstring(L"nun")] = 0xE2E2;
	m_PhoneticMap[std::wstring(L"nuo")] = 0xE2E3;
	m_PhoneticMap[std::wstring(L"nv")] = 0xE2E4;
	m_PhoneticMap[std::wstring(L"nve")] = 0xE2E5;
	m_PhoneticMap[std::wstring(L"o")] = 0xE2E6;
	m_PhoneticMap[std::wstring(L"ou")] = 0xE2E7;
	m_PhoneticMap[std::wstring(L"p")] = 0xE00C;	//
	m_PhoneticMap[std::wstring(L"pa")] = 0xE2E8;
	m_PhoneticMap[std::wstring(L"pai")] = 0xE2E9;
	m_PhoneticMap[std::wstring(L"pan")] = 0xE2EA;
	m_PhoneticMap[std::wstring(L"pang")] = 0xE2EB;
	m_PhoneticMap[std::wstring(L"pao")] = 0xE2EC;
	m_PhoneticMap[std::wstring(L"pei")] = 0xE2ED;
	m_PhoneticMap[std::wstring(L"pen")] = 0xE2EE;
	m_PhoneticMap[std::wstring(L"peng")] = 0xE2EF;
	m_PhoneticMap[std::wstring(L"pi")] = 0xE2F0;
	m_PhoneticMap[std::wstring(L"pian")] = 0xE2F1;
	m_PhoneticMap[std::wstring(L"piao")] = 0xE2F2;
	m_PhoneticMap[std::wstring(L"pie")] = 0xE2F3;
	m_PhoneticMap[std::wstring(L"pin")] = 0xE2F4;
	m_PhoneticMap[std::wstring(L"ping")] = 0xE2F5;
	m_PhoneticMap[std::wstring(L"po")] = 0xE2F6;
	m_PhoneticMap[std::wstring(L"pou")] = 0xE2F7;
	m_PhoneticMap[std::wstring(L"pu")] = 0xE2F8;
	m_PhoneticMap[std::wstring(L"q")] = 0xE00D;	//
	m_PhoneticMap[std::wstring(L"qi")] = 0xE2F9;
	m_PhoneticMap[std::wstring(L"qia")] = 0xE2FA;
	m_PhoneticMap[std::wstring(L"qian")] = 0xE2FB;
	m_PhoneticMap[std::wstring(L"qiao")] = 0xE2FC;
	m_PhoneticMap[std::wstring(L"qie")] = 0xE2FD;
	m_PhoneticMap[std::wstring(L"qin")] = 0xE2FE;
	m_PhoneticMap[std::wstring(L"qing")] = 0xE2FF;
	m_PhoneticMap[std::wstring(L"qiong")] = 0xE300;
	m_PhoneticMap[std::wstring(L"qiu")] = 0xE301;
	m_PhoneticMap[std::wstring(L"qu")] = 0xE302;
	m_PhoneticMap[std::wstring(L"quang")] = 0xE303;
	m_PhoneticMap[std::wstring(L"que")] = 0xE304;
	m_PhoneticMap[std::wstring(L"qun")] = 0xE305;
	m_PhoneticMap[std::wstring(L"r")] = 0xE300E;	//
	m_PhoneticMap[std::wstring(L"ran")] = 0xE306;
	m_PhoneticMap[std::wstring(L"rang")] = 0xE307;
	m_PhoneticMap[std::wstring(L"rao")] = 0xE308;
	m_PhoneticMap[std::wstring(L"re")] = 0xE309;
	m_PhoneticMap[std::wstring(L"ren")] = 0xE30A;
	m_PhoneticMap[std::wstring(L"reng")] = 0xE30B;
	m_PhoneticMap[std::wstring(L"ran")] = 0xE306;
	m_PhoneticMap[std::wstring(L"rang")] = 0xE307;
	m_PhoneticMap[std::wstring(L"rao")] = 0xE308;
	m_PhoneticMap[std::wstring(L"re")] = 0xE309;
	m_PhoneticMap[std::wstring(L"ren")] = 0xE30A;
	m_PhoneticMap[std::wstring(L"reng")] = 0xE30B;
	m_PhoneticMap[std::wstring(L"ri")] = 0xE30C;
	m_PhoneticMap[std::wstring(L"rong")] = 0xE30D;
	m_PhoneticMap[std::wstring(L"rou")] = 0xE30E;
	m_PhoneticMap[std::wstring(L"ru")] = 0xE30F;
	//m_PhoneticMap[std::wstring(L"rua")] = 0xE30A;
	m_PhoneticMap[std::wstring(L"ruan")] = 0xE310;
	m_PhoneticMap[std::wstring(L"rui")] = 0xE311;
	m_PhoneticMap[std::wstring(L"run")] = 0xE312;
	m_PhoneticMap[std::wstring(L"ruo")] = 0xE313;
	m_PhoneticMap[std::wstring(L"s")] = 0xE00F;	//
	m_PhoneticMap[std::wstring(L"sa")] = 0xE314;
	m_PhoneticMap[std::wstring(L"sai")] = 0xE315;
	m_PhoneticMap[std::wstring(L"san")] = 0xE316;
	m_PhoneticMap[std::wstring(L"sang")] = 0xE317;
	m_PhoneticMap[std::wstring(L"sao")] = 0xE318;
	m_PhoneticMap[std::wstring(L"se")] = 0xE319;
	m_PhoneticMap[std::wstring(L"sen")] = 0xE31A;
	m_PhoneticMap[std::wstring(L"seng")] = 0xE31B;
	m_PhoneticMap[std::wstring(L"sh")] = 0xE010;	//
	m_PhoneticMap[std::wstring(L"sha")] = 0xE31C;
	m_PhoneticMap[std::wstring(L"shai")] = 0xE31D;
	m_PhoneticMap[std::wstring(L"shan")] = 0xE31E;
	m_PhoneticMap[std::wstring(L"shang")] = 0xE31F;
	m_PhoneticMap[std::wstring(L"shao")] = 0xE320;
	m_PhoneticMap[std::wstring(L"she")] = 0xE321;
	m_PhoneticMap[std::wstring(L"shen")] = 0xE322;
	m_PhoneticMap[std::wstring(L"sheng")] = 0xE323;
	m_PhoneticMap[std::wstring(L"shi")] = 0xE325;
	m_PhoneticMap[std::wstring(L"shou")] = 0xE326;
	m_PhoneticMap[std::wstring(L"shu")] = 0xE327;
	m_PhoneticMap[std::wstring(L"shua")] = 0xE328;
	m_PhoneticMap[std::wstring(L"shuai")] = 0xE329;
	m_PhoneticMap[std::wstring(L"shuan")] = 0xE32A;
	m_PhoneticMap[std::wstring(L"shuang")] = 0xE32B;
	m_PhoneticMap[std::wstring(L"shui")] = 0xE32C;
	m_PhoneticMap[std::wstring(L"shun")] = 0xE32D;
	m_PhoneticMap[std::wstring(L"shuo")] = 0xE32E;
	m_PhoneticMap[std::wstring(L"si")] = 0xE32F;
	m_PhoneticMap[std::wstring(L"song")] = 0xE330;
	m_PhoneticMap[std::wstring(L"sou")] = 0xE331;
	m_PhoneticMap[std::wstring(L"su")] = 0xE332;
	m_PhoneticMap[std::wstring(L"suan")] = 0xE333;
	m_PhoneticMap[std::wstring(L"sui")] = 0xE334;
	m_PhoneticMap[std::wstring(L"sun")] = 0xE335;
	m_PhoneticMap[std::wstring(L"suo")] = 0xE336;
	m_PhoneticMap[std::wstring(L"t")] = 0xE011;	// 
	m_PhoneticMap[std::wstring(L"ta")] = 0xE337;
	m_PhoneticMap[std::wstring(L"tai")] = 0xE338;
	m_PhoneticMap[std::wstring(L"tan")] = 0xE339;
	m_PhoneticMap[std::wstring(L"tang")] = 0xE33A;
	m_PhoneticMap[std::wstring(L"tao")] = 0xE33B;
	m_PhoneticMap[std::wstring(L"te")] = 0xE33C;
	m_PhoneticMap[std::wstring(L"ten")] = 0xE33D;
	m_PhoneticMap[std::wstring(L"ti")] = 0xE33E;
	m_PhoneticMap[std::wstring(L"tian")] = 0xE33F;
	m_PhoneticMap[std::wstring(L"tiao")] = 0xE340;
	m_PhoneticMap[std::wstring(L"tie")] = 0xE341;
	m_PhoneticMap[std::wstring(L"ting")] = 0xE342;
	m_PhoneticMap[std::wstring(L"tong")] = 0xE343;
	m_PhoneticMap[std::wstring(L"tou")] = 0xE344;
	m_PhoneticMap[std::wstring(L"tu")] = 0xE345;
	m_PhoneticMap[std::wstring(L"tuan")] = 0xE346;
	m_PhoneticMap[std::wstring(L"tui")] = 0xE347;
	m_PhoneticMap[std::wstring(L"tun")] = 0xE348;
	m_PhoneticMap[std::wstring(L"tuo")] = 0xE349;
	m_PhoneticMap[std::wstring(L"w")] = 0xE012;	//
	m_PhoneticMap[std::wstring(L"wa")] = 0xE34A;
	m_PhoneticMap[std::wstring(L"wai")] = 0xE34B;
	m_PhoneticMap[std::wstring(L"wan")] = 0xE34C;
	m_PhoneticMap[std::wstring(L"wang")] = 0xE34D;
	m_PhoneticMap[std::wstring(L"wei")] = 0xE34E;
	m_PhoneticMap[std::wstring(L"wen")] = 0xE34F;
	m_PhoneticMap[std::wstring(L"weng")] = 0xE350;
	m_PhoneticMap[std::wstring(L"wo")] = 0xE351;
	m_PhoneticMap[std::wstring(L"wu")] = 0xE352;
	m_PhoneticMap[std::wstring(L"x")] = 0xE013;	//
	m_PhoneticMap[std::wstring(L"xi")] = 0xE353;
	m_PhoneticMap[std::wstring(L"xia")] = 0xE354;
	m_PhoneticMap[std::wstring(L"xian")] = 0xE355;
	m_PhoneticMap[std::wstring(L"xiang")] = 0xE356;
	m_PhoneticMap[std::wstring(L"xiao")] = 0xE357;
	m_PhoneticMap[std::wstring(L"xie")] = 0xE358;
	m_PhoneticMap[std::wstring(L"xin")] = 0xE359;
	m_PhoneticMap[std::wstring(L"xing")] = 0xE35A;
	m_PhoneticMap[std::wstring(L"xiong")] = 0xE35B;
	m_PhoneticMap[std::wstring(L"xiu")] = 0xE35C;
	m_PhoneticMap[std::wstring(L"xu")] = 0xE35D;
	m_PhoneticMap[std::wstring(L"xuan")] = 0xE35E;
	m_PhoneticMap[std::wstring(L"xue")] = 0xE35F;
	m_PhoneticMap[std::wstring(L"xun")] = 0xE360;
	m_PhoneticMap[std::wstring(L"y")] = 0xE014;	//
	m_PhoneticMap[std::wstring(L"ya")] = 0xE361;
	m_PhoneticMap[std::wstring(L"yan")] = 0xE362;
	m_PhoneticMap[std::wstring(L"yang")] = 0xE363;
	m_PhoneticMap[std::wstring(L"yao")] = 0xE364;
	m_PhoneticMap[std::wstring(L"ye")] = 0xE365;
	m_PhoneticMap[std::wstring(L"yi")] = 0xE366;
	m_PhoneticMap[std::wstring(L"yin")] = 0xE367;
	m_PhoneticMap[std::wstring(L"ying")] = 0xE368;
	m_PhoneticMap[std::wstring(L"yo")] = 0xE369;
	m_PhoneticMap[std::wstring(L"yong")] = 0xE36A;
	m_PhoneticMap[std::wstring(L"you")] = 0xE36B;
	m_PhoneticMap[std::wstring(L"yu")] = 0xE36C;
	m_PhoneticMap[std::wstring(L"yuan")] = 0xE36D;
	m_PhoneticMap[std::wstring(L"yue")] = 0xE36E;
	m_PhoneticMap[std::wstring(L"yun")] = 0xE36F;
	m_PhoneticMap[std::wstring(L"z")] = 0xE015;
	m_PhoneticMap[std::wstring(L"za")] = 0xE370;
	m_PhoneticMap[std::wstring(L"zai")] = 0xE371;
	m_PhoneticMap[std::wstring(L"zan")] = 0xE372;
	m_PhoneticMap[std::wstring(L"zang")] = 0xE373;
	m_PhoneticMap[std::wstring(L"zao")] = 0xE374;
	m_PhoneticMap[std::wstring(L"ze")] = 0xE375;
	m_PhoneticMap[std::wstring(L"zei")] = 0xE376;
	m_PhoneticMap[std::wstring(L"zen")] = 0xE377;
	m_PhoneticMap[std::wstring(L"zeng")] = 0xE378;
	m_PhoneticMap[std::wstring(L"zh")] = 0xE016;
	m_PhoneticMap[std::wstring(L"zha")] = 0xE379;
	m_PhoneticMap[std::wstring(L"zhai")] = 0xE37A;
	m_PhoneticMap[std::wstring(L"zhan")] = 0xE37B;
	m_PhoneticMap[std::wstring(L"zhang")] = 0xE37C;
	m_PhoneticMap[std::wstring(L"zhao")] = 0xE37D;
	m_PhoneticMap[std::wstring(L"zhe")] = 0xE37E;
	//m_PhoneticMap[std::wstring(L"zhei")] = 0xE37F; 非标准 发音
	m_PhoneticMap[std::wstring(L"zhen")] = 0xE37F;
	m_PhoneticMap[std::wstring(L"zheng")] = 0xE380;
	m_PhoneticMap[std::wstring(L"zhi")] = 0xE381;
	m_PhoneticMap[std::wstring(L"zhong")] = 0xE382;
	m_PhoneticMap[std::wstring(L"zhou")] = 0xE383;
	m_PhoneticMap[std::wstring(L"zhu")] = 0xE384;
	m_PhoneticMap[std::wstring(L"zhua")] = 0xE385;
	m_PhoneticMap[std::wstring(L"zhuai")] = 0xE386;
	m_PhoneticMap[std::wstring(L"zhuan")] = 0xE387;
	m_PhoneticMap[std::wstring(L"zhuang")] = 0xE388;
	m_PhoneticMap[std::wstring(L"zhui")] = 0xE389;
	m_PhoneticMap[std::wstring(L"zhun")] = 0xE38A;
	m_PhoneticMap[std::wstring(L"zhuo")] = 0xE38B;
	m_PhoneticMap[std::wstring(L"zi")] = 0xE38C;
	m_PhoneticMap[std::wstring(L"zong")] = 0xE38D;
	m_PhoneticMap[std::wstring(L"zou")] = 0xE38E;
	m_PhoneticMap[std::wstring(L"zu")] = 0xE38F;
	m_PhoneticMap[std::wstring(L"zuan")] = 0xE390;
	m_PhoneticMap[std::wstring(L"zui")] = 0xE391;
	m_PhoneticMap[std::wstring(L"zun")] = 0xE392;
	m_PhoneticMap[std::wstring(L"zuo")] = 0xE393;
}
