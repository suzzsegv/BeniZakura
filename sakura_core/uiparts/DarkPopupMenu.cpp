/*!
 *	@file
 *	@brief	ポップアップメニューを、ダークモードのときに暗い配色で表示する
 *
 * TrackPopupMenu() を呼ぶ間だけ使う。ダークモードのときは、メニューの背景を暗くし、文字列の項目を
 * オーナードローにして、オーナーウィンドウをサブクラス化する。サブクラスで項目の描画・文字キーでの選択・
 * メニューの枠の色の設定を行う。ライトモードのときは何もしない (Windows が従来どおり描画する)。
 *
 *	@author	Claude Opus 5.5
 *	@date	2026/12/05 新規作成
 */
/*!
 *	Copyright (C) 2026, Suzuki Satoshi
 *
 *	This software is provided 'as-is', without any express or implied
 *	warranty. In no event will the authors be held liable for any damages
 *	arising from the use of this software.
 *
 *	Permission is granted to anyone to use this software for any purpose,
 *	including commercial applications, and to alter it and redistribute it
 *	freely, subject to the following restrictions:
 *
 *		1. The origin of this software must not be misrepresented;
 *		   you must not claim that you wrote the original software.
 *		   If you use this software in a product, an acknowledgment
 *		   in the product documentation would be appreciated but is
 *		   not required.
 *
 *		2. Altered source versions must be plainly marked as such,
 *		   and must not be misrepresented as being the original software.
 *
 *		3. This notice may not be removed or altered from any source
 *		   distribution.
 */

#include "StdAfx.h"
#include "uiparts/DarkPopupMenu.h"
#include "uiparts/CDarkMode.h"
#include "uiparts/MenuLabel.h"
#include "util/window.h"

// Marlett フォントの記号
static const WCHAR SYMBOL_CHECK[]		= L"a";		// チェックマーク
static const WCHAR SYMBOL_BULLET[]		= L"h";		// ラジオのチェックの丸印
static const WCHAR SYMBOL_SUB_MENU[]	= L"8";		// サブメニューの矢印

/*!
 * GetCheckColumnWidth - 項目の左のチェックの欄の幅を返す
 *
 *	@return チェックの欄の幅 (ピクセル)
 */
static int GetCheckColumnWidth()
{
	return ::GetSystemMetrics( SM_CXMENUCHECK ) + DpiScaleX( 8 );
}

/*!
 * GetSubMenuColumnWidth - 項目の右のサブメニューの矢印の欄の幅を返す
 *
 *	@return 矢印の欄の幅 (ピクセル)
 */
static int GetSubMenuColumnWidth()
{
	return ::GetSystemMetrics( SM_CXMENUCHECK ) + DpiScaleX( 4 );
}

/*!
 * SplitMenuLabel - 項目の文字列を、名前と、タブの後ろのキーの表示に分ける
 */
static void SplitMenuLabel(
	const std::wstring&	rLabel,		//!< [in] 項目の文字列
	std::wstring*		pName,		//!< [out] 名前 (タブの前)
	std::wstring*		pKeyText	//!< [out] キーの表示 (タブの後ろ。なければ空)
)
{
	const size_t tabPosition = rLabel.find( L'\t' );
	if( std::wstring::npos == tabPosition ){
		*pName = rLabel;
		pKeyText->clear();
	}else{
		*pName = rLabel.substr( 0, tabPosition );
		*pKeyText = rLabel.substr( tabPosition + 1 );
	}
}

/*!
 * DarkPopupMenu::DarkPopupMenu - ダークモードのときだけ、メニューを暗く表示する準備をする
 *
 * メニューとサブメニューの背景を暗くし、文字列の項目をオーナードローにして、オーナーウィンドウを
 * サブクラス化する。ライトモードのときは何もしない。
 * メニューは、このオブジェクトを破棄した後に表示しないこと (項目のデータが無効になるため)。
 */
