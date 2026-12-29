/*!
 *	@file
 *	@brief	行コメントの切り替えで、文書を書き換える内容の計算
 *
 * すべての行を書き換える内容を先に求め、文書の書き換えは呼び出し元 (CViewCommander::Command_ToggleLineComment) で行う。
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

#include "util/LineCommentToggle.h"

/*!
 * GetIndentLength - 行の先頭に続く、半角空白と TAB の文字数を返す
 *
 *	@return 半角空白と TAB の文字数
 */
static size_t GetIndentLength(
	const std::wstring& rLine	//!< [in] 行 (改行を除く)
)
{
	const size_t length = rLine.find_first_not_of( L" \t" );
	return ( std::wstring::npos == length ) ? rLine.size() : length;
}

/*!
 * ToLowerAscii - 半角英字の大文字を、小文字に変換する
 *
 *	@return 変換した文字 (半角英字の大文字以外は、そのまま)
 */
static wchar_t ToLowerAscii(
	wchar_t character	//!< [in] 変換する文字
)
{
	return ( L'A' <= character && character <= L'Z' ) ? (wchar_t)( character - L'A' + L'a' ) : character;
}

/*!
 * StartsWithMarker - 行の指定位置から、コメント記号が始まるかを返す
 *
 * 半角英字の大文字と小文字は区別しない
 *
 *	@return true: コメント記号が始まる / false: 始まらない
 */
static bool StartsWithMarker(
	const std::wstring&	rLine,		//!< [in] 行 (改行を除く)
	size_t				position,	//!< [in] 調べる位置 (行の先頭からの文字数)
	const std::wstring&	rMarker		//!< [in] コメント記号
)
{
	if( rLine.size() - position < rMarker.size() ){
		return false;
	}
	for( size_t i = 0; i < rMarker.size(); i++ ){
		if( ToLowerAscii( rLine[position + i] ) != ToLowerAscii( rMarker[i] ) ){
			return false;
		}
	}
	return true;
}

/*!
 * GetMarkerLength - 行の指定位置から始まるコメント記号の文字数を返す
 *
 * 複数のコメント記号が一致する場合は、最も長いものの文字数を返す
 *
 *	@return コメント記号の文字数 (コメント記号がない場合は 0)
 */
static size_t GetMarkerLength(
	const std::wstring&					rLine,				//!< [in] 行 (改行を除く)
	size_t								position,			//!< [in] 調べる位置 (行の先頭からの文字数)
	const std::vector<std::wstring>&	rCommentMarkers		//!< [in] コメント記号
)
{
	size_t length = 0;
	for( const std::wstring& rMarker : rCommentMarkers ){
		if( length < rMarker.size() && StartsWithMarker( rLine, position, rMarker ) ){
			length = rMarker.size();
		}
	}
	return length;
}

/*!
 * GetCommonIndentLength - 対象の行のインデントで、先頭から共通する部分の文字数を返す
 *
 *	@return 共通する部分の文字数
 */
static size_t GetCommonIndentLength(
	const std::vector<std::wstring>&	rLines,			//!< [in] 行 (改行を除く)
	const std::vector<size_t>&			rLineIndexes	//!< [in] 対象の行の番号 (1 つ以上)
)
{
	const std::wstring& rFirstLine = rLines[rLineIndexes.front()];
	size_t commonLength = GetIndentLength( rFirstLine );
	for( size_t lineIndex : rLineIndexes ){
		const std::wstring& rLine = rLines[lineIndex];
		size_t length = 0;
		while( length < commonLength && length < rLine.size() && rLine[length] == rFirstLine[length] ){
			length++;
		}
		commonLength = length;
	}
	return commonLength;
}

/*!
 * CreateLineCommentEdits - 行コメントを切り替えるための、各行の書き換えの内容を求める
 *
 * 空白だけの行を除くすべての行が行コメントなら、コメント記号と直後の半角空白 1 つを削除する。
 * それ以外は、インデントの共通する部分の直後に、最初のコメント記号と半角空白 1 つを挿入する。
 * すべてが空白だけの行の場合は、すべての行に挿入する
 *
 *	@return 書き換えの内容 (行の順。書き換えない行は含まない)
 */
std::vector<LineCommentEdit> CreateLineCommentEdits(
	const std::vector<std::wstring>& rLines,			//!< [in] 対象の行 (改行を除く)
	const std::vector<std::wstring>& rCommentMarkers	//!< [in] コメント記号 (1 つ以上。最初のものを挿入に使う)
)
{
	std::vector<LineCommentEdit> deletions;
	std::vector<size_t> nonBlankLineIndexes;
	for( size_t i = 0; i < rLines.size(); i++ ){
		const std::wstring& rLine = rLines[i];
		const size_t indentLength = GetIndentLength( rLine );
		if( rLine.size() == indentLength ){
			continue;	// 空白だけの行
		}
		nonBlankLineIndexes.push_back( i );
		const size_t markerLength = GetMarkerLength( rLine, indentLength, rCommentMarkers );
		if( 0 < markerLength ){
			const size_t markerEnd = indentLength + markerLength;
			const bool hasSpace = markerEnd < rLine.size() && L' ' == rLine[markerEnd];
			const LineCommentEdit deletion = { i, indentLength, markerLength + ( hasSpace ? 1 : 0 ), L"" };
			deletions.push_back( deletion );
		}
	}
	if( !nonBlankLineIndexes.empty() && deletions.size() == nonBlankLineIndexes.size() ){
		return deletions;
	}

	std::vector<size_t> targetLineIndexes = nonBlankLineIndexes;
	if( targetLineIndexes.empty() ){
		// すべてが空白だけの行の場合は、すべての行に付ける
		for( size_t i = 0; i < rLines.size(); i++ ){
			targetLineIndexes.push_back( i );
		}
	}
	std::vector<LineCommentEdit> insertions;
	if( targetLineIndexes.empty() ){
		return insertions;
	}
	const size_t position = GetCommonIndentLength( rLines, targetLineIndexes );
	for( size_t lineIndex : targetLineIndexes ){
		const LineCommentEdit insertion = { lineIndex, position, 0, rCommentMarkers.front() + L" " };
		insertions.push_back( insertion );
	}
	return insertions;
}

/*!
 * GetPositionAfterEdit - 書き換えの後の、同じ文字の位置を返す
 *
 * 削除した文字列の中の位置は、削除した位置にする
 *
 *	@return 書き換えの後の位置 (行の先頭からの文字数)
 */
size_t GetPositionAfterEdit(
	size_t position,				//!< [in] 書き換えの前の位置 (行の先頭からの文字数)
	const LineCommentEdit& rEdit,	//!< [in] その行の書き換えの内容
	bool isInsertedTextBefore		//!< [in] 挿入する位置と同じ場合に、挿入した文字列の後ろの位置にするか
)
{
	if( position < rEdit.position || ( position == rEdit.position && !isInsertedTextBefore ) ){
		return position;
	}
	if( position < rEdit.position + rEdit.deletedLength ){
		return rEdit.position + rEdit.insertedText.size();
	}
	return position - rEdit.deletedLength + rEdit.insertedText.size();
}
