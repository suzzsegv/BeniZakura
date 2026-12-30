/*!
 *	@file
 *	@brief	行のインデントを 1 段深く、または 1 段浅くするための、書き換えの内容の計算
 *
 * 深くする場合は、各行の先頭に 1 段分の文字列を挿入する。
 * 浅くする場合は、各行の先頭から、1 段分までの空白を削除する。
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

#ifndef SAKURA_LINEINDENT_H_
#define SAKURA_LINEINDENT_H_

#include "util/LineEdit.h"
#include <string>
#include <vector>

// 行のインデントを 1 段深くするための、各行の書き換えの内容を求める
std::vector<LineEdit> CreateLineIndentEdits( const std::vector<std::wstring>& rLines, const std::wstring& rIndentText );

// 行のインデントを 1 段浅くするための、各行の書き換えの内容を求める
std::vector<LineEdit> CreateLineUnindentEdits( const std::vector<std::wstring>& rLines, size_t tabWidth );

#endif /* SAKURA_LINEINDENT_H_ */
