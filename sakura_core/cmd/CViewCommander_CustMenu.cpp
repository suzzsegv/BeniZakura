/*!	@file
@brief CViewCommanderクラスのコマンド(カスタムメニュー)関数群

	2012/12/20	CViewCommander.cppから分離
*/
/*
	Copyright (C) 1998-2001, Norio Nakatani
	Copyright (C) 2000-2001, genta
	Copyright (C) 2002, YAZAKI, genta
	Copyright (C) 2006, fon
	Copyright (C) 2007, ryoji, maru, Uchi
	Copyright (C) 2008, ryoji, nasukoji
	Copyright (C) 2009, ryoji, nasukoji

	This source code is designed for sakura editor.
	Please contact the copyright holders to use this code for other purpose.
*/

#include "StdAfx.h"
#include "CViewCommander.h"
#include "CViewCommander_inline.h"
#include "func/FunctionKeyMenu.h"


/* 右クリックメニュー */
void CViewCommander::Command_MENU_RBUTTON( void )
{
	int			nId;
	int			nLength;
//	HGLOBAL		hgClip;
//	char*		pszClip;
	int			i;
	/* ポップアップメニュー(右クリック) */
	nId = m_pCommanderView->CreatePopUpMenu_R();
	if( 0 == nId ){
		return;
	}
	switch( nId ){
	case IDM_COPYDICINFO:
		const WCHAR*	pszStr;
		pszStr = m_pCommanderView->m_cTipWnd.m_cInfo.GetStringPtr( &nLength );

		WCHAR*		pszWork;
		pszWork = new WCHAR[nLength + 1];
		auto_memcpy( pszWork, pszStr, nLength );
		pszWork[nLength] = L'\0';

		// 見た目と同じように、\n を CR+LFへ変換する
		for( i = 0; i < nLength ; ++i){
			if( pszWork[i] == L'\\' && pszWork[i + 1] == L'n'){
				pszWork[i] =     WCODE::CR;
				pszWork[i + 1] = WCODE::LF;
			}
		}
		/* クリップボードにデータを設定 */
		m_pCommanderView->MySetClipboardData( pszWork, nLength, false );
		delete[] pszWork;

		break;

	case IDM_JUMPDICT:
		/* キーワード辞書ファイルを開く */
		if(GetDocument()->m_cDocType.GetDocumentAttribute().m_bUseKeyWordHelp){		/* キーワード辞書セレクトを使用する */	// 2006.04.10 fon
			//	Feb. 17, 2007 genta 相対パスを実行ファイル基準で開くように
			m_pCommanderView->TagJumpSub(
				GetDocument()->m_cDocType.GetDocumentType()->m_KeyHelpArr[m_pCommanderView->m_cTipWnd.m_nSearchDict].m_szPath,
				CMyPoint(1, m_pCommanderView->m_cTipWnd.m_nSearchLine),
				0,
				true
			);
		}
		break;

	default:
		/* コマンドコードによる処理振り分け */
//		HandleCommand( nId, true, 0, 0, 0, 0 );
		::PostMessageCmd( GetMainWindow(), WM_COMMAND, MAKELONG( nId, 0 ),  (LPARAM)NULL );
		break;
	}
	return;
}



