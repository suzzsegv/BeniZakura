/*!
 *	@file
 *	@brief	C 言語のプリプロセッサの条件分岐の指令の判定
 *
 * 1 行の文字列が、#if・#else・#endif などの条件分岐の指令 (条件指令) かどうかを判定する。
 * また、ある条件指令から前後にたどり、同じ組の (対応する) 条件指令を見分ける。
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

#ifndef SAKURA_PREPROCESSORCONDITIONAL_H_
#define SAKURA_PREPROCESSORCONDITIONAL_H_

//! 条件指令の種類
enum PreprocessorConditionalType {
	PREPROCESSOR_CONDITIONAL_TYPE__NONE,	//!< 条件指令ではない
	PREPROCESSOR_CONDITIONAL_TYPE__BEGIN,	//!< #if, #ifdef, #ifndef
	PREPROCESSOR_CONDITIONAL_TYPE__MIDDLE,	//!< #elif, #elifdef, #elifndef, #else
	PREPROCESSOR_CONDITIONAL_TYPE__END		//!< #endif
};

//! 1 行の中の条件指令
struct PreprocessorConditional {
	PreprocessorConditionalType type;	//!< 種類
	int start;							//!< '#' の位置 (行の先頭からの文字数)
	int end;							//!< 語の末尾の次の位置 (行の先頭からの文字数)
};

// 1 行の文字列から条件指令を取り出す
PreprocessorConditional ParsePreprocessorConditional( const wchar_t* pLine, int length );

//! 条件指令をたどる向き
enum PreprocessorSearchDirection {
	PREPROCESSOR_SEARCH_DIRECTION__FORWARD,		//!< ファイルの末尾に向かう
	PREPROCESSOR_SEARCH_DIRECTION__BACKWARD		//!< ファイルの先頭に向かう
};

//! 起点の条件指令から一方向にたどり、同じ組の条件指令を見分ける
class PreprocessorConditionalMatcher {
public:
	PreprocessorConditionalMatcher( PreprocessorConditionalType startType, PreprocessorSearchDirection direction );

	bool MatchNext( PreprocessorConditionalType type );
	bool IsFinished() const;

private:
	PreprocessorConditionalType openingType;	//!< たどる向きで、内側の入れ子の始まりになる種類
	PreprocessorConditionalType closingType;	//!< たどる向きで、組の端になる種類
	int nestLevel;								//!< 内側の入れ子の深さ
	bool hasReachedEnd;							//!< 組の端に達したか
};

#endif /* SAKURA_PREPROCESSORCONDITIONAL_H_ */
