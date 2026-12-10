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

#include "util/LineDiff.h"
#include <algorithm>
#include <functional>
#include <utility>

namespace {

//! 比べる行 (変更前と変更後の行と、そのハッシュ値)
class LineComparer
{
public:
	/*!
	 * LineComparer::LineComparer - 比べる行とハッシュ値を設定する
	 */
	LineComparer(
		const std::vector<std::wstring>&	rBeforeLines,	//!< [in] 変更前の行
		const std::vector<std::wstring>&	rAfterLines,	//!< [in] 変更後の行
		const std::vector<size_t>&			rBeforeHashes,	//!< [in] 変更前の行のハッシュ値
		const std::vector<size_t>&			rAfterHashes	//!< [in] 変更後の行のハッシュ値
	)
	: m_rBeforeLines( rBeforeLines )
	, m_rAfterLines( rAfterLines )
	, m_rBeforeHashes( rBeforeHashes )
	, m_rAfterHashes( rAfterHashes )
	{
	}

	/*!
	 * LineComparer::IsEqual - 変更前の行と変更後の行が等しいか調べる
	 *
	 * ハッシュ値が等しい場合だけ、文字列を比べる。
	 *
	 *	@return true: 等しい / false: 異なる
	 */
	bool IsEqual(
		int		beforeLine,		//!< [in] 変更前の行 (0 から数える)
		int		afterLine		//!< [in] 変更後の行 (0 から数える)
	) const
	{
		return m_rBeforeHashes[beforeLine] == m_rAfterHashes[afterLine]
			&& m_rBeforeLines[beforeLine] == m_rAfterLines[afterLine];
	}

private:
	LineComparer& operator=( const LineComparer& );	// 代入禁止