/* カスタムメニュー表示 */
int CViewCommander::Command_CUSTMENU( int nMenuIdx )
{
	HMENU		hMenu;
	int			nId;
	POINT		po;
	int			i;
	UINT		uFlags;

	CEditWnd*	pCEditWnd = GetDocument()->m_pcEditWnd;	//	Sep. 10, 2002 genta
	pCEditWnd->GetMenuDrawer().ResetContents();

	//	Oct. 3, 2001 genta
	CFuncLookup& FuncLookup = GetDocument()->m_cFuncLookup;

	if( nMenuIdx < 0 || MAX_CUSTOM_MENU <= nMenuIdx ){
		return 0;
	}
	if( 0 == GetDllShareData().m_Common.m_sCustomMenu.m_nCustMenuItemNumArr[nMenuIdx] ){
		return 0;
	}
	hMenu = ::CreatePopupMenu();
	for( i = 0; i < GetDllShareData().m_Common.m_sCustomMenu.m_nCustMenuItemNumArr[nMenuIdx]; ++i ){
		if( F_0 == GetDllShareData().m_Common.m_sCustomMenu.m_nCustMenuItemFuncArr[nMenuIdx][i] ){
			// 2010.07.24 メニュー配列に入れる
			pCEditWnd->GetMenuDrawer().MyAppendMenuSep( hMenu, MF_SEPARATOR, F_0 , L"" );
		}else{
			//	Oct. 3, 2001 genta
			WCHAR		szLabel[300];
			WCHAR		szLabel2[300];
			const WCHAR*	pszMenuLabel = szLabel2;
			FuncLookup.Funccode2Name( GetDllShareData().m_Common.m_sCustomMenu.m_nCustMenuItemFuncArr[nMenuIdx][i], szLabel, 256 );
			/* キー */
			if( L'\0' == GetDllShareData().m_Common.m_sCustomMenu.m_nCustMenuItemKeyArr[nMenuIdx][i] ){
				pszMenuLabel = szLabel;
			}else{
				auto_sprintf( szLabel2, LTEXT("%ls (&%hc)"),
					szLabel,
					GetDllShareData().m_Common.m_sCustomMenu.m_nCustMenuItemKeyArr[nMenuIdx][i]
				);
			}
			/* 機能が利用可能か調べる */
			if( IsFuncEnable( GetDocument(), &GetDllShareData(), GetDllShareData().m_Common.m_sCustomMenu.m_nCustMenuItemFuncArr[nMenuIdx][i] ) ){
				uFlags = MF_STRING | MF_ENABLED;
			}else{
				uFlags = MF_STRING | MF_DISABLED | MF_GRAYED;
			}
			pCEditWnd->GetMenuDrawer().MyAppendMenu(
				hMenu, /*MF_BYPOSITION | MF_STRING*/uFlags,
				GetDllShareData().m_Common.m_sCustomMenu.m_nCustMenuItemFuncArr[nMenuIdx][i] , pszMenuLabel, L"" );
		}
	}

	/*
	 * ファンクションキー (ファンクションバーのボタンを含む) で実行した場合は、ファンクションバーのボタンの位置に表示する。
	 * メニューの左辺をボタンの左辺に、下辺をボタンの上辺 (ファンクションバーが上なら、上辺をボタンの下辺) に合わせる。
	 * 画面に収まらない場合も、ボタンに重ならないように、ボタンの矩形を除外する領域に指定する。
	 */
	RECT buttonRect;
	const int functionKeyIndex = pCEditWnd->GetCommandFunctionKeyIndex();
	if( 0 <= functionKeyIndex && pCEditWnd->m_CFuncKeyWnd.GetButtonScreenRect( functionKeyIndex, &buttonRect ) ){
		const bool isFunctionBarAtTop = ( 0 == GetDllShareData().m_Common.m_sWindow.m_nFUNCKEYWND_Place );	// 0:上 1:下
		const FunctionKeyMenuPlacement placement = GetFunctionKeyMenuPlacement( buttonRect, isFunctionBarAtTop );
		TPMPARAMS params;
		params.cbSize = sizeof( params );
		params.rcExclude = buttonRect;
		nId = ::TrackPopupMenuEx(
			hMenu,
			placement.alignFlags | TPM_VERTICAL | TPM_RETURNCMD | TPM_LEFTBUTTON,
			placement.position.x,
			placement.position.y,
			GetMainWindow(),
			&params
		);
		::DestroyMenu( hMenu );
		return nId;
	}

	/*
	 * タブメニューとして使用しているカスタムメニューの場合にはマウスカーソル
	 * 位置に、それ以外のカスタムメニューの場合には、カーソル位置にメニューを
	 * 表示する.
	 */
	if( nMenuIdx == CUSTMENU_INDEX_FOR_TABWND ){
		po.x = 0;
		po.y = 0;
		::GetCursorPos( &po );
	}else{
		const CTextArea& textArea = m_pCommanderView->GetTextArea();
		CLayoutXInt lX = GetCaret().GetCaretLayoutPos().GetX2() - textArea.GetViewLeftCol();
		if(lX < 0){
			po.x = 0;
		}else if(lX > textArea.m_nViewColNum){
			po.x = textArea.GetAreaRight();
		}else{
			po.x = textArea.GetAreaLeft() + (Int)(lX + 1) * m_pCommanderView->GetTextMetrics().GetHankakuDx();
		}
		CLayoutYInt lY = GetCaret().GetCaretLayoutPos().GetY2() - textArea.GetViewTopLine();
		if(lY < 0){
			po.y = 0;
		}else if(lY > textArea.m_nViewRowNum){
			po.y = textArea.GetAreaBottom();
		}else{
			po.y = textArea.GetAreaTop() + (Int)(lY + 1) * m_pCommanderView->GetTextMetrics().GetHankakuDy();
		}
		m_pCommanderView->ClientToScreen(&po);
	}

	nId = ::TrackPopupMenu(
		hMenu,
		TPM_TOPALIGN
		| TPM_LEFTALIGN
		| TPM_RETURNCMD
		| TPM_LEFTBUTTON
		,
		po.x,
		po.y,
		0,
		GetMainWindow(),
		NULL
	);
	::DestroyMenu( hMenu );
	return nId;
}
