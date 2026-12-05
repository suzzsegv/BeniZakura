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

#ifndef SAKURA_DARKPOPUPMENU_H_
#define SAKURA_DARKPOPUPMENU_H_

#include <Windows.h>
#include <memory>
#include <string>
#include <vector>

//! ポップアップメニューを、ダークモードのときに暗い配色で表示する (TrackPopupMenu() を呼ぶ間だけ使う)
class DarkPopupMenu
{
public:
	DarkPopupMenu( HMENU menu, HWND ownerWindow );
	~DarkPopupMenu();

private:
	//! DarkPopupMenu がオーナードローにした項目の情報
	struct Item {
		std::wstring	label;			//!< 項目の文字列 (アクセスキーの '&' を含む)
		bool			isRadioCheck;	//!< ラジオのチェックの項目か
		bool			hasSubMenu;		//!< サブメニューを持つか
	};

	DarkPopupMenu( const DarkPopupMenu& );				// コピー禁止
	DarkPopupMenu& operator=( const DarkPopupMenu& );	// コピー禁止

	void ConvertItems( HMENU menu );	// メニューとサブメニューの文字列の項目をオーナードローにする
	const Item* FindItem( ULONG_PTR itemData ) const;	// 項目のデータが、保持している項目か調べる
	void MeasureItem( MEASUREITEMSTRUCT* pMeasureItem ) const;	// 項目の大きさを求める
	void DrawItem( const DRAWITEMSTRUCT* pDrawItem ) const;		// 項目を描画する
	LRESULT OnMenuChar( WCHAR character, HMENU menu ) const;	// 押された文字キーで選ぶ項目を返す

	static LRESULT CALLBACK OwnerSubclassProc( HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR subclassId, DWORD_PTR refData );

	HMENU	m_menu;				//!< 表示するポップアップメニュー
	HWND	m_ownerWindow;		//!< オーナーウィンドウ
	bool	m_isEnabled;		//!< ダークモードの処理を行ったか
	HFONT	m_menuFont;			//!< 項目の文字のフォント
	HFONT	m_symbolFont;		//!< チェック・矢印の記号のフォント (Marlett)
	std::vector<std::unique_ptr<Item>>	m_items;	//!< オーナードローにした項目
};

#endif /* SAKURA_DARKPOPUPMENU_H_ */
