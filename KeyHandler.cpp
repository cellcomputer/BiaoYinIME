//////////////////////////////////////////////////////////////////////
//
//  THIS CODE AND INFORMATION IS PROVIDED "AS IS" WITHOUT WARRANTY OF
//  ANY KIND, EITHER EXPRESSED OR IMPLIED, INCLUDING BUT NOT LIMITED
//  TO THE IMPLIED WARRANTIES OF MERCHANTABILITY AND/OR FITNESS FOR A
//  PARTICULAR PURPOSE.
//
//  Copyright (C) 2003  Microsoft Corporation.  All rights reserved.
//
//  KeyHandler.cpp
//
//          the handler routines for key events
//
//////////////////////////////////////////////////////////////////////

#include "Globals.h"
#include "EditSession.h"
#include "TextService.h"
//#include <cstdlib>

#ifndef ARRAYSIZE
#define ARRAYSIZE(a) (sizeof(a) / sizeof((a)[0]))
#endif//+---------------------------------------------------------------------------
//
// CKeyHandlerEditSession
//
//----------------------------------------------------------------------------

class CKeyHandlerEditSession : public CEditSessionBase
{
public:
    CKeyHandlerEditSession(CTextService *pTextService, ITfContext *pContext, WPARAM wParam) : CEditSessionBase(pTextService, pContext)
    {
        _wParam = wParam;
    }

    // ITfEditSession
    STDMETHODIMP DoEditSession(TfEditCookie ec);

private:
    WPARAM _wParam;
};

//+---------------------------------------------------------------------------
//
// DoEditSession
//
//----------------------------------------------------------------------------

STDAPI CKeyHandlerEditSession::DoEditSession(TfEditCookie ec)
{
    //OutputDebugString(L"DoEditSession 进入");
    //OutputDebugString((L"wParam = " + std::to_wstring(_wParam)).c_str());

    switch (_wParam)
    {
        case VK_OEM_COMMA:   // 英文逗号键
            return _pTextService->_HandlePunctuationKey(ec, _pContext, L'，');
        case VK_OEM_PERIOD:  // 英文句号键
            return _pTextService->_HandlePunctuationKey(ec, _pContext, L'。');
        //case VK_OEM_1:       // 分号/冒号键
        //    if (IsShiftPressed())
        //        return _pTextService->_HandlePunctuationKey(ec, _pContext, L'：');
        //    return _pTextService->_HandlePunctuationKey(ec, _pContext, L'；');
        case VK_LEFT:
        case VK_RIGHT:
            return _pTextService->_HandleArrowKey(ec, _pContext, _wParam);

        case VK_RETURN:
            return _pTextService->_HandleReturnKey(ec, _pContext);

        case VK_SPACE:
            if (_pTextService->_IsComposing())
                return _pTextService->_HandleCharacterKey(ec, _pContext, L' ');
            return S_FALSE; // 没有组合就让宿主自己处理
            //return _pTextService->_HandleCharacterKey(ec, _pContext, L' ');//_pTextService->_HandleSpaceKey(ec, _pContext);

        default:
            if (_wParam >= 'A' && _wParam <= 'Z')
                return _pTextService->_HandleCharacterKey(ec, _pContext, _wParam);
            break;
    }

    return S_OK;

}

//+---------------------------------------------------------------------------
//
// IsRangeCovered
//
// Returns TRUE if pRangeTest is entirely contained within pRangeCover.
//
//----------------------------------------------------------------------------

BOOL IsRangeCovered(TfEditCookie ec, ITfRange *pRangeTest, ITfRange *pRangeCover)
{
    LONG lResult;

    if (pRangeCover->CompareStart(ec, pRangeTest, TF_ANCHOR_START, &lResult) != S_OK ||
        lResult > 0)
    {
        return FALSE;
    }

    if (pRangeCover->CompareEnd(ec, pRangeTest, TF_ANCHOR_END, &lResult) != S_OK ||
        lResult < 0)
    {
        return FALSE;
    }

    return TRUE;
}