DarkPopupMenu::DarkPopupMenu(
	HMENU	menu,			//!< [in] 表示するポップアップメニュー
	HWND	ownerWindow		//!< [in] TrackPopupMenu() に指定するオーナーウィンドウ
)
: m_menu( menu )
, m_ownerWindow( ownerWindow )
, m_isEnabled( false )
, m_menuFont( NULL )
, m_symbolFont( NULL )
{
	if( !CDarkMode::IsEnabled() || NULL == menu || NULL == ownerWindow ){
		return;
	}
	m_isEnabled = true;

	NONCLIENTMETRICS metrics;
	metrics.cbSize = CCSIZEOF_STRUCT( NONCLIENTMETRICS, lfMessageFont );
	::SystemParametersInfo( SPI_GETNONCLIENTMETRICS, metrics.cbSize, &metrics, 0 );
	m_menuFont = ::CreateFontIndirect( &metrics.lfMenuFont );

	LOGFONT symbolLogFont = {};
	symbolLogFont.lfHeight = ::GetSystemMetrics( SM_CYMENUCHECK );
	symbolLogFont.lfCharSet = SYMBOL_CHARSET;
	wcscpy_s( symbolLogFont.lfFaceName, L"Marlett" );
	m_symbolFont = ::CreateFontIndirect( &symbolLogFont );

	ConvertItems( menu );
	::SetWindowSubclass( ownerWindow, OwnerSubclassProc, (UINT_PTR)this, (DWORD_PTR)this );
}

/*!
 * DarkPopupMenu::~DarkPopupMenu - サブクラス化を解除し、保持していた項目の情報とフォントを破棄する
 */
DarkPopupMenu::~DarkPopupMenu()
{
	if( !m_isEnabled ){
		return;
	}
	::RemoveWindowSubclass( m_ownerWindow, OwnerSubclassProc, (UINT_PTR)this );
	if( NULL != m_menuFont ){
		::DeleteObject( m_menuFont );
	}
	if( NULL != m_symbolFont ){
		::DeleteObject( m_symbolFont );
	}
}

/*!
 * DarkPopupMenu::ConvertItems - メニューとサブメニューの文字列の項目をオーナードローにする
 *
 * メニューの背景を暗くする。セパレータと、既にオーナードローの項目 (オーナーウィンドウが描画する項目) は変更しない。
 */
void DarkPopupMenu::ConvertItems(
	HMENU	menu		//!< [in] メニュー
)
{
	CDarkMode::ApplyMenuBackground( menu );

	const int itemCount = ::GetMenuItemCount( menu );
	for( int i = 0; i < itemCount; i++ ){
		MENUITEMINFO info = { sizeof( info ) };
		info.fMask = MIIM_FTYPE | MIIM_SUBMENU | MIIM_STRING;
		info.dwTypeData = NULL;
		if( !::GetMenuItemInfo( menu, i, TRUE, &info ) ){
			continue;
		}
		if( NULL != info.hSubMenu ){
			ConvertItems( info.hSubMenu );
		}
		if( 0 != ( info.fType & ( MFT_SEPARATOR | MFT_OWNERDRAW | MFT_BITMAP ) ) ){
			continue;
		}

		std::wstring label;
		if( 0 < info.cch ){
			std::vector<WCHAR> buffer( info.cch + 1, L'\0' );
			MENUITEMINFO stringInfo = { sizeof( stringInfo ) };
			stringInfo.fMask = MIIM_STRING;
			stringInfo.dwTypeData = &buffer[0];
			stringInfo.cch = (UINT)buffer.size();
			if( ::GetMenuItemInfo( menu, i, TRUE, &stringInfo ) ){
				label = &buffer[0];
			}
		}

		std::unique_ptr<Item> pItem( new Item );
		pItem->label = label;
		pItem->isRadioCheck = ( 0 != ( info.fType & MFT_RADIOCHECK ) );
		pItem->hasSubMenu = ( NULL != info.hSubMenu );

		MENUITEMINFO ownerDrawInfo = { sizeof( ownerDrawInfo ) };
		ownerDrawInfo.fMask = MIIM_FTYPE | MIIM_DATA;
		ownerDrawInfo.fType = info.fType | MFT_OWNERDRAW;
		ownerDrawInfo.dwItemData = (ULONG_PTR)pItem.get();
		if( ::SetMenuItemInfo( menu, i, TRUE, &ownerDrawInfo ) ){
			m_items.push_back( std::move( pItem ) );
		}
	}
}

