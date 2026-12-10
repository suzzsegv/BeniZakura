/*!
 *	@file
 *	@brief	行単位の差分 (変更ブロックの計算と、範囲の判定)
 *
 * 変更前と変更後の行を比べ、一致する行が最も多くなるように対応させて (Myers の差分のアルゴリズムの、
 * メモリを行数に比例する量に抑えた方法)、対応しない行の連続 (変更ブロック) を求める。
 * 変更ブロックが指定した行の範囲に収まるかも判定する。「整形 (clang-format)」で、選択範囲の行の中の変更だけを反映するために使う。
 *
 * プリコンパイル済みヘッダー (StdAfx.h) は使用しない (単体テストからも単独でビルドするため)。
 *
 *	@author	Claude Opus 5.5
 *	@date	2026/12/09 新規作成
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

#ifndef SAKURA_LINEDIFF_H_
#define SAKURA_LINEDIFF_H_

#include <string>
#include <vector>

//! 変更ブロック (変更前の行と変更後の行の、連続して異なる部分)
struct ChangedLineBlock {
	size_t	beforeStart;	//!< 変更前の最初の行 (0 から数える)
	size_t	beforeCount;	//!< 変更前の行数 (0 なら行の挿入だけ)
	size_t	afterStart;		//!< 変更後の最初の行 (0 から数える)
	size_t	afterCount;		//!< 変更後の行数 (0 なら行の削除だけ)
};

std::vector<std::wstring> SplitLines( const std::wstring& rText );	// 文字列を、改行を含めた行に分ける
std::vector<ChangedLineBlock> FindChangedLineBlocks( const std::vector<std::wstring>& rBeforeLines, const std::vector<std::wstring>& rAfterLines );	// 変更前と変更後の行を比べ、変更ブロックを返す
std::vector<ChangedLineBlock> FindChangedLineBlocksWithHashes( const std::vector<std::wstring>& rBeforeLines, const std::vector<std::wstring>& rAfterLines, const std::vector<size_t>& rBeforeHashes, const std::vector<size_t>& rAfterHashes );	// 行のハッシュ値を指定して、変更ブロックを返す
bool IsChangedLineBlockInRange( const ChangedLineBlock& rBlock, size_t firstLine, size_t lastLine );	// 変更ブロックが、指定した行の範囲の中に収まるか調べる

#endif /* SAKURA_LINEDIFF_H_ */
