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

#include "uiparts/MenuLabel.h"
#include <wctype.h>

/*!
 * GetMenuAccessKey - メニューの項目の文字列から、アクセスキーの文字を返す
 *
 * '&' の次の文字を大文字にして返す。"&&" は '&' の文字として扱い、アクセスキーとみなさない。
 *
 *	@return アクセスキーの文字 (大文字) / アクセスキーがない場合は L'\0'
 */
WCHAR GetMenuAccessKey(
	const std::wstring&	rLabel		//!< [in] メニューの項目の文字列
)
{
	for( size_t i = 0; i < rLabel.size(); i++ ){
		if( L'&' != rLabel[i] ){
			continue;
		}
		if( i + 1 >= rLabel.size() ){
			return L'\0';
		}
		if( L'&' == rLabel[i + 1] ){
			i++;	// "&&" は '&' の文字
			continue;
		}
		return (WCHAR)towupper( rLabel[i + 1] );
	}
	return L'\0';
}

/*!
 * GetMenuSelectKey - メニューの項目を文字キーで選ぶときに照合する文字を返す
 *
 * アクセスキーがあればその文字を、なければ表示する名前の先頭の文字 ("&&" は '&') を、大文字にして返す。
 *
 *	@return 照合する文字 (大文字) / 空の文字列の場合は L'\0'
 */
WCHAR GetMenuSelectKey(
	const std::wstring&	rLabel		//!< [in] メニューの項目の文字列
)
{
	const WCHAR accessKey = GetMenuAccessKey( rLabel );
	if( L'\0' != accessKey ){
		return accessKey;
	}
	if( rLabel.empty() ){
		return L'\0';
	}
	if( L'&' == rLabel[0] ){
		// アクセスキーがないので、"&&" (表示は '&') か、末尾の '&' (表示なし) のどちらか
		return ( 2 <= rLabel.size() && L'&' == rLabel[1] ) ? L'&' : L'\0';
	}
	return (WCHAR)towupper( rLabel[0] );
}

/*!
 * FindMenuItemByKey - 押された文字キーで選ぶ項目を求める
 *
 * 各項目の GetMenuSelectKey() と、押された文字を大文字・小文字を区別せずに照合する。
 * 一致する項目が複数ある場合は、現在選んでいる項目の次にある、一致する項目を返す (末尾の次は先頭)。
 *
 *	@return 判定結果
 */
MenuCharResultType FindMenuItemByKey(
	const std::vector<std::wstring>&	rLabels,		//!< [in] メニューの項目の文字列 (位置の順。セパレータは空の文字列)
	WCHAR								key,			//!< [in] 押された文字
	int									currentIndex,	//!< [in] 現在選んでいる項目の位置 (選んでいない場合は -1)
	int*								pFoundIndex		//!< [out] 選ぶ項目の位置
)
{
	const WCHAR upperKey = (WCHAR)towupper( key );
	if( L'\0' == upperKey ){
		return MENU_CHAR_RESULT_TYPE__NONE;
	}

	int firstIndex = -1;		// 一致する最初の項目
	int nextIndex = -1;			// 現在の項目の次にある、一致する最初の項目
	int matchCount = 0;
	for( int i = 0; i < (int)rLabels.size(); i++ ){
		if( GetMenuSelectKey( rLabels[i] ) != upperKey ){
			continue;
		}
		matchCount++;
		if( -1 == firstIndex ){
			firstIndex = i;
		}
		if( -1 == nextIndex && currentIndex < i ){
			nextIndex = i;
		}
	}

	if( 0 == matchCount ){
		return MENU_CHAR_RESULT_TYPE__NONE;
	}
	if( NULL != pFoundIndex ){
		*pFoundIndex = ( 1 == matchCount || -1 == nextIndex ) ? firstIndex : nextIndex;
	}
	return ( 1 == matchCount ) ? MENU_CHAR_RESULT_TYPE__EXECUTE : MENU_CHAR_RESULT_TYPE__SELECT;
}
