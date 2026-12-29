/*!
 *	@file
 *	@brief	LineMove (行の移動で、文書を書き換える内容の計算) の単体テスト
 *
 * 移動の後の並び順と、文字列を確認する。最後の行に改行がない場合、改行の種類が混在する場合、
 * 空の行を含む場合に、改行の位置が変わらないことも確認する。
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

#include <Windows.h>
#include "CppUnitTest.h"
#include "util/LineMove.h"
#include <string>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace BeniZakuraUnitTest
{
	/*!
	 * CheckLineOrder - 移動の後の並び順が、期待どおりか確認する
	 */
	static void CheckLineOrder(
		const std::vector<size_t>&	rExpected,	//!< [in] 期待する並び順
		LineMoveDirection			direction	//!< [in] 移動する方向
	)
	{
		Assert::IsTrue( rExpected == GetLineOrderAfterMove( rExpected.size(), direction ) );
	}

	TEST_CLASS( LineMoveTest )
	{
	public:
		// 上に移動する場合は、最初の行が最後になる
		TEST_METHOD( LineOrder_Up )
		{
			CheckLineOrder( { 1, 0 }, LINE_MOVE_DIRECTION__UP );
			CheckLineOrder( { 1, 2, 3, 0 }, LINE_MOVE_DIRECTION__UP );
		}

		// 下に移動する場合は、最後の行が最初になる
		TEST_METHOD( LineOrder_Down )
		{
			CheckLineOrder( { 1, 0 }, LINE_MOVE_DIRECTION__DOWN );
			CheckLineOrder( { 3, 0, 1, 2 }, LINE_MOVE_DIRECTION__DOWN );
		}

		// 1 行を移動すると、隣の行と入れ替わる。最後の行の改行は含まない
		TEST_METHOD( Text_SingleLine )
		{
			const std::vector<std::wstring> lines = { L"a", L"b" };
			const std::vector<std::wstring> lineEndings = { L"\r\n", L"\r\n" };
			Assert::AreEqual( std::wstring( L"b\r\na" ), CreateMovedLinesText( lines, lineEndings, LINE_MOVE_DIRECTION__UP ) );
			Assert::AreEqual( std::wstring( L"b\r\na" ), CreateMovedLinesText( lines, lineEndings, LINE_MOVE_DIRECTION__DOWN ) );
		}

		// 下に移動した後に上に移動すると、元の文字列に戻る
		TEST_METHOD( Text_DownThenUp )
		{
			const std::vector<std::wstring> lineEndings( 3, L"\r\n" );
			Assert::AreEqual( std::wstring( L"Close();\r\nRead();\r\nParse();" ),
				CreateMovedLinesText( { L"Read();", L"Parse();", L"Close();" }, lineEndings, LINE_MOVE_DIRECTION__DOWN ) );
			Assert::AreEqual( std::wstring( L"Read();\r\nParse();\r\nClose();" ),
				CreateMovedLinesText( { L"Close();", L"Read();", L"Parse();" }, lineEndings, LINE_MOVE_DIRECTION__UP ) );
		}

		// 最後の行に改行がない場合も、改行は行の間に残る
		TEST_METHOD( Text_NoLastLineEnding )
		{
			Assert::AreEqual( std::wstring( L"b\r\na" ),
				CreateMovedLinesText( { L"a", L"b" }, { L"\r\n", L"" }, LINE_MOVE_DIRECTION__UP ) );
		}

		// 改行の種類が混在する場合、改行は元の位置から動かない
		TEST_METHOD( Text_MixedLineEndings )
		{
			Assert::AreEqual( std::wstring( L"b\nc\r\na" ),
				CreateMovedLinesText( { L"a", L"b", L"c" }, { L"\n", L"\r\n", L"\r" }, LINE_MOVE_DIRECTION__UP ) );
			Assert::AreEqual( std::wstring( L"c\na\r\nb" ),
				CreateMovedLinesText( { L"a", L"b", L"c" }, { L"\n", L"\r\n", L"\r" }, LINE_MOVE_DIRECTION__DOWN ) );
		}

		// 空の行も、1 行として入れ替わる
		TEST_METHOD( Text_EmptyLine )
		{
			Assert::AreEqual( std::wstring( L"\r\na" ),
				CreateMovedLinesText( { L"a", L"" }, { L"\r\n", L"\r\n" }, LINE_MOVE_DIRECTION__DOWN ) );
			Assert::AreEqual( std::wstring( L"\r\n" ),
				CreateMovedLinesText( { L"", L"" }, { L"\r\n", L"\r\n" }, LINE_MOVE_DIRECTION__UP ) );
		}
	};
}