	const std::vector<std::wstring>&	m_rBeforeLines;		//!< 変更前の行
	const std::vector<std::wstring>&	m_rAfterLines;		//!< 変更後の行
	const std::vector<size_t>&			m_rBeforeHashes;	//!< 変更前の行のハッシュ値
	const std::vector<size_t>&			m_rAfterHashes;		//!< 変更後の行のハッシュ値
};

//! 比べる範囲 (変更前の行 [left, right) と、変更後の行 [top, bottom))
struct CompareRange {
	int		left;		//!< 変更前の最初の行
	int		top;		//!< 変更後の最初の行
	int		right;		//!< 変更前の最後の行の次
	int		bottom;		//!< 変更後の最後の行の次
};

//! 編集の経路の点 (変更前の位置, 変更後の位置)
typedef std::pair<int, int> PathPoint;

/*!
 * FindMiddleSnake - 範囲の中央の一致する行の並び (中央のスネーク) を求める
 *
 * 範囲の先頭から進める探索と、末尾から戻る探索を、変更の行数を 1 ずつ増やしながら交互に進め、
 * 2 つが重なったところにある、一致する行の並びの始点と終点を返す。始点の直後に 1 回だけ、挿入または削除を含むことがある。
 * 保持するのは、それぞれの探索の到達位置の配列 2 本だけである (範囲の行数に比例するメモリ)。
 */
static void FindMiddleSnake(
	const LineComparer&		rComparer,	//!< [in] 比べる行
	const CompareRange&		rRange,		//!< [in] 比べる範囲 (変更前・変更後の両方に行がある)
	PathPoint*				pStart,		//!< [out] 並びの始点
	PathPoint*				pEnd		//!< [out] 並びの終点
)
{
	const int width = rRange.right - rRange.left;
	const int height = rRange.bottom - rRange.top;
	const int delta = width - height;
	const bool isOdd = ( 0 != ( delta & 1 ) );
	const int maxDistance = ( width + height + 1 ) / 2;
	const int offset = maxDistance + 1;
	std::vector<int> forward( 2 * maxDistance + 3, 0 );		// 対角線 k ごとの、先頭からの探索の到達位置 (変更前の位置)
	std::vector<int> backward( 2 * maxDistance + 3, 0 );	// 対角線 c ごとの、末尾からの探索の到達位置 (変更後の位置)
	forward[offset + 1] = rRange.left;
	backward[offset + 1] = rRange.bottom;

	for( int d = 0; d <= maxDistance; d++ ){
		// 先頭から進める
		for( int k = d; -d <= k; k -= 2 ){
			const int c = k - delta;
			int previousX;
			int x;
			if( k == -d || ( k != d && forward[offset + k - 1] < forward[offset + k + 1] ) ){
				previousX = x = forward[offset + k + 1];		// 変更後の行の挿入
			}else{
				previousX = forward[offset + k - 1];			// 変更前の行の削除
				x = previousX + 1;
			}
			int y = rRange.top + ( x - rRange.left ) - k;
			const int previousY = ( 0 == d || x != previousX ) ? y : y - 1;
			while( x < rRange.right && y < rRange.bottom && rComparer.IsEqual( x, y ) ){
				x++;
				y++;
			}
			forward[offset + k] = x;
			if( isOdd && -( d - 1 ) <= c && c <= d - 1 && backward[offset + c] <= y ){
				*pStart = PathPoint( previousX, previousY );
				*pEnd = PathPoint( x, y );
				return;
			}
		}
		// 末尾から戻る
		for( int c = d; -d <= c; c -= 2 ){
			const int k = c + delta;
			int previousY;
			int y;
			if( c == -d || ( c != d && backward[offset + c - 1] > backward[offset + c + 1] ) ){
				previousY = y = backward[offset + c + 1];		// 変更前の行の削除 (逆向き)
			}else{
				previousY = backward[offset + c - 1];			// 変更後の行の挿入 (逆向き)
				y = previousY - 1;
			}
			int x = rRange.left + ( y - rRange.top ) + k;
			const int previousX = ( 0 == d || y != previousY ) ? x : x + 1;
			while( rRange.left < x && rRange.top < y && rComparer.IsEqual( x - 1, y - 1 ) ){
				x--;
				y--;
			}
			backward[offset + c] = y;
			if( !isOdd && -d <= k && k <= d && x <= forward[offset + k] ){
				*pStart = PathPoint( x, y );
				*pEnd = PathPoint( previousX, previousY );
				return;
			}
		}
	}
	// ここには来ない (変更の行数が maxDistance 以内で、必ず重なる)
	*pStart = PathPoint( rRange.left, rRange.top );
	*pEnd = PathPoint( rRange.left, rRange.top );
}

/*!
 * FindMatchedLines - 一致させる行の組を、上の行から順に求める
 *
 * 範囲を中央の一致する行の並び (FindMiddleSnake) で前と後ろに分けることを、「これから比べる範囲」の一覧が
 * 空になるまで繰り返す (関数の再帰は使わない)。分けた点を並べた編集の経路をたどり、斜めに進む部分を一致させる行の組とする。
 */
static void FindMatchedLines(
	const LineComparer&						rComparer,	//!< [in] 比べる行
	const CompareRange&						rRange,		//!< [in] 比べる範囲
	std::vector<std::pair<size_t, size_t>>*	pMatches	//!< [out] 一致させる行の組 (変更前の行, 変更後の行)
)
{
	// 範囲を分けた点 (編集の経路が通る点) を集める
	std::vector<PathPoint> points;
	points.push_back( PathPoint( rRange.left, rRange.top ) );
	points.push_back( PathPoint( rRange.right, rRange.bottom ) );
	std::vector<CompareRange> pendingRanges;
	pendingRanges.push_back( rRange );
	while( !pendingRanges.empty() ){
		const CompareRange range = pendingRanges.back();
		pendingRanges.pop_back();
		if( range.left == range.right || range.top == range.bottom ){
			continue;	// 行の挿入だけ・削除だけ (経路はまっすぐ)
		}
		PathPoint start;
		PathPoint end;
		FindMiddleSnake( rComparer, range, &start, &end );
		points.push_back( start );
		points.push_back( end );
		const CompareRange headRange = { range.left, range.top, start.first, start.second };
		const CompareRange tailRange = { end.first, end.second, range.right, range.bottom };
		pendingRanges.push_back( headRange );
		pendingRanges.push_back( tailRange );
	}
	std::sort( points.begin(), points.end() );
	points.erase( std::unique( points.begin(), points.end() ), points.end() );

	// 経路をたどり、斜めに進む部分 (行が等しい部分) を一致させる行の組とする
	for( size_t i = 0; i + 1 < points.size(); i++ ){
		int x = points[i].first;
		int y = points[i].second;
		const int endX = points[i + 1].first;
		const int endY = points[i + 1].second;
		while( x < endX || y < endY ){
			if( x < endX && y < endY && rComparer.IsEqual( x, y ) ){
				pMatches->push_back( std::make_pair( (size_t)x, (size_t)y ) );
				x++;
				y++;
			}else if( endY - y < endX - x ){
				x++;	// 変更前の行の削除
			}else{
				y++;	// 変更後の行の挿入
			}
		}
	}
}

} // namespace

/*!
 * SplitLines - 文字列を、改行を含めた行に分ける
 *
 * 改行は CR+LF・LF・CR のいずれも区切りとし、各行の末尾に改行を含める。最後の行は改行がない場合がある。
 *
 *	@return 行の一覧 (空の文字列の場合は空)
 */
std::vector<std::wstring> SplitLines(
	const std::wstring&	rText		//!< [in] 文字列
)
{
	std::vector<std::wstring> lines;
	size_t lineStart = 0;
	for( size_t i = 0; i < rText.size(); i++ ){
		if( L'\r' == rText[i] ){
			if( i + 1 < rText.size() && L'\n' == rText[i + 1] ){
				i++;	// CR+LF
			}
		}else if( L'\n' != rText[i] ){
			continue;
		}
		lines.push_back( rText.substr( lineStart, i + 1 - lineStart ) );
		lineStart = i + 1;
	}
	if( lineStart < rText.size() ){
		lines.push_back( rText.substr( lineStart ) );
	}
	return lines;
}

