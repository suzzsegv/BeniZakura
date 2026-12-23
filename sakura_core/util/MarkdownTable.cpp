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

#include "util/MarkdownTable.h"

/*!
 * EscapeCellText - 項目の文字列の中の '|' を "\|" に置き換える
 *
 * '|' をそのまま出力すると、列の区切りとして扱われるため
 *
 *	@return 置き換えた文字列
 */
static std::wstring EscapeCellText(
	const std::wstring& rText	//!< [in] 項目の文字列
)
{
	std::wstring escapedText;
	for( size_t i = 0; i < rText.size(); i++ ){
		if( L'|' == rText[i] ){
			escapedText += L'\\';
		}
		escapedText += rText[i];
	}
	return escapedText;
}

/*!
 * CreateRowText - 表の 1 行の文字列を作る
 *
 * 項目の前後に半角空白を 1 つずつ入れ、列の幅に足りない分の半角空白を後ろに補う
 *
 *	@return 1 行の文字列 (改行は付けない)
 */
static std::wstring CreateRowText(
	const std::vector<std::wstring>& rCells,	//!< [in] 1 行の項目 (EscapeCellText() で置き換えたもの)
	const std::vector<int>& rColumnWidths,		//!< [in] 列の幅 (半角文字の数)
	DisplayWidthFunction pGetDisplayWidth		//!< [in] 文字列の表示幅を返す関数
)
{
	std::wstring rowText = L"|";
	for( size_t i = 0; i < rCells.size(); i++ ){
		rowText += L' ';
		rowText += rCells[i];
		rowText.append( rColumnWidths[i] - pGetDisplayWidth( rCells[i] ), L' ' );
		rowText += L" |";
	}
	return rowText;
}

/*!
 * CreateMarkdownTableText - 列の幅を揃えた Markdown の表の文字列を作る
 *
 * 各列の幅を、見出しを含む最も長い文字列に合わせ、短い文字列の後ろに空白を補う。
 * 区切り行の罫線は、列の幅より半角 2 文字分長くする。文字列の中の '|' は "\|" にする。
 * 各行の項目の数は、見出しの数と同じにすること
 *
 *	@return 表の文字列 (最後の行にも改行を付ける)
 */
std::wstring CreateMarkdownTableText(
	const std::vector<std::wstring>& rHeaders,				//!< [in] 見出し
	const std::vector<std::vector<std::wstring>>& rRows,	//!< [in] 行ごとの項目
	DisplayWidthFunction pGetDisplayWidth,					//!< [in] 文字列の表示幅を返す関数
	const std::wstring& rEndOfLine							//!< [in] 改行の文字列
)
{
	// 見出しを先頭にして、すべての行の項目を置き換える
	std::vector<std::vector<std::wstring>> escapedRows;
	escapedRows.push_back( rHeaders );
	escapedRows.insert( escapedRows.end(), rRows.begin(), rRows.end() );

	// 列の幅を求める
	std::vector<int> columnWidths( rHeaders.size(), 0 );
	for( size_t rowIndex = 0; rowIndex < escapedRows.size(); rowIndex++ ){
		for( size_t i = 0; i < escapedRows[rowIndex].size(); i++ ){
			std::wstring& rCell = escapedRows[rowIndex][i];
			rCell = EscapeCellText( rCell );
			const int width = pGetDisplayWidth( rCell );
			if( columnWidths[i] < width ){
				columnWidths[i] = width;
			}
		}
	}

	std::wstring tableText;
	for( size_t rowIndex = 0; rowIndex < escapedRows.size(); rowIndex++ ){
		tableText += CreateRowText( escapedRows[rowIndex], columnWidths, pGetDisplayWidth );
		tableText += rEndOfLine;
		if( 0 == rowIndex ){
			// 見出しの次に区切り行を出力する (項目の前後の空白の分も '-' にする)
			tableText += L'|';
			for( size_t i = 0; i < columnWidths.size(); i++ ){
				tableText.append( columnWidths[i] + 2, L'-' );
				tableText += L'|';
			}
			tableText += rEndOfLine;
		}
	}
	return tableText;
}