//+---------------------------------------------------------------------------
//
// _HandleCharacterKey
//
// If the keystroke happens within a composition, eat the key and return S_OK.
//
//----------------------------------------------------------------------------
/*
HRESULT CTextService::_HandleCharacterKey(TfEditCookie ec, ITfContext* pContext, WPARAM wParam)
{
    // 1. 如果是中文模式
    if (_IsChineseMode())
    {
        // 只要按了键，还没组字的话，就开始组字
        if (!_IsComposing())
            _StartComposition(pContext);

        // 强制转小写 (因为您的Map里key是小写的 "ai" 等)
        WCHAR ch = (WCHAR)towlower(wParam);

        // 把字符显示在屏幕上 (带下划线)
        ITfRange* pRangeComposition;
        TF_SELECTION tfSelection;
        ULONG cFetched;

        if (pContext->GetSelection(ec, TF_DEFAULT_SELECTION, 1, &tfSelection, &cFetched) != S_OK)
            return S_FALSE;

        // 获取组字区域并写入字符
        if (_pComposition->GetRange(&pRangeComposition) == S_OK)
        {
            // 简单的追加逻辑：覆盖当前选区插入字符
            tfSelection.range->SetText(ec, 0, &ch, 1);
            pRangeComposition->Release();
        }

        // 移动光标到字符后面，方便输入下一个
        tfSelection.range->Collapse(ec, TF_ANCHOR_END);
        pContext->SetSelection(ec, 1, &tfSelection);

        tfSelection.range->Release();
        return S_OK;
    }

    return S_FALSE; // 英文模式交给系统处理
}
*/
//+---------------------------------------------------------------------------
//
// _HandleReturnKey
//
//----------------------------------------------------------------------------

HRESULT CTextService::_HandleReturnKey(TfEditCookie ec, ITfContext *pContext)
{
    // just terminate the composition
    _TerminateComposition(ec, pContext);
    return S_OK;
}

HRESULT CTextService::_HandlePunctuationKey(TfEditCookie ec, ITfContext* pContext, WCHAR punctuation)
{
    //OutputDebugString(L"_HandlePunctuationKey 进入");
    if (!_IsChineseMode())
        return S_FALSE;

    if (_IsComposing())
    {
        ITfRange* pRange = nullptr;
        if (_pComposition->GetRange(&pRange) == S_OK)
        {
            WCHAR buffer[255] = {};
            ULONG cch = 0;
            pRange->GetText(ec, 0, buffer, ARRAYSIZE(buffer), &cch);
            std::wstring text(buffer, cch);
            //OutputDebugString(L"_HandlePunctuationKey 得到的 字符串："); OutputDebugString(text.c_str());
            std::wstring converted;
            _ConvertPinyinSequence(buffer, converted);
            if (converted.empty())
                converted.assign(buffer, buffer + cch); // 转换失败就保留原拼音

            if (pRange->SetText(ec, 0, converted.c_str(),static_cast<ULONG>(converted.size())) == S_OK)
            {
                TF_SELECTION sel = {};
                sel.range = pRange;
                sel.range->AddRef();
                sel.range->Collapse(ec, TF_ANCHOR_END);
                sel.style.ase = TF_AE_NONE;
                pContext->SetSelection(ec, 1, &sel);
                sel.range->Release();
            }

            _TerminateComposition(ec, pContext);
            pRange->Release();
        }
    }

    TF_SELECTION selection = {};
    ULONG fetched = 0;
    if (pContext->GetSelection(ec, TF_DEFAULT_SELECTION, 1, &selection,
        &fetched) != S_OK)
        return S_FALSE;

    HRESULT hr = S_FALSE;
    if (selection.range &&
        selection.range->SetText(ec, 0, &punctuation, 1) == S_OK)
    {
        selection.range->Collapse(ec, TF_ANCHOR_END);
        pContext->SetSelection(ec, 1, &selection);
        hr = S_OK;
    }

    if (selection.range)
        selection.range->Release();
    return hr;
}

//+---------------------------------------------------------------------------
//
// _HandleSpaceKey
//
//----------------------------------------------------------------------------

HRESULT CTextService::_HandleSpaceKey(TfEditCookie ec, ITfContext *pContext)
{
    // 只有在【中文模式】且【正在组字(有下划线)】时，空格才是“转换键”
    if (_IsChineseMode() && _IsComposing()) // 
    {
        ITfRange* pRange;
        if (_pComposition->GetRange(&pRange) == S_OK)
        {
            // 1. 读取屏幕上的拼音 (例如 "ai")
            WCHAR wBuf[255] = { 0 };
            ULONG cch = 0;
            pRange->GetText(ec, 0, wBuf, ARRAYSIZE(wBuf), &cch);

            std::wstring sPinyin = wBuf; // 拿到拼音
            std::wstring converted;
            _ConvertPinyinSequence(sPinyin, converted);

            if (pRange->SetText(ec, 0, converted.c_str(),
                static_cast<ULONG>(converted.size())) == S_OK)
            {
                TF_SELECTION sel = {};
                sel.range = pRange;
                sel.range->AddRef();
                sel.range->Collapse(ec, TF_ANCHOR_END);
                sel.style.ase = TF_AE_NONE;
                pContext->SetSelection(ec, 1, &sel);
                sel.range->Release();
            }

            // 如果没查到，就保留原样(拼音)，或者您可以选择清空

            // 4. 结束组字 (下划线消失，文字“落地”)
            _TerminateComposition(ec, pContext);

            pRange->Release();
            return S_OK; // 告诉系统：空格键我处理了，别再输空格了
        }
    }

    // 其他情况，返回 S_FALSE，让系统输出普通空格
    return S_FALSE;
}