/*!
 * DarkPopupMenu::FindItem - 項目のデータが、保持している項目か調べる
 *
 *	@return 保持している項目 / 保持していない場合は NULL
 */
const DarkPopupMenu::Item* DarkPopupMenu::FindItem(
	ULONG_PTR	itemData	//!< [in] メニューの項目のデータ
) const
{
	for( size_t i = 0; i < m_items.size(); i++ ){
		if( (ULONG_PTR)m_items[i].get() == itemData ){
			return m_items[i].get();
		}
	}
	return NULL;
}

/*!
 * DarkPopupMenu::MeasureItem - 項目の大きさを求める
 *
 * 幅は、チェックの欄 + 名前 + キーの表示 + サブメニューの矢印の欄とする。
 */
void DarkPopupMenu::MeasureItem(
	MEASUREITEMSTRUCT*	pMeasureItem	//!< [in,out] WM_MEASUREITEM の情報
) const
{
	const Item* pItem = FindItem( pMeasureItem->itemData );
	std::wstring name;
	std::wstring keyText;
	SplitMenuLabel( pItem->label, &name, &keyText );

	HDC hdc = ::GetDC( m_ownerWindow );
	HFONT oldFont = (HFONT)::SelectObject( hdc, m_menuFont );
	RECT nameRect = { 0, 0, 0, 0 };
	::DrawText( hdc, name.c_str(), (int)name.size(), &nameRect, DT_SINGLELINE | DT_CALCRECT );
	RECT keyRect = { 0, 0, 0, 0 };
	if( !keyText.empty() ){
		::DrawText( hdc, keyText.c_str(), (int)keyText.size(), &keyRect, DT_SINGLELINE | DT_CALCRECT | DT_NOPREFIX );
	}
	::SelectObject( hdc, oldFont );
	::ReleaseDC( m_ownerWindow, hdc );

	int width = GetCheckColumnWidth() + nameRect.right + GetSubMenuColumnWidth();
	if( !keyText.empty() ){
		width += DpiScaleX( 24 ) + keyRect.right;
	}
	const int textHeight = nameRect.bottom + DpiScaleY( 6 );
	const int menuHeight = ::GetSystemMetrics( SM_CYMENU );
	pMeasureItem->itemWidth = width;
	pMeasureItem->itemHeight = ( textHeight > menuHeight ) ? textHeight : menuHeight;
}

/*!
 * DarkPopupMenu::DrawItem - 項目を描画する
 *
 * 背景、チェック (ラジオのチェックは丸印)、名前、キーの表示、サブメニューの矢印を、ダークモードの色で描画する。
 * Windows がサブメニューの矢印を重ねて描画しないように、矢印の欄を描画の対象から除外する。
 */
