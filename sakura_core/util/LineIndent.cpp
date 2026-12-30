/*!
 *	@file
 *	@brief	行のインデントを 1 段深く、または 1 段浅くするための、書き換えの内容の計算
 *
 * すべての行を書き換える内容を先に求め、文書の書き換えは呼び出し元 (CViewCommander::ApplyLineEdits) で行う。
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

#include "util/LineIndent.h"

/*!
 * GetUnindentLength - インデントを 1 段浅くするために、行の先頭から削除する文字数を返す
 *
 * 最大でタブ幅と同じ数の半角空白を数える。その範囲に TAB がある場合は、最初の TAB までとする
 *
 *	@return 削除する文字数 (削除できる空白がない場合は 0)
 */
static size_t GetUnindentLength(
	const std::wstring& rLine,	//!< [in] 行 (改行を除く)
	size_t tabWidth				//!< [in] タブ幅 (半角文字の数。1 以上)
)
{
	size_t length = 0;
	while( length < tabWidth && length < rLine.size() ){
		if( L'\t' == rLine[length] ){
			return length + 1;
		}
		if( L' ' != rLine[length] ){
			break;
		}
		length++;
	}
	return length;
}

/*!
 * CreateLineIndentEdits - 行のインデントを 1 段深くするための、各行の書き換えの内容を求める
 *
 * 各行の先頭に、1 段分の文字列を挿入する。
 * 対象の行が 2 行以上の場合、空の行には挿入しない
 *
 *	@return 書き換えの内容 (行の順。書き換えない行は含まない)
 */
std::vector<LineEdit> CreateLineIndentEdits(
	const std::vector<std::wstring>& rLines,	//!< [in] 対象の行 (改行を除く)
	const std::wstring& rIndentText				//!< [in] 1 段分の文字列 (TAB、またはタブ幅と同じ数の半角空白)
)
{
	std::vector<LineEdit> edits;
	for( size_t i = 0; i < rLines.size(); i++ ){
		if( rLines[i].empty() && 1 < rLines.size() ){
			continue;	// 行末に不要な空白を作らない
		}
		const LineEdit insertion = { i, 0, 0, rIndentText };
		edits.push_back( insertion );
	}
	return edits;
}

/*!
 * CreateLineUnindentEdits - 行のインデントを 1 段浅くするための、各行の書き換えの内容を求める
 *
 * 各行の先頭から、最大でタブ幅と同じ数の半角空白を削除する。
 * その範囲に TAB がある場合は、最初の TAB までを削除する
 *
 *	@return 書き換えの内容 (行の順。書き換えない行は含まない)
 */
std::vector<LineEdit> CreateLineUnindentEdits(
	const std::vector<std::wstring>& rLines,	//!< [in] 対象の行 (改行を除く)
	size_t tabWidth								//!< [in] タブ幅 (半角文字の数。1 以上)
)
{
	std::vector<LineEdit> edits;
	for( size_t i = 0; i < rLines.size(); i++ ){
		const size_t length = GetUnindentLength( rLines[i], tabWidth );
		if( 0 < length ){
			const LineEdit deletion = { i, 0, length, L"" };
			edits.push_back( deletion );
		}
	}
	return edits;
}
