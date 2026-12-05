/*!
 *	@file
 *	@brief	メニューの項目の文字列から、文字キーで選ぶ項目を判定する
 *
 * メニューの表示中に文字キーを押したときに選ぶ項目を、項目の文字列から判定する。
 * アクセスキー ('&' の次の文字) を持つ項目はその文字で、持たない項目は名前の先頭の文字で照合する。
 * 一致する項目が 1 つなら実行、複数なら現在の項目の次の一致する項目を選ぶ。
 *
 * プリコンパイル済みヘッダー (StdAfx.h) は使用しない (単体テストからも単独でビルドするため)。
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

#ifndef SAKURA_MENULABEL_H_
#define SAKURA_MENULABEL_H_

#include <Windows.h>
#include <string>
#include <vector>

//! 文字キーで選ぶ項目の判定結果
enum MenuCharResultType {
	MENU_CHAR_RESULT_TYPE__NONE,		//!< 一致する項目がない
	MENU_CHAR_RESULT_TYPE__EXECUTE,		//!< 一致する項目が 1 つ (その項目を実行する)
	MENU_CHAR_RESULT_TYPE__SELECT,		//!< 一致する項目が複数 (次の項目を選ぶ)
};

WCHAR GetMenuAccessKey( const std::wstring& rLabel );	// メニューの項目の文字列から、アクセスキーの文字を返す
WCHAR GetMenuSelectKey( const std::wstring& rLabel );	// メニューの項目を文字キーで選ぶときに照合する文字を返す
MenuCharResultType FindMenuItemByKey( const std::vector<std::wstring>& rLabels, WCHAR key, int currentIndex, int* pFoundIndex );	// 押された文字キーで選ぶ項目を求める

#endif /* SAKURA_MENULABEL_H_ */
