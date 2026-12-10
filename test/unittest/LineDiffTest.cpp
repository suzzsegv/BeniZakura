/*!
 *	@file
 *	@brief	LineDiff (行単位の差分) の単体テスト
 *
 * 文字列を改行 (CR+LF・LF・CR) を含めた行に分けられること、変更前と変更後の行から変更ブロックを
 * 正しく求められること (離れた 2 か所の変更、行の挿入だけ・削除だけ、改行コードの違いを含む)、
 * 変更ブロックが行の範囲に収まるかを正しく判定できることを確認する。大きな変更 (変更の行数に上限がない) と、
 * ランダムな入力での最短の変更 (最長共通部分列と一致する行の数が同じ) も確認する。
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

#include <Windows.h>
#include "CppUnitTest.h"
#include "util/LineDiff.h"
#include <algorithm>
#include <string>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace BeniZakuraUnitTest
{
	/*!
	 * CheckBlock - 変更ブロックが期待どおりか確認する
	 */
	static void CheckBlock(
		const ChangedLineBlock&	rBlock,			//!< [in] 確認する変更ブロック
		size_t					beforeStart,	//!< [in] 期待する変更前の最初の行
		size_t					beforeCount,	//!< [in] 期待する変更前の行数
		size_t					afterStart,		//!< [in] 期待する変更後の最初の行
		size_t					afterCount		//!< [in] 期待する変更後の行数
	)
	{
		Assert::AreEqual( beforeStart, rBlock.beforeStart );
		Assert::AreEqual( beforeCount, rBlock.beforeCount );
		Assert::AreEqual( afterStart, rBlock.afterStart );
		Assert::AreEqual( afterCount, rBlock.afterCount );
	}

	/*!
	 * MakeBlock - 変更ブロックを作る
	 *
	 *	@return 変更ブロック
	 */
	static ChangedLineBlock MakeBlock(
		size_t	beforeStart,	//!< [in] 変更前の最初の行
		size_t	beforeCount		//!< [in] 変更前の行数
	)
	{
		ChangedLineBlock block = { beforeStart, beforeCount, 0, 0 };
		return block;
	}

	/*!
	 * MakeNumberedLines - 番号付きの行を作る
	 *
	 *	@return 行の一覧 ("<prefix><番号>\n" を count 行)
	 */
	static std::vector<std::wstring> MakeNumberedLines(
		const wchar_t*	pPrefix,	//!< [in] 行の先頭の文字列
		int				count		//!< [in] 行数
	)
	{
		std::vector<std::wstring> lines;
		for( int i = 0; i < count; i++ ){
			lines.push_back( pPrefix + std::to_wstring( i ) + L"\n" );
		}
		return lines;
	}

	/*!
	 * ApplyBlocks - 変更前の行に変更ブロックを当てはめ、変更後の行を組み立てる
	 *
	 *	@return 組み立てた行の一覧
	 */
	static std::vector<std::wstring> ApplyBlocks(
		const std::vector<std::wstring>&		rBefore,	//!< [in] 変更前の行
		const std::vector<std::wstring>&		rAfter,		//!< [in] 変更後の行
		const std::vector<ChangedLineBlock>&	rBlocks		//!< [in] 変更ブロック
	)
	{
		std::vector<std::wstring> result;
		size_t beforeLine = 0;
		for( size_t i = 0; i < rBlocks.size(); i++ ){
			while( beforeLine < rBlocks[i].beforeStart ){
				result.push_back( rBefore[beforeLine++] );
			}
			for( size_t j = 0; j < rBlocks[i].afterCount; j++ ){
				result.push_back( rAfter[rBlocks[i].afterStart + j] );
			}
			beforeLine += rBlocks[i].beforeCount;
		}
		while( beforeLine < rBefore.size() ){
			result.push_back( rBefore[beforeLine++] );
		}
		return result;
	}

	/*!
	 * GetLcsLength - 最長共通部分列の長さを、表を使う方法で求める (比べる結果の確認用)
	 *
	 *	@return 最長共通部分列の長さ
	 */
	static size_t GetLcsLength(
		const std::vector<std::wstring>&	rBefore,	//!< [in] 変更前の行
		const std::vector<std::wstring>&	rAfter		//!< [in] 変更後の行
	)
	{
		std::vector<std::vector<size_t>> table( rBefore.size() + 1, std::vector<size_t>( rAfter.size() + 1, 0 ) );
		for( size_t i = 1; i <= rBefore.size(); i++ ){
			for( size_t j = 1; j <= rAfter.size(); j++ ){
				table[i][j] = ( rBefore[i - 1] == rAfter[j - 1] ) ? table[i - 1][j - 1] + 1 : ( std::max )( table[i - 1][j], table[i][j - 1] );
			}
		}
		return table[rBefore.size()][rAfter.size()];
	}

	/*!
	 * CheckBlocksAreMinimal - 変更ブロックが、変更後の行を正しく組み立て、一致する行の数が最長共通部分列と同じか確認する
	 */
	static void CheckBlocksAreMinimal(
		const std::vector<std::wstring>&		rBefore,	//!< [in] 変更前の行
		const std::vector<std::wstring>&		rAfter,		//!< [in] 変更後の行
		const std::vector<ChangedLineBlock>&	rBlocks		//!< [in] 変更ブロック
	)
	{
		Assert::IsTrue( rAfter == ApplyBlocks( rBefore, rAfter, rBlocks ) );
		size_t changedCount = 0;
		for( size_t i = 0; i < rBlocks.size(); i++ ){
			changedCount += rBlocks[i].beforeCount;
		}
		Assert::AreEqual( GetLcsLength( rBefore, rAfter ), rBefore.size() - changedCount );
	}

	TEST_CLASS( LineDiffTest )
	{
	public:
		//! CR+LF・LF・CR で区切り、各行に改行を含める。最後の行は改行がない場合がある
		TEST_METHOD( SplitLinesEol )
		{
			const std::vector<std::wstring> lines = SplitLines( L"a\r\nb\nc\rd" );
			Assert::AreEqual( (size_t)4, lines.size() );
			Assert::AreEqual( std::wstring( L"a\r\n" ), lines[0] );
			Assert::AreEqual( std::wstring( L"b\n" ), lines[1] );
			Assert::AreEqual( std::wstring( L"c\r" ), lines[2] );
			Assert::AreEqual( std::wstring( L"d" ), lines[3] );
		}

		//! 最後の行に改行がある場合と、空の文字列
		TEST_METHOD( SplitLinesEdge )
		{
			const std::vector<std::wstring> lines = SplitLines( L"a\n\n" );
			Assert::AreEqual( (size_t)2, lines.size() );
			Assert::AreEqual( std::wstring( L"a\n" ), lines[0] );
			Assert::AreEqual( std::wstring( L"\n" ), lines[1] );
			Assert::IsTrue( SplitLines( L"" ).empty() );
		}

		//! 同じ行は変更ブロックなし
		TEST_METHOD( BlocksSame )
		{
			const std::vector<std::wstring> lines = { L"a\n", L"b\n" };
			Assert::IsTrue( FindChangedLineBlocks( lines, lines ).empty() );
			Assert::IsTrue( FindChangedLineBlocks( std::vector<std::wstring>(), std::vector<std::wstring>() ).empty() );
		}

		//! 1 行の変更・複数行の変更
		TEST_METHOD( BlocksChange )
		{
			std::vector<ChangedLineBlock> blocks = FindChangedLineBlocks( { L"a\n", L"b\n", L"c\n" }, { L"a\n", L"X\n", L"c\n" } );
			Assert::AreEqual( (size_t)1, blocks.size() );
			CheckBlock( blocks[0], 1, 1, 1, 1 );

			blocks = FindChangedLineBlocks( { L"a\n", L"b\n", L"c\n", L"d\n" }, { L"a\n", L"X\n", L"Y\n", L"Z\n", L"d\n" } );
			Assert::AreEqual( (size_t)1, blocks.size() );
			CheckBlock( blocks[0], 1, 2, 1, 3 );
		}

		//! 行の挿入だけ・削除だけ・空からの挿入
		TEST_METHOD( BlocksInsertDelete )
		{
			std::vector<ChangedLineBlock> blocks = FindChangedLineBlocks( { L"a\n", L"c\n" }, { L"a\n", L"b\n", L"c\n" } );
			Assert::AreEqual( (size_t)1, blocks.size() );
			CheckBlock( blocks[0], 1, 0, 1, 1 );

			blocks = FindChangedLineBlocks( { L"a\n", L"b\n", L"c\n" }, { L"a\n", L"c\n" } );
			Assert::AreEqual( (size_t)1, blocks.size() );
			CheckBlock( blocks[0], 1, 1, 1, 0 );

			blocks = FindChangedLineBlocks( std::vector<std::wstring>(), { L"a\n" } );
			Assert::AreEqual( (size_t)1, blocks.size() );
			CheckBlock( blocks[0], 0, 0, 0, 1 );
		}

		//! 離れた 2 か所の変更は、2 つの変更ブロックになる (関数の宣言の整形と、閉じ括弧の後ろの空行の削除)
		TEST_METHOD( BlocksSeparated )
		{
			const std::vector<std::wstring> before = {
				L"f(\n", L"\tA\ta,\n", L"\tB\tb\n", L")\n", L"{\n", L"x\n", L"}\n", L"\n", L"\n", L"\n", L"g\n" };
			const std::vector<std::wstring> after = {
				L"f(\n", L"\tA a,\n", L"\tB b)\n", L"{\n", L"x\n", L"}\n", L"\n", L"g\n" };
			const std::vector<ChangedLineBlock> blocks = FindChangedLineBlocks( before, after );
			Assert::AreEqual( (size_t)2, blocks.size() );
			CheckBlock( blocks[0], 1, 3, 1, 2 );
			CheckBlock( blocks[1], 7, 2, 6, 0 );
		}

		//! 改行コードだけの違いも変更とする
		TEST_METHOD( BlocksEol )
		{
			const std::vector<ChangedLineBlock> blocks = FindChangedLineBlocks( { L"a\r\n", L"b\r\n" }, { L"a\n", L"b\r\n" } );
			Assert::AreEqual( (size_t)1, blocks.size() );
			CheckBlock( blocks[0], 0, 1, 0, 1 );
		}

		//! 数千行がすべて異なる場合も、1 つの変更ブロックになる (変更の行数に上限がない)
		TEST_METHOD( BlocksLargeAllChanged )
		{
			const std::vector<ChangedLineBlock> blocks = FindChangedLineBlocks( MakeNumberedLines( L"a", 3000 ), MakeNumberedLines( L"b", 3000 ) );
			Assert::AreEqual( (size_t)1, blocks.size() );
			CheckBlock( blocks[0], 0, 3000, 0, 3000 );
		}

		//! 数千行の変更と、離れた 1 か所の変更は、別の変更ブロックになる
		TEST_METHOD( BlocksLargeAndSeparated )
		{
			std::vector<std::wstring> before = MakeNumberedLines( L"x", 2500 );
			std::vector<std::wstring> after = MakeNumberedLines( L"y", 2500 );
			const std::vector<std::wstring> common = MakeNumberedLines( L"same", 100 );
			before.insert( before.end(), common.begin(), common.end() );
			after.insert( after.end(), common.begin(), common.end() );
			before.push_back( L"last\n" );
			after.push_back( L"LAST\n" );
			const std::vector<ChangedLineBlock> blocks = FindChangedLineBlocks( before, after );
			Assert::AreEqual( (size_t)2, blocks.size() );
			CheckBlock( blocks[0], 0, 2500, 0, 2500 );
			CheckBlock( blocks[1], 2600, 1, 2600, 1 );
		}

		//! 一致する行と異なる行が交互に続く入力 (範囲を何度も分ける) でも、異なる行ごとの変更ブロックになる
		TEST_METHOD( BlocksAlternating )
		{
			std::vector<std::wstring> before;
			std::vector<std::wstring> after;
			for( int i = 0; i < 500; i++ ){
				before.push_back( L"same" + std::to_wstring( i ) + L"\n" );
				after.push_back( L"same" + std::to_wstring( i ) + L"\n" );
				before.push_back( L"old" + std::to_wstring( i ) + L"\n" );
				after.push_back( L"new" + std::to_wstring( i ) + L"\n" );
			}
			const std::vector<ChangedLineBlock> blocks = FindChangedLineBlocks( before, after );
			Assert::AreEqual( (size_t)500, blocks.size() );
			for( size_t i = 0; i < blocks.size(); i++ ){
				CheckBlock( blocks[i], i * 2 + 1, 1, i * 2 + 1, 1 );
			}
		}

		//! ハッシュ値が等しく文字列が異なる行は、異なる行として扱う
		TEST_METHOD( BlocksHashCollision )
		{
			const std::vector<std::wstring> before = { L"a\n", L"b\n", L"c\n" };
			const std::vector<std::wstring> after = { L"a\n", L"X\n", L"c\n" };
			const std::vector<size_t> zeroHashes( 3, 0 );	// すべての行のハッシュ値を同じにする
			const std::vector<ChangedLineBlock> blocks = FindChangedLineBlocksWithHashes( before, after, zeroHashes, zeroHashes );
			Assert::AreEqual( (size_t)1, blocks.size() );
			CheckBlock( blocks[0], 1, 1, 1, 1 );
		}

		//! ランダムな入力で、変更後の行を正しく組み立てられ、一致する行の数が最長共通部分列と同じになる (最短の変更)
		TEST_METHOD( BlocksRandomMinimal )
		{
			unsigned int seed = 12345;
			const wchar_t* const LINE_KINDS[] = { L"a\n", L"b\n", L"c\n", L"\n" };
			for( int trial = 0; trial < 300; trial++ ){
				std::vector<std::wstring> before;
				std::vector<std::wstring> after;
				seed = seed * 1103515245 + 12345;
				const int beforeCount = (int)( ( seed >> 16 ) % 25 );
				seed = seed * 1103515245 + 12345;
				const int afterCount = (int)( ( seed >> 16 ) % 25 );
				for( int i = 0; i < beforeCount; i++ ){
					seed = seed * 1103515245 + 12345;
					before.push_back( LINE_KINDS[( seed >> 16 ) % 4] );
				}
				for( int i = 0; i < afterCount; i++ ){
					seed = seed * 1103515245 + 12345;
					after.push_back( LINE_KINDS[( seed >> 16 ) % 4] );
				}
				CheckBlocksAreMinimal( before, after, FindChangedLineBlocks( before, after ) );
			}
		}

		//! 1 万行のうち半分の行が異なる、大きな変更 (処理の時間の目安。テストの実行時間で確認する)
		TEST_METHOD( BlocksLargePerformance )
		{
			std::vector<std::wstring> before;
			std::vector<std::wstring> after;
			for( int i = 0; i < 10000; i++ ){
				before.push_back( std::to_wstring( i ) + L"\n" );
				after.push_back( ( 0 == i % 2 ) ? std::to_wstring( i ) + L"\n" : L"changed" + std::to_wstring( i ) + L"\n" );
			}
			const std::vector<ChangedLineBlock> blocks = FindChangedLineBlocks( before, after );
			Assert::AreEqual( (size_t)5000, blocks.size() );
			Assert::IsTrue( after == ApplyBlocks( before, after, blocks ) );
		}

		//! 変更前の行がすべて範囲の中にある場合だけ、収まるとする
		TEST_METHOD( InRange )
		{
			Assert::IsTrue( IsChangedLineBlockInRange( MakeBlock( 46, 6 ), 45, 53 ) );
			Assert::IsTrue( IsChangedLineBlockInRange( MakeBlock( 45, 9 ), 45, 53 ) );		// 範囲と同じ
			Assert::IsTrue( IsChangedLineBlockInRange( MakeBlock( 53, 1 ), 45, 53 ) );		// 範囲の最後の行
			Assert::IsFalse( IsChangedLineBlockInRange( MakeBlock( 52, 3 ), 45, 53 ) );	// 範囲の次の行を含む
			Assert::IsFalse( IsChangedLineBlockInRange( MakeBlock( 44, 2 ), 45, 53 ) );	// 範囲の前の行を含む
			Assert::IsFalse( IsChangedLineBlockInRange( MakeBlock( 686, 2 ), 45, 53 ) );	// 離れた行
		}

		//! 行の挿入だけの場合は、範囲の先頭の行から範囲の次の行までの位置なら、収まるとする
		TEST_METHOD( InRangeInsert )
		{
			Assert::IsTrue( IsChangedLineBlockInRange( MakeBlock( 45, 0 ), 45, 53 ) );
			Assert::IsTrue( IsChangedLineBlockInRange( MakeBlock( 50, 0 ), 45, 53 ) );
			Assert::IsTrue( IsChangedLineBlockInRange( MakeBlock( 54, 0 ), 45, 53 ) );
			Assert::IsFalse( IsChangedLineBlockInRange( MakeBlock( 55, 0 ), 45, 53 ) );
			Assert::IsFalse( IsChangedLineBlockInRange( MakeBlock( 44, 0 ), 45, 53 ) );
		}
	};
}
