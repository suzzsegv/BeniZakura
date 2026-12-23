/*!
 *	@file
 *	@brief	MarkdownTable (Markdown の表の作成) の単体テスト
 *
 * 列の幅が揃うこと、区切り行の罫線が列の中の最も長い項目より長いこと、'|' を含む項目と
 * 改行コードが正しく出力されることを確認する。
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

#include <Windows.h>
#include "CppUnitTest.h"
#include "util/MarkdownTable.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace BeniZakuraUnitTest
{
	TEST_CLASS( MarkdownTableTest )
	{
	private:
		/*!
		 * GetTestDisplayWidth - 文字列の表示幅を返す (テスト用)
		 *
		 * ASCII を 1、それ以外を 2 と数える
		 *
		 *	@return 表示幅
		 */
		static int GetTestDisplayWidth(
			const std::wstring& rText	//!< [in] 文字列
		)
		{
			int width = 0;
			for( size_t i = 0; i < rText.size(); i++ ){
				width += ( rText[i] < 0x80 ) ? 1 : 2;
			}
			return width;
		}

		/*!
		 * CreateTable - 見出しと行を指定して、2 列の表を作る (テスト用)
		 *
		 *	@return 表の文字列
		 */
		static std::wstring CreateTable(
			const std::vector<std::wstring>& rHeaders,				//!< [in] 見出し
			const std::vector<std::vector<std::wstring>>& rRows,	//!< [in] 行ごとの項目
			const std::wstring& rEndOfLine = L"\n"					//!< [in] 改行の文字列
		)
		{
			return CreateMarkdownTableText( rHeaders, rRows, GetTestDisplayWidth, rEndOfLine );
		}

	public:
		//! 半角だけの表
		TEST_METHOD( HalfWidthOnly )
		{
			Assert::AreEqual( std::wstring(
				L"| Key    | Name |\n"
				L"|--------|------|\n"
				L"| F1     | Help |\n"
				L"| Ctrl+A | All  |\n" ),
				CreateTable( { L"Key", L"Name" }, { { L"F1", L"Help" }, { L"Ctrl+A", L"All" } } ) );
		}

		//! 全角と半角が混ざっていても、すべての行の表示幅が同じになる
		TEST_METHOD( MixedWidth )
		{
			Assert::AreEqual( std::wstring(
				L"| キー    | 機能名               |\n"
				L"|---------|----------------------|\n"
				L"| F8      | コピー               |\n"
				L"| ←      | カーソル左移動       |\n"
				L"| Ctrl+F4 | (標準の動作: 閉じる) |\n" ),
				CreateTable( { L"キー", L"機能名" },
					{ { L"F8", L"コピー" }, { L"←", L"カーソル左移動" }, { L"Ctrl+F4", L"(標準の動作: 閉じる)" } } ) );
		}

		//! 罫線は、列の最も長い項目の表示幅より 2 長い
		TEST_METHOD( RuleIsLongerThanCell )
		{
			const std::wstring text = CreateTable( { L"a", L"b" }, { { L"全角", L"12345" } } );
			Assert::IsTrue( std::wstring::npos != text.find( L"\n|------|-------|\n" ) );
		}

		//! 見出しが最も長い列は、見出しの幅に揃う
		TEST_METHOD( HeaderIsLongest )
		{
			Assert::AreEqual( std::wstring(
				L"| 長い見出し | b |\n"
				L"|------------|---|\n"
				L"| x          | y |\n" ),
				CreateTable( { L"長い見出し", L"b" }, { { L"x", L"y" } } ) );
		}

		//! 項目の中の '|' は "\|" になり、列の幅も揃う
		TEST_METHOD( EscapePipe )
		{
			Assert::AreEqual( std::wstring(
				L"| a | b    |\n"
				L"|---|------|\n"
				L"| x | p\\|q |\n"
				L"| \\ | r    |\n" ),
				CreateTable( { L"a", L"b" }, { { L"x", L"p|q" }, { L"\\", L"r" } } ) );
		}

		//! 行がない場合は、見出しと区切り行だけになる
		TEST_METHOD( NoRows )
		{
			Assert::AreEqual( std::wstring( L"| a | b |\n|---|---|\n" ), CreateTable( { L"a", L"b" }, {} ) );
		}

		//! 指定した改行が、すべての行の末尾に付く
		TEST_METHOD( EndOfLine )
		{
			Assert::AreEqual( std::wstring( L"| a |\r\n|---|\r\n| x |\r\n" ), CreateTable( { L"a" }, { { L"x" } }, L"\r\n" ) );
		}
	};
}
