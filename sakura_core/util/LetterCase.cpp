/*!
 *	@file
 *	@brief	半角英字の大文字と小文字の入れ替え
 *
 * 文書の書き換えは、呼び出し元 (CViewCommander::Command_ToggleLetterCase) で行う。
 *
 * プリコンパイル済みヘッダー (StdAfx.h) は使用しない (単体テストからも単独でビルドするため)。
 *
 *	@author	Claude Opus 5.6
 *	@date	2026/12/30 新規作成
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

#include "util/LetterCase.h"

/*!
 * ToggleLetterCase - 半角英字の、大文字と小文字を入れ替える
 *
 *	@return 入れ替えた文字 (半角英字以外は、そのまま)
 */
wchar_t ToggleLetterCase(
	wchar_t character	//!< [in] 変換する文字
)
{
	if( L'A' <= character && character <= L'Z' ){
		return (wchar_t)( character - L'A' + L'a' );
	}
	if( L'a' <= character && character <= L'z' ){
		return (wchar_t)( character - L'a' + L'A' );
	}
	return character;
}
