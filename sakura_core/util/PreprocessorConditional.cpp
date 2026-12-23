/*!
 *	@file
 *	@brief	C 言語のプリプロセッサの条件分岐の指令の判定
 *
 * 仕様の概要は PreprocessorConditional.h を参照。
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

#include <wchar.h>
#include "util/PreprocessorConditional.h"

//! 条件指令の語と種類の対応
struct PreprocessorConditionalWord {
	const wchar_t* pWord;				//!< '#' を除いた語
	PreprocessorConditionalType type;	//!< 種類
};

static const PreprocessorConditionalWord g_preprocessorConditionalWords[] = {
	{ L"if",		PREPROCESSOR_CONDITIONAL_TYPE__BEGIN },
	{ L"ifdef",		PREPROCESSOR_CONDITIONAL_TYPE__BEGIN },
	{ L"ifndef",	PREPROCESSOR_CONDITIONAL_TYPE__BEGIN },
	{ L"elif",		PREPROCESSOR_CONDITIONAL_TYPE__MIDDLE },
	{ L"elifdef",	PREPROCESSOR_CONDITIONAL_TYPE__MIDDLE },
	{ L"elifndef",	PREPROCESSOR_CONDITIONAL_TYPE__MIDDLE },
	{ L"else",		PREPROCESSOR_CONDITIONAL_TYPE__MIDDLE },
	{ L"endif",		PREPROCESSOR_CONDITIONAL_TYPE__END },
};

/*!
 * SkipBlank - 半角空白とタブを読み飛ばす
 *
 *	@return 半角空白とタブではない最初の位置。ない場合は length
 */
static int SkipBlank(
	const wchar_t* pLine,	//!< [in] 1 行の文字列
	int length,				//!< [in] pLine の文字数
	int position			//!< [in] 読み飛ばしを始める位置
)
{
	while( position < length && ( pLine[position] == L' ' || pLine[position] == L'\t' ) ){
		position++;
	}
	return position;
}

/*!
 * IsWordCharacter - 語を構成する文字 (英数字と '_') かどうかを返す
 *
 *	@return true: 語を構成する文字である / false: 語を構成する文字ではない
 */
static bool IsWordCharacter(
	wchar_t character	//!< [in] 文字
)
{
	return ( L'a' <= character && character <= L'z' )
		|| ( L'A' <= character && character <= L'Z' )
		|| ( L'0' <= character && character <= L'9' )
		|| character == L'_';
}

/*!
 * ParsePreprocessorConditional - 1 行の文字列から条件指令を取り出す
 *
 * 行頭と '#' の間、'#' と語の間の半角空白とタブは読み飛ばす
 *
 *	@return 条件指令の種類と位置。条件指令ではない場合は、種類が PREPROCESSOR_CONDITIONAL_TYPE__NONE になる
 */
PreprocessorConditional ParsePreprocessorConditional(
	const wchar_t* pLine,	//!< [in] 1 行の文字列
	int length				//!< [in] pLine の文字数
)
{
	PreprocessorConditional conditional = { PREPROCESSOR_CONDITIONAL_TYPE__NONE, 0, 0 };

	const int start = SkipBlank( pLine, length, 0 );
	if( start >= length || pLine[start] != L'#' ){
		return conditional;
	}

	const int wordStart = SkipBlank( pLine, length, start + 1 );
	int wordEnd = wordStart;
	while( wordEnd < length && IsWordCharacter( pLine[wordEnd] ) ){
		wordEnd++;
	}

	const size_t wordLength = wordEnd - wordStart;
	for( const PreprocessorConditionalWord& rCandidate : g_preprocessorConditionalWords ){
		if( wcslen( rCandidate.pWord ) == wordLength
		 && wcsncmp( &pLine[wordStart], rCandidate.pWord, wordLength ) == 0
		){
			conditional.type = rCandidate.type;
			conditional.start = start;
			conditional.end = wordEnd;
			break;
		}
	}
	return conditional;
}

/*!
 * PreprocessorConditionalMatcher::PreprocessorConditionalMatcher - 起点の条件指令とたどる向きを設定する
 */
PreprocessorConditionalMatcher::PreprocessorConditionalMatcher(
	PreprocessorConditionalType startType,	//!< [in] 起点の条件指令の種類
	PreprocessorSearchDirection direction	//!< [in] たどる向き
)
	: openingType( direction == PREPROCESSOR_SEARCH_DIRECTION__FORWARD ? PREPROCESSOR_CONDITIONAL_TYPE__BEGIN : PREPROCESSOR_CONDITIONAL_TYPE__END )
	, closingType( direction == PREPROCESSOR_SEARCH_DIRECTION__FORWARD ? PREPROCESSOR_CONDITIONAL_TYPE__END : PREPROCESSOR_CONDITIONAL_TYPE__BEGIN )
	, nestLevel( 0 )
	, hasReachedEnd( startType == closingType )
{
}

/*!
 * PreprocessorConditionalMatcher::MatchNext - 次に見つかった条件指令が、起点と同じ組かを判定する
 *
 * 内側の入れ子の条件指令は、深さを数えて読み飛ばす
 *
 *	@return true: 起点と同じ組である / false: 同じ組ではない
 */
bool PreprocessorConditionalMatcher::MatchNext(
	PreprocessorConditionalType type	//!< [in] 見つかった条件指令の種類
)
{
	if( hasReachedEnd || type == PREPROCESSOR_CONDITIONAL_TYPE__NONE ){
		return false;
	}
	if( type == openingType ){
		nestLevel++;
		return false;
	}
	if( nestLevel > 0 ){
		if( type == closingType ){
			nestLevel--;
		}
		return false;
	}
	if( type == closingType ){
		hasReachedEnd = true;
	}
	return true;
}

/*!
 * PreprocessorConditionalMatcher::IsFinished - 組の端に達したかを返す
 *
 *	@return true: 端に達した (これ以上たどる必要がない) / false: 端に達していない
 */
bool PreprocessorConditionalMatcher::IsFinished() const
{
	return hasReachedEnd;
}