/*!
 * FindChangedLineBlocks - 変更前と変更後の行を比べ、変更ブロックを返す
 *
 * 一致する行が最も多くなるように対応させ (最長共通部分列。Myers の差分のアルゴリズムの、メモリを行数に
 * 比例する量に抑えた方法)、対応しない行の連続を変更ブロックとして、上の行から順に返す。
 * 行は改行を含めて比べる (改行コードの違いも変更とする)。変更の行数に上限はない。
 *
 *	@return 変更ブロックの一覧 (変更がない場合は空)
 */
std::vector<ChangedLineBlock> FindChangedLineBlocks(
	const std::vector<std::wstring>&	rBeforeLines,	//!< [in] 変更前の行
	const std::vector<std::wstring>&	rAfterLines		//!< [in] 変更後の行
)
{
	std::hash<std::wstring> hasher;
	std::vector<size_t> beforeHashes( rBeforeLines.size() );
	std::vector<size_t> afterHashes( rAfterLines.size() );
	for( size_t i = 0; i < rBeforeLines.size(); i++ ){
		beforeHashes[i] = hasher( rBeforeLines[i] );
	}
	for( size_t i = 0; i < rAfterLines.size(); i++ ){
		afterHashes[i] = hasher( rAfterLines[i] );
	}
	return FindChangedLineBlocksWithHashes( rBeforeLines, rAfterLines, beforeHashes, afterHashes );
}

/*!
 * FindChangedLineBlocksWithHashes - 行のハッシュ値を指定して、変更前と変更後の行を比べ、変更ブロックを返す
 *
 * FindChangedLineBlocks() の処理の本体。ハッシュ値が等しい行だけ文字列を比べる。
 * 先頭と末尾の一致する行を除いてから、残りを比べる。単体テストでは、ハッシュ値を差し替えて、
 * ハッシュ値が等しく文字列が異なる行を、異なる行として扱うことを確かめる。
 *
 *	@return 変更ブロックの一覧 (変更がない場合は空)
 */
std::vector<ChangedLineBlock> FindChangedLineBlocksWithHashes(
	const std::vector<std::wstring>&	rBeforeLines,	//!< [in] 変更前の行
	const std::vector<std::wstring>&	rAfterLines,	//!< [in] 変更後の行
	const std::vector<size_t>&			rBeforeHashes,	//!< [in] 変更前の行のハッシュ値 (rBeforeLines と同じ数)
	const std::vector<size_t>&			rAfterHashes	//!< [in] 変更後の行のハッシュ値 (rAfterLines と同じ数)
)
{
	std::vector<ChangedLineBlock> blocks;
	const LineComparer comparer( rBeforeLines, rAfterLines, rBeforeHashes, rAfterHashes );

	// 先頭と末尾の一致する行を除く
	int prefix = 0;
	while( prefix < (int)rBeforeLines.size() && prefix < (int)rAfterLines.size() && comparer.IsEqual( prefix, prefix ) ){
		prefix++;
	}
	int beforeEnd = (int)rBeforeLines.size();
	int afterEnd = (int)rAfterLines.size();
	while( prefix < beforeEnd && prefix < afterEnd && comparer.IsEqual( beforeEnd - 1, afterEnd - 1 ) ){
		beforeEnd--;
		afterEnd--;
	}
	if( prefix == beforeEnd && prefix == afterEnd ){
		return blocks;
	}

	std::vector<std::pair<size_t, size_t>> matches;
	const CompareRange range = { prefix, prefix, beforeEnd, afterEnd };
	FindMatchedLines( comparer, range, &matches );

	// 一致させる行の間を、変更ブロックにする
	size_t beforeLine = (size_t)prefix;
	size_t afterLine = (size_t)prefix;
	matches.push_back( std::make_pair( (size_t)beforeEnd, (size_t)afterEnd ) );	// 番兵 (比べた範囲の終わり)
	for( size_t i = 0; i < matches.size(); i++ ){
		if( beforeLine < matches[i].first || afterLine < matches[i].second ){
			ChangedLineBlock block = { beforeLine, matches[i].first - beforeLine, afterLine, matches[i].second - afterLine };
			blocks.push_back( block );
		}
		beforeLine = matches[i].first + 1;
		afterLine = matches[i].second + 1;
	}
	return blocks;
}

/*!
 * IsChangedLineBlockInRange - 変更ブロックが、指定した行の範囲の中に収まるか調べる
 *
 * 変更前の行がすべて範囲の中にある場合に、収まるとする。行の挿入だけの変更ブロックは、
 * 挿入する位置が範囲の先頭の行から、範囲の次の行までの場合に、収まるとする。
 *
 *	@return true: 収まる / false: 範囲の外の行を含む
 */
bool IsChangedLineBlockInRange(
	const ChangedLineBlock&	rBlock,			//!< [in] 変更ブロック
	size_t					firstLine,		//!< [in] 範囲の最初の行 (0 から数える)
	size_t					lastLine		//!< [in] 範囲の最後の行 (0 から数える)
)
{
	if( 0 == rBlock.beforeCount ){
		return firstLine <= rBlock.beforeStart && rBlock.beforeStart <= lastLine + 1;
	}
	return firstLine <= rBlock.beforeStart && rBlock.beforeStart + rBlock.beforeCount - 1 <= lastLine;
}
