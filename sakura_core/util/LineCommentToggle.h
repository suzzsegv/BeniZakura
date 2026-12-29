/*!
 *	@file
 *	@brief	行コメントの切り替えで、文書を書き換える内容の計算
 *
 * 行の文字列とコメント記号から、コメント記号を付ける、または取り除くための、各行の書き換えの内容を求める。
 * 空白だけの行を除くすべての行が行コメントなら取り除き、それ以外は、すべての行に付ける。
 * また、書き換えの後の、同じ文字の位置を求める。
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

#ifndef SAKURA_LINECOMMENTTOGGLE_H_
#define SAKURA_LINECOMMENTTOGGLE_H_

#include <string>
#include <vector>

//! 1 行の書き換えの内容 (コメント記号の挿入または削除)
struct LineCommentEdit {
	size_t			lineIndex;		//!< 対象の行の中での番号 (0 から数える)
	size_t			position;		//!< 書き換える位置 (行の先頭からの文字数)
	size_t			deletedLength;	//!< 削除する文字数 (挿入の場合は 0)
	std::wstring	insertedText;	//!< 挿入する文字列 (削除の場合は空)
};

// 行コメントを切り替えるための、各行の書き換えの内容を求める
std::vector<LineCommentEdit> CreateLineCommentEdits( const std::vector<std::wstring>& rLines, const std::vector<std::wstring>& rCommentMarkers );

// 書き換えの後の、同じ文字の位置を返す
size_t GetPositionAfterEdit( size_t position, const LineCommentEdit& rEdit, bool isInsertedTextBefore );

#endif /* SAKURA_LINECOMMENTTOGGLE_H_ */