void DarkPopupMenu::DrawItem(
	const DRAWITEMSTRUCT*	pDrawItem	//!< [in] WM_DRAWITEM の情報
) const
{
	const Item* pItem = FindItem( pDrawItem->itemData );
	HDC hdc = pDrawItem->hDC;
	const RECT& rItemRect = pDrawItem->rcItem;
	const bool isSelected = ( 0 != ( pDrawItem->itemState & ODS_SELECTED ) );
	const bool isDisabled = ( 0 != ( pDrawItem->itemState & ( ODS_GRAYED | ODS_DISABLED ) ) );
	const bool isChecked = ( 0 != ( pDrawItem->itemState & ODS_CHECKED ) );
	const bool isAccessKeyHidden = ( 0 != ( pDrawItem->itemState & ODS_NOACCEL ) );

	// 背景
	::FillRect( hdc, &rItemRect, CDarkMode::GetUiColorBrush( isSelected ? COLOR_HIGHLIGHT : COLOR_MENU ) );

	COLORREF textColor;
	if( isDisabled ){
		textColor = CDarkMode::GetUiColor( COLOR_GRAYTEXT );
	}else{
		textColor = CDarkMode::GetUiColor( isSelected ? COLOR_HIGHLIGHTTEXT : COLOR_MENUTEXT );
	}
	const int oldBackMode = ::SetBkMode( hdc, TRANSPARENT );
	const COLORREF oldTextColor = ::SetTextColor( hdc, textColor );
	HFONT oldFont = (HFONT)::SelectObject( hdc, m_symbolFont );

	// チェック
	if( isChecked ){
		RECT checkRect = rItemRect;
		checkRect.right = checkRect.left + GetCheckColumnWidth();
		const WCHAR* pSymbol = pItem->isRadioCheck ? SYMBOL_BULLET : SYMBOL_CHECK;
		::DrawText( hdc, pSymbol, 1, &checkRect, DT_SINGLELINE | DT_CENTER | DT_VCENTER | DT_NOPREFIX );
	}

	// サブメニューの矢印
	RECT subMenuRect = rItemRect;
	subMenuRect.left = subMenuRect.right - GetSubMenuColumnWidth();
	if( pItem->hasSubMenu ){
		::DrawText( hdc, SYMBOL_SUB_MENU, 1, &subMenuRect, DT_SINGLELINE | DT_CENTER | DT_VCENTER | DT_NOPREFIX );
	}

	// 名前とキーの表示
	std::wstring name;
	std::wstring keyText;
	SplitMenuLabel( pItem->label, &name, &keyText );
	::SelectObject( hdc, m_menuFont );
	RECT textRect = rItemRect;
	textRect.left += GetCheckColumnWidth();
	textRect.right -= GetSubMenuColumnWidth();
	const UINT prefixFlag = isAccessKeyHidden ? DT_HIDEPREFIX : 0;
	::DrawText( hdc, name.c_str(), (int)name.size(), &textRect, DT_SINGLELINE | DT_LEFT | DT_VCENTER | prefixFlag );
	if( !keyText.empty() ){
		::DrawText( hdc, keyText.c_str(), (int)keyText.size(), &textRect, DT_SINGLELINE | DT_RIGHT | DT_VCENTER | DT_NOPREFIX );
	}

	::SelectObject( hdc, oldFont );
	::SetTextColor( hdc, oldTextColor );
	::SetBkMode( hdc, oldBackMode );

	if( pItem->hasSubMenu ){
		::ExcludeClipRect( hdc, subMenuRect.left, subMenuRect.top, subMenuRect.right, subMenuRect.bottom );
	}
}

/*!
 * DarkPopupMenu::OnMenuChar - 押された文字キーで選ぶ項目を返す
 *
 * 保持している項目の文字列を、アクセスキー (なければ名前の先頭の文字) と照合する (FindMenuItemByKey())。
 * 保持していない項目 (セパレータ、オーナーウィンドウが描画する項目) は照合しない。
 *
 *	@return WM_MENUCHAR の戻り値 (MNC_EXECUTE / MNC_SELECT と項目の位置、または MNC_IGNORE)
 */