//+---------------------------------------------------------------------------
//
// _HandleArrowKey
//
// Update the selection within a composition.
//
//----------------------------------------------------------------------------

HRESULT CTextService::_HandleCharacterKey(TfEditCookie ec, ITfContext* pContext, WPARAM wParam)
{
    // 1. 中文模式才处理
    if (_IsChineseMode())
    {
        // A. 确保组字开始
        if (!_IsComposing())
            _StartComposition(pContext);

        // B. 准备要显示的字符 (强制小写)
        WCHAR ch = (WCHAR)towlower(wParam);

        // C. 获取光标位置
        TF_SELECTION tfSelection;
        ULONG cFetched;
        if (pContext->GetSelection(ec, TF_DEFAULT_SELECTION, 1, &tfSelection, &cFetched) != S_OK)
            return S_FALSE;

        // D. 累积输入并转换
        m_currentInput += ch;
        std::wstring converted;
        _ConvertPinyinSequence(m_currentInput, converted);

        // E. 写入转换后的内容
        if (tfSelection.range->SetText(ec, 0, converted.c_str(),
            static_cast<ULONG>(converted.size())) == S_OK)
        {
            // F. 移动光标到末尾
            tfSelection.range->Collapse(ec, TF_ANCHOR_END);
            pContext->SetSelection(ec, 1, &tfSelection);

            // G. 设置显示属性（下划线）
            _SetCompositionDisplayAttributes(ec, pContext, _gaDisplayAttributeInput);

            // ===== H. 显示悬浮窗 =====
            if (!converted.empty() && converted != m_currentInput)
            {
                ITfContextView* pView = nullptr;  // ← 删掉重复声明
                if (SUCCEEDED(pContext->GetActiveView(&pView)) && pView)
                {
                    RECT rcCaret = { 0 };
                    BOOL fClipped = FALSE;
                    if (SUCCEEDED(pView->GetTextExt(ec, tfSelection.range, &rcCaret, &fClipped)))
                    {
                        POINT pt;
                        pt.x = rcCaret.left;
                        pt.y = rcCaret.top - 5;  // 在组合文字上方 5 像素

                        m_combinationWnd.ShowText(converted.c_str(), pt);
                    }
                    pView->Release();
                }
            }
            else
            {
                m_combinationWnd.Hide();
            }
            // ===== 悬浮窗代码结束 =====
        }

        tfSelection.range->Release();
        return S_OK;
    }

    return S_FALSE;  // 英文模式
}
//+---------------------------------------------------------------------------
//
// _InvokeKeyHandler
//
// This text service is interested in handling keystrokes to demonstrate the
// use the compositions. Some apps will cancel compositions if they receive
// keystrokes while a compositions is ongoing.
//
//----------------------------------------------------------------------------

HRESULT CTextService::_InvokeKeyHandler(ITfContext *pContext, WPARAM wParam, LPARAM lParam)
{
    CKeyHandlerEditSession *pEditSession;
    HRESULT hr = E_FAIL;

    // we'll insert a char ourselves in place of this keystroke
    if ((pEditSession = new CKeyHandlerEditSession(this, pContext, wParam)) == NULL)
        goto Exit;

    // we need a lock to do our work
    // nb: this method is one of the few places where it is legal to use
    // the TF_ES_SYNC flag
    hr = pContext->RequestEditSession(_tfClientId, pEditSession, TF_ES_SYNC | TF_ES_READWRITE, &hr);

    pEditSession->Release();

Exit:
    return hr;
}

HRESULT CTextService::_HandleArrowKey(TfEditCookie ec, ITfContext* pContext, WPARAM wParam)
{
    // 我们暂时不需要特殊处理方向键，直接返回 S_FALSE
    // 意思就是：“我不管方向键，系统你自己看着办”
    return S_FALSE;
}
