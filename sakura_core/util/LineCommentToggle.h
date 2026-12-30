/*!
 *	@file
 *	@brief	行コメントの切り替えで、文書を書き換える内容の計算
 *
 * 行の文字列とコメント記号から、コメント記号を付ける、または取り除くための、各行の書き換えの内容を求める。
 * 空白だけの行を除くすべての行が行コメントなら取り除き、それ以外は、すべての行に付ける。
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

#include "util/LineEdit.h"
#include <string>
#include <vector>

// 行コメントを切り替えるための、各行の書き換えの内容を求める
std::vector<LineEdit> CreateLineCommentEdits( const std::vector<std::wstring>& rLines, const std::vector<std::wstring>& rCommentMarkers );

#endif /* SAKURA_LINECOMMENTTOGGLE_H_ */
