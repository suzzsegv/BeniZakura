/*!
 *	@file
 *	@brief	行の移動で、文書を書き換える内容の計算
 *
 * 移動する行と、入れ替わる隣の 1 行を合わせた範囲について、移動の後の並び順と文字列を求める。
 * 行の文字列だけを入れ替え、改行は元の位置から動かさない。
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

#ifndef SAKURA_LINEMOVE_H_
#define SAKURA_LINEMOVE_H_

#include <string>
#include <vector>

//! 行を移動する方向
enum LineMoveDirection {
	LINE_MOVE_DIRECTION__UP,	//!< 上
	LINE_MOVE_DIRECTION__DOWN	//!< 下
};

// 行を移動した後の、行の並び順を返す
std::vector<size_t> GetLineOrderAfterMove( size_t lineCount, LineMoveDirection direction );

// 行を移動した後の、範囲全体の文字列を作る
std::wstring CreateMovedLinesText( const std::vector<std::wstring>& rLines, const std::vector<std::wstring>& rLineEndings, LineMoveDirection direction );

#endif /* SAKURA_LINEMOVE_H_ */
