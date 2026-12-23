/*!	@file
@brief CViewCommanderクラスのコマンド(挿入系)関数群

	2012/12/15	CViewCommander.cpp,CViewCommander_New.cppから分離
*/
/*
	Copyright (C) 1998-2001, Norio Nakatani
	Copyright (C) 2002, MIK

	This source code is designed for sakura editor.
	Please contact the copyright holders to use this code for other purpose.
*/

#include "StdAfx.h"
#include "CViewCommander.h"
#include "CViewCommander_inline.h"

#include "dlg/CDlgCtrlCode.h"	//コントロールコードの入力(ダイアログ)
#include "env/CFormatManager.h"
#include "func/CKeyBind.h"

//日付挿入
void CViewCommander::Command_INS_DATE( void )
{
	// 日付をフォーマット
	WCHAR szText[1024];
	SYSTEMTIME systime;
	::GetLocalTime( &systime );
	CFormatManager().MyGetDateFormat( systime, szText, _countof( szText ) - 1 );

	// テキストを貼り付け ver1
	Command_INSTEXT( true, to_wchar(szText), CLogicInt(-1), TRUE );
}



//時刻挿入
void CViewCommander::Command_INS_TIME( void )
{
	// 時刻をフォーマット
	WCHAR szText[1024];
	SYSTEMTIME systime;
	::GetLocalTime( &systime );
	CFormatManager().MyGetTimeFormat( systime, szText, _countof( szText ) - 1 );

	// テキストを貼り付け ver1
	Command_INSTEXT( true, to_wchar(szText), CLogicInt(-1), TRUE );
}



/*!
 * CViewCommander::Command_InsertKeyBindList - キー割り当て一覧をカーソル位置に挿入する
 *
 * 現在のキー割り当てを Markdown の表で挿入する。選択範囲がある場合は置き換える。
 * 矩形選択中の場合は、選択を解除してからカーソル位置に挿入する。
 * 挿入する位置が行の途中の場合は、改行してから挿入する
 */
void CViewCommander::Command_InsertKeyBindList( void )
{
	CViewSelect& rSelection = m_pCommanderView->GetSelectionInfo();
	if( rSelection.IsMouseSelecting() ){
		ErrorBeep();
		return;
	}

	// 矩形選択中に Command_INSTEXT() を実行すると、最初の 1 行だけが矩形の各行に挿入されるため、選択を解除する
	if( rSelection.IsTextSelected() && rSelection.IsBoxSelecting() ){
		rSelection.DisableSelectArea( true );
	}

	// 表の 1 行目が前の文字列につながらないように、挿入する位置が行の途中なら改行する
	CLogicPoint insertPosition = GetCaret().GetCaretLogicPos();
	if( rSelection.IsTextSelected() ){
		GetDocument()->m_cLayoutMgr.LayoutToLogic( GetSelect().GetFrom(), &insertPosition );
	}
	const std::wstring endOfLine = GetDocument()->m_cDocEditor.GetNewLineCode().GetValue2();
	std::wstring text;
	if( 0 < insertPosition.GetX2() ){
		text = endOfLine;
	}

	text += CKeyBind::CreateKeyBindTableText( GetDllShareData().m_Common.m_sKeyBind, GetDocument()->m_cFuncLookup, endOfLine );
	Command_INSTEXT( true, text.c_str(), CLogicInt( (int)text.size() ), true );
}



//	from CViewCommander_New.cpp
/*!	コントロールコードの入力(ダイアログ)
	@author	MIK
	@date	2002/06/02
*/
void CViewCommander::Command_CtrlCode_Dialog( void )
{
	CDlgCtrlCode	cDlgCtrlCode;

	//コントロールコード入力ダイアログを表示する
	if( cDlgCtrlCode.DoModal( G_AppInstance(), m_pCommanderView->GetHwnd(), (LPARAM)GetDocument() ) )
	{
		//コントロールコードを入力する
		Command_WCHAR( cDlgCtrlCode.GetCharCode() );
	}
}
