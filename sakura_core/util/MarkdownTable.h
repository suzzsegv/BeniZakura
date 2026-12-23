/*!
 *	@file
 *	@brief	列の幅を揃えた Markdown の表の作成
 *
 * 見出しと行ごとの項目から、Markdown の表の文字列を作る。
 * テキストのまま見た場合にも表が崩れないように、項目の後ろに空白を補って列の幅を揃え、
 * 区切り行の罫線を、列の中の最も長い項目より長くする。
 *
 * プリコンパイル済みヘッダー (StdAfx.h) は使用しない (単体テストからも単独でビルドするため)。
 *
 *	@author	Claude Opus 5.6
 *	@date	2026/12/23 新規作成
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

#ifndef SAKURA_MARKDOWNTABLE_H_
#define SAKURA_MARKDOWNTABLE_H_

#include <string>
#include <vector>

//! 文字列の表示幅 (半角文字の数) を返す関数
typedef int (*DisplayWidthFunction)( const std::wstring& rText );

// 列の幅を揃えた Markdown の表の文字列を作る
std::wstring CreateMarkdownTableText(
	const std::vector<std::wstring>& rHeaders,
	const std::vector<std::vector<std::wstring>>& rRows,
	DisplayWidthFunction pGetDisplayWidth,
	const std::wstring& rEndOfLine
);

#endif /* SAKURA_MARKDOWNTABLE_H_ */
