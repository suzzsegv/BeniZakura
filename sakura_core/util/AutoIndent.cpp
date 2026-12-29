/*!
 *	@file
 *	@brief	自動インデントで次の行に引き継ぐ、先頭の空白の長さの計算
 *
 * タイプ別設定の値は、呼び出し元 (CViewCommander) が引数で渡す。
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

#include "util/AutoIndent.h"

/*!
 * IsSurrogatePair - 指定位置の 2 文字が、サロゲートペアかを返す
 *
 *	@return true: サロゲートペアである / false: サロゲートペアではない
 */
static bool IsSurrogatePair(
	const std::wstring& rText,	//!< [in] 調べる文字列
	size_t position				//!< [in] 調べる位置 (先頭からの文字数)
)
{
	return position + 1 < rText.size()
		&& 0xd800 <= rText[position] && rText[position] <= 0xdbff
		&& 0xdc00 <= rText[position + 1] && rText[position + 1] <= 0xdfff;
}

/*!
 * GetAutoIndentLength - 自動インデントで次の行に引き継ぐ、先頭の空白の文字数を返す
 *
 * TAB、半角空白、追加の対象文字が、先頭から続く部分の長さを求める。
 * サロゲートペアの文字は、2 文字分をまとめて 1 つの文字として調べる
 *
 *	@return 引き継ぐ部分の文字数
 */
size_t GetAutoIndentLength(
	const std::wstring& rText,					//!< [in] 調べる文字列 (行の先頭から、改行する位置まで)
	const std::wstring& rAdditionalCharacters,	//!< [in] インデントとして扱う、追加の対象文字 (ない場合は空)
	bool isFullWidthSpaceIncluded				//!< [in] 全角空白を対象に含めるか
)
{
	size_t length = 0;
	while( length < rText.size() ){
		const wchar_t character = rText[length];
		const size_t characterLength = IsSurrogatePair( rText, length ) ? 2 : 1;
		const bool isIndentCharacter = L'\t' == character || L' ' == character
			|| ( isFullWidthSpaceIncluded && L'\u3000' == character )
			|| std::wstring::npos != rAdditionalCharacters.find( rText.substr( length, characterLength ) );
		if( !isIndentCharacter ){
			break;
		}
		length += characterLength;
	}
	return length;
}
