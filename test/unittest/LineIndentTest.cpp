/*!
 *	@file
 *	@brief	LineIndent (行のインデントを 1 段深く、または 1 段浅くするための、書き換えの内容の計算) の単体テスト
 *
 * 挿入する行と文字列、削除する文字数の決め方を、書き換えた後の行で確認する。
 *
 *	@author	Claude Opus 5.6
 *	@date	2026/12/30 新規作成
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
#include "util/LineIndent.h"
#include <string>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace BeniZakuraUnitTest
{
	/*!
	 * CheckEditedLines - 書き換えた後の行が、期待どおりか確認する
	 */
	static void CheckEditedLines(
		const std::vector<std::wstring>&	rExpected,	//!< [in] 期待する行
		const std::vector<std::wstring>&	rLines,		//!< [in] 対象の行
		const std::vector<LineEdit>&		rEdits		//!< [in] 書き換えの内容
	)
	{
		std::vector<std::wstring> actual = rLines;
		for( const LineEdit& rEdit : rEdits ){
			actual[rEdit.lineIndex].replace( rEdit.position, rEdit.deletedLength, rEdit.insertedText );
		}
		Assert::AreEqual( rExpected.size(), actual.size() );
		for( size_t i = 0; i < rExpected.size(); i++ ){
			Assert::AreEqual( rExpected[i], actual[i] );
		}
	}

	/*!
	 * CheckIndent - インデントを 1 段深くした後の行が、期待どおりか確認する
	 */
	static void CheckIndent(
		const std::vector<std::wstring>&	rExpected,							//!< [in] 期待する行
		const std::vector<std::wstring>&	rLines,								//!< [in] 対象の行
		const std::wstring&					rIndentText = std::wstring( L"\t" )	//!< [in] 1 段分の文字列
	)
	{
		CheckEditedLines( rExpected, rLines, CreateLineIndentEdits( rLines, rIndentText ) );
	}

	/*!
	 * CheckUnindent - インデントを 1 段浅くした後の行が、期待どおりか確認する
	 */
	static void CheckUnindent(
		const std::vector<std::wstring>&	rExpected,		//!< [in] 期待する行
		const std::vector<std::wstring>&	rLines,			//!< [in] 対象の行
		size_t								tabWidth = 4	//!< [in] タブ幅
	)
	{
		CheckEditedLines( rExpected, rLines, CreateLineUnindentEdits( rLines, tabWidth ) );
	}

	TEST_CLASS( LineIndentTest )
	{
	public:
		// 行の先頭に、1 段分の文字列を挿入する
		TEST_METHOD( Indent_InsertsAtLineStart )
		{
			CheckIndent( { L"\ta" }, { L"a" } );
			CheckIndent( { L"\t  a" }, { L"  a" } );
			CheckIndent( { L"\ta", L"\t\tb" }, { L"a", L"\tb" } );
			CheckIndent( { L"    a", L"    \tb" }, { L"a", L"\tb" }, L"    " );
		}

		// 対象の行が 2 行以上の場合、空の行には挿入せず、空白だけの行には挿入する
		TEST_METHOD( Indent_EmptyLineInMultipleLines )
		{
			CheckIndent( { L"\ta", L"", L"\t ", L"\tb" }, { L"a", L"", L" ", L"b" } );
			Assert::IsTrue( CreateLineIndentEdits( { L"", L"" }, L"\t" ).empty() );
		}

		// 対象の行が 1 行だけの場合、空の行にも挿入する
		TEST_METHOD( Indent_SingleEmptyLine )
		{
			CheckIndent( { L"\t" }, { L"" } );
			CheckIndent( { L"  " }, { L"" }, L"  " );
		}

		// TAB は 1 つ、半角空白はタブ幅まで削除する
		TEST_METHOD( Unindent_TabOrSpaces )
		{
			CheckUnindent( { L"\ta", L"a" }, { L"\t\ta", L"\ta" } );
			CheckUnindent( { L"  a", L"a", L"a" }, { L"      a", L"    a", L"  a" } );
			CheckUnindent( { L"    a" }, { L"      a" }, 2 );
			CheckUnindent( { L"", L"" }, { L"\t", L"   " } );
		}

		// タブ幅の範囲に TAB がある場合は、その TAB までを削除する
		TEST_METHOD( Unindent_SpacesBeforeTab )
		{
			CheckUnindent( { L"a", L" a", L"\ta" }, { L"  \ta", L"\t a", L"    \ta" } );
			CheckUnindent( { L"a" }, { L"   \ta" } );
		}

		// 削除できる空白がない行は、書き換えの内容に含めない
		TEST_METHOD( Unindent_NoIndent )
		{
			Assert::IsTrue( CreateLineUnindentEdits( { L"a", L"", L"\u3000a", L"a  " }, 4 ).empty() );
			const std::vector<LineEdit> edits = CreateLineUnindentEdits( { L"a", L"\tb" }, 4 );
			Assert::AreEqual( (size_t)1, edits.size() );
			Assert::AreEqual( (size_t)1, edits[0].lineIndex );
		}

		// 深くした後に浅くすると、元の行に戻る (位置を揃えた半角空白も残る)
		TEST_METHOD( IndentAndUnindent_RestoresLines )
		{
			const std::vector<std::wstring> lines = { L"\t/*", L"\t *", L"", L"\t */" };
			const std::vector<std::wstring> indentedLines = { L"\t\t/*", L"\t\t *", L"", L"\t\t */" };
			CheckIndent( indentedLines, lines );
			CheckUnindent( lines, indentedLines );
		}
	};
}