LRESULT DarkPopupMenu::OnMenuChar(
	WCHAR	character,	//!< [in] 押された文字
	HMENU	menu		//!< [in] 表示中のメニュー
) const
{
	std::vector<std::wstring> labels;
	int currentIndex = -1;
	const int itemCount = ::GetMenuItemCount( menu );
	for( int i = 0; i < itemCount; i++ ){
		MENUITEMINFO info = { sizeof( info ) };
		info.fMask = MIIM_FTYPE | MIIM_DATA | MIIM_STATE;
		const Item* pItem = NULL;
		if( ::GetMenuItemInfo( menu, i, TRUE, &info ) ){
			if( 0 != ( info.fState & MFS_HILITE ) ){
				currentIndex = i;
			}
			if( 0 != ( info.fType & MFT_OWNERDRAW ) ){
				pItem = FindItem( info.dwItemData );
			}
		}
		labels.push_back( ( NULL != pItem ) ? pItem->label : std::wstring() );
	}

	int foundIndex = 0;
	switch( FindMenuItemByKey( labels, character, currentIndex, &foundIndex ) ){
	case MENU_CHAR_RESULT_TYPE__EXECUTE:
		return MAKELRESULT( foundIndex, MNC_EXECUTE );
	case MENU_CHAR_RESULT_TYPE__SELECT:
		return MAKELRESULT( foundIndex, MNC_SELECT );
	default:
		return MAKELRESULT( 0, MNC_IGNORE );
	}
}

/*!
 * DarkPopupMenu::OwnerSubclassProc - メニューの表示中の、オーナーウィンドウのサブクラスプロシージャ
 *
 * 保持している項目の WM_MEASUREITEM / WM_DRAWITEM を処理し、それ以外の項目は元のプロシージャに渡す。
 * WM_MENUCHAR は、元のプロシージャが項目を選ばなかった場合だけ、保持している項目と照合する。
 * WM_ENTERIDLE で、開いているメニューのウィンドウの枠を暗くする。
 *
 *	@return メッセージの処理結果
 */
LRESULT CALLBACK DarkPopupMenu::OwnerSubclassProc(
	HWND		hwnd,			//!< [in] オーナーウィンドウ
	UINT		message,		//!< [in] メッセージ
	WPARAM		wParam,			//!< [in] パラメータ
	LPARAM		lParam,			//!< [in] パラメータ
	UINT_PTR	subclassId,		//!< [in] サブクラスの ID (DarkPopupMenu のアドレス)
	DWORD_PTR	refData			//!< [in] DarkPopupMenu のアドレス
)
{
	const DarkPopupMenu* pSelf = (const DarkPopupMenu*)refData;
	switch( message ){
	case WM_MEASUREITEM:
		{
			MEASUREITEMSTRUCT* pMeasureItem = (MEASUREITEMSTRUCT*)lParam;
			if( ODT_MENU == pMeasureItem->CtlType && NULL != pSelf->FindItem( pMeasureItem->itemData ) ){
				pSelf->MeasureItem( pMeasureItem );
				return TRUE;
			}
		}
		break;
	case WM_DRAWITEM:
		{
			const DRAWITEMSTRUCT* pDrawItem = (const DRAWITEMSTRUCT*)lParam;
			if( ODT_MENU == pDrawItem->CtlType && NULL != pSelf->FindItem( pDrawItem->itemData ) ){
				pSelf->DrawItem( pDrawItem );
				return TRUE;
			}
		}
		break;
	case WM_MENUCHAR:
		{
			const LRESULT ownerResult = ::DefSubclassProc( hwnd, message, wParam, lParam );
			if( MNC_IGNORE != HIWORD( ownerResult ) ){
				return ownerResult;
			}
			return pSelf->OnMenuChar( (WCHAR)LOWORD( wParam ), (HMENU)lParam );
		}
	case WM_ENTERIDLE:
		if( MSGF_MENU == wParam ){
			CDarkMode::ApplyMenuWindowBorder( (HWND)lParam );
		}
		break;
	case WM_NCDESTROY:
		::RemoveWindowSubclass( hwnd, OwnerSubclassProc, subclassId );
		break;
	}
	return ::DefSubclassProc( hwnd, message, wParam, lParam );
}
