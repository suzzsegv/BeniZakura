/*!
 *	@file
 *	@brief	行の移動で、文書を書き換える内容の計算
 *
 * 移動の後の並び順と文字列を求める。文書の書き換えは、呼び出し元 (CViewCommander::Command_MoveLines) で行う。
 *
 * プリコンパイル済みヘッダー (StdAfx.h) は使用しない (単体テストからも単独でビルドするため)。
 *
 *	@author	Claude Opus 5.6
 *	@date	2026/12/29 新規作成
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

#include "util/LineMove.h"
#include <algorithm>

/*!
 * GetLineOrderAfterMove - 行を移動した後の、行の並び順を返す
 *
 * 対象の行と、入れ替わる隣の行を合わせた範囲について求める。
 * 上に移動する場合は最初の行を最後に、下に移動する場合は最後の行を最初に移す
 *
 *	@return 移動の後の並び順 (各要素は、移動の前の範囲の中での番号。0 から数える)
 */
std::vector<size_t> GetLineOrderAfterMove(
	size_t lineCount,				//!< [in] 範囲の行の数 (隣の行を含む。2 以上)
	LineMoveDirection direction		//!< [in] 対象の行を移動する方向
)
{
	std::vector<size_t> lineOrder;
	for( size_t i = 0; i < lineCount; i++ ){
		lineOrder.push_back( i );
	}
	if( LINE_MOVE_DIRECTION__UP == direction ){
		std::rotate( lineOrder.begin(), lineOrder.begin() + 1, lineOrder.end() );
	}else{
		std::rotate( lineOrder.begin(), lineOrder.end() - 1, lineOrder.end() );
	}
	return lineOrder;
}

/*!
 * CreateMovedLinesText - 行を移動した後の、範囲全体の文字列を作る
 *
 * 行の文字列だけを入れ替え、改行は元の位置から動かさない。
 * 返す文字列には、最後の行の改行を含めない
 *
 *	@return 移動の後の文字列
 */
std::wstring CreateMovedLinesText(
	const std::vector<std::wstring>& rLines,		//!< [in] 範囲の行 (隣の行を含む。改行を除く)
	const std::vector<std::wstring>& rLineEndings,	//!< [in] 各行の改行 (rLines と同じ数。改行がない行は空)
	LineMoveDirection direction						//!< [in] 対象の行を移動する方向
)
{
	const std::vector<size_t> lineOrder = GetLineOrderAfterMove( rLines.size(), direction );
	std::wstring text;
	for( size_t i = 0; i < lineOrder.size(); i++ ){
		if( 0 < i ){
			text += rLineEndings[i - 1];
		}
		text += rLines[lineOrder[i]];
	}
	return text;
}
