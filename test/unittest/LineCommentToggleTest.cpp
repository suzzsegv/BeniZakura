/*!
 *	@file
 *	@brief	LineCommentToggle (行コメントの切り替えで、文書を書き換える内容の計算) の単体テスト
 *
 * コメント記号を付ける、または取り除く判定と、付ける位置を確認する。空白だけの行、深さや文字の種類が異なる
 * インデント、複数のコメント記号、大文字と小文字の違いを含む。書き換えの後の位置の計算も確認する。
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
#include "util/LineCommentToggle.h"
#include "util/LineEdit.h"
#include <string>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace BeniZakuraUnitTest
{
	/*!
	 * ToggleLines - 行コメントを切り替えた後の行を返す
	 *
	 *	@return 切り替えた後の行
	 */
	static std::vector<std::wstring> ToggleLines(
		const std::vector<std::wstring>&	rLines,				//!< [in] 対象の行
		const std::vector<std::wstring>&	rCommentMarkers		//!< [in] コメント記号
	)
	{
		std::vector<std::wstring> lines = rLines;
		for( const LineEdit& rEdit : CreateLineCommentEdits( rLines, rCommentMarkers ) ){
			lines[rEdit.lineIndex].replace( rEdit.position, rEdit.deletedLength, rEdit.insertedText );
		}
		return lines;
	}

	/*!
	 * CheckToggle - 行コメントを切り替えた後の行が、期待どおりか確認する
	 */
	static void CheckToggle(
		const std::vector<std::wstring>&	rExpected,								//!< [in] 期待する行
		const std::vector<std::wstring>&	rLines,									//!< [in] 対象の行
		const std::vector<std::wstring>&	rCommentMarkers = { std::wstring( L"//" ) }	//!< [in] コメント記号
	)
	{
		const std::vector<std::wstring> actual = ToggleLines( rLines, rCommentMarkers );
		Assert::AreEqual( rExpected.size(), actual.size() );
		for( size_t i = 0; i < rExpected.size(); i++ ){
			Assert::AreEqual( rExpected[i], actual[i] );
		}
	}

	TEST_CLASS( LineCommentToggleTest )
	{
	public:
		// 1 行に付ける場合、インデントの直後に付く
		TEST_METHOD( Insert_SingleLine )
		{
			CheckToggle( { L"// a" }, { L"a" } );
			CheckToggle( { L"\t  // a" }, { L"\t  a" } );
			CheckToggle( { L"// a // b" }, { L"a // b" } );
		}

		// 取り除く場合、直後の半角空白は 1 つだけ一緒に取り除く
		TEST_METHOD( Remove_FollowingSpace )
		{
			CheckToggle( { L"\ta" }, { L"\t// a" } );
			CheckToggle( { L"a" }, { L"//a" } );
			CheckToggle( { L"  a" }, { L"//   a" } );
			CheckToggle( { L"\ta" }, { L"//\ta" } );
			CheckToggle( { L"" }, { L"//" } );
			CheckToggle( { L"a", L"b" }, { L"//a", L"// b" } );
		}

		// 付けた後に取り除くと、元の文字列に戻る
		TEST_METHOD( InsertAndRemove_RestoresLines )
		{
			const std::vector<std::wstring> lines = { L"\tif( isReady ){", L"\t\tStart();", L"", L"\t}" };
			const std::vector<std::wstring> commentedLines = { L"\t// if( isReady ){", L"\t// \tStart();", L"", L"\t// }" };
			CheckToggle( commentedLines, lines );
			CheckToggle( lines, commentedLines );
		}

		// 行コメントでない行が混ざる場合、すべての行に付ける
		TEST_METHOD( Insert_MixedLines )
		{
			CheckToggle( { L"// a", L"// // b" }, { L"a", L"// b" } );
			CheckToggle( { L"a", L"// b" }, { L"// a", L"// // b" } );
		}

		// 付ける位置は、インデントの共通する部分の直後
		TEST_METHOD( Insert_CommonIndent )
		{
			CheckToggle( { L"  //   a", L"  // b" }, { L"    a", L"  b" } );
			CheckToggle( { L"// \ta", L"//     b" }, { L"\ta", L"    b" } );
			CheckToggle( { L"\t// \ta", L"\t//   b" }, { L"\t\ta", L"\t  b" } );
			CheckToggle( { L"// a", L"// \tb" }, { L"a", L"\tb" } );
		}

		// 空白だけの行は処理しない。すべてが空白だけの行の場合は付ける
		TEST_METHOD( BlankLines )
		{
			CheckToggle( { L"\t// a", L" ", L"", L"\t// b" }, { L"\ta", L" ", L"", L"\tb" } );
			CheckToggle( { L"a", L"\t", L"b" }, { L"// a", L"\t", L"// b" } );
			CheckToggle( { L"// " }, { L"" } );
			CheckToggle( { L"\t// ", L"\t// \t" }, { L"\t", L"\t\t" } );
			CheckToggle( { L"\t", L"\t\t" }, { L"\t// ", L"\t// \t" } );
		}

		// 最初のコメント記号を付け、どの記号でも取り除く。複数が一致する場合は長いほうを取り除く
		TEST_METHOD( MultipleMarkers )
		{
			CheckToggle( { L"; a" }, { L"a" }, { L";", L"//" } );
			CheckToggle( { L"a", L"b" }, { L"; a", L"// b" }, { L";", L"//" } );
			CheckToggle( { L"a" }, { L"-- a" }, { L"-", L"--" } );
			CheckToggle( { L"a" }, { L"-- a" }, { L"--", L"-" } );
		}

		// 半角英字の大文字と小文字は区別しない
		TEST_METHOD( CaseInsensitiveMarker )
		{
			CheckToggle( { L"a", L"b" }, { L"rem a", L"Rem b" }, { L"REM" } );
			CheckToggle( { L"REM a" }, { L"a" }, { L"REM" } );
			CheckToggle( { L"REM re" }, { L"re" }, { L"REM" } );
		}

		// 挿入の後の位置
		TEST_METHOD( Position_AfterInsertion )
		{
			const LineEdit edit = { 0, 2, 0, L"// " };
			Assert::AreEqual( (size_t)1, GetPositionAfterEdit( 1, edit, true ) );
			Assert::AreEqual( (size_t)2, GetPositionAfterEdit( 2, edit, false ) );
			Assert::AreEqual( (size_t)5, GetPositionAfterEdit( 2, edit, true ) );
			Assert::AreEqual( (size_t)6, GetPositionAfterEdit( 3, edit, false ) );
		}

		// 削除の後の位置
		TEST_METHOD( Position_AfterDeletion )
		{
			const LineEdit edit = { 0, 2, 3, L"" };
			Assert::AreEqual( (size_t)1, GetPositionAfterEdit( 1, edit, true ) );
			Assert::AreEqual( (size_t)2, GetPositionAfterEdit( 2, edit, false ) );
			Assert::AreEqual( (size_t)2, GetPositionAfterEdit( 2, edit, true ) );
			Assert::AreEqual( (size_t)2, GetPositionAfterEdit( 4, edit, true ) );
			Assert::AreEqual( (size_t)2, GetPositionAfterEdit( 5, edit, true ) );
			Assert::AreEqual( (size_t)3, GetPositionAfterEdit( 6, edit, false ) );
		}
	};
}
