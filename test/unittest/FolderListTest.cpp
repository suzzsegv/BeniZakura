/*!
 *	@file
 *	@brief	FolderList (';' 区切りのフォルダの一覧の分解) の単体テスト
 *
 * 環境変数 PATH の形式の文字列が、';' ごとのフォルダに分けられること、
 * 前後の '"' が取り除かれること、空のフォルダが結果に含まれないことを確認する。
 *
 *	@author	Claude Opus 5.5
 *	@date	2026/12/11 新規作成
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
#include "util/FolderList.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace BeniZakuraUnitTest
{
	/*!
	 * AssertFolders - SplitFolderList() の結果が、期待するフォルダの一覧と一致することを確かめる
	 */
	static void AssertFolders(
		const std::vector<std::wstring>&	rExpected,		//!< [in] 期待するフォルダの一覧
		const std::wstring&					rFolderList		//!< [in] SplitFolderList() に渡す文字列
	)
	{
		const std::vector<std::wstring> actual = SplitFolderList( rFolderList );
		Assert::AreEqual( rExpected.size(), actual.size() );
		for( size_t i = 0; i < rExpected.size(); i++ ){
			Assert::AreEqual( rExpected[i], actual[i] );
		}
	}

	TEST_CLASS( FolderListTest )
	{
	public:
		//! ';' ごとに分ける
		TEST_METHOD( Split )
		{
			AssertFolders( { L"C:\\a", L"C:\\b" }, L"C:\\a;C:\\b" );
		}

		//! 1 つだけの場合
		TEST_METHOD( SingleFolder )
		{
			AssertFolders( { L"C:\\a" }, L"C:\\a" );
		}

		//! '"' で囲んだフォルダは、前後の '"' を取り除く
		TEST_METHOD( QuotedFolder )
		{
			AssertFolders( { L"C:\\Program Files\\x", L"C:\\b" }, L"\"C:\\Program Files\\x\";C:\\b" );
		}

		//! 空の要素 (先頭・途中・末尾の ';') は結果に含めない
		TEST_METHOD( EmptyElements )
		{
			AssertFolders( { L"C:\\a", L"C:\\b" }, L";C:\\a;;C:\\b;" );
		}

		//! 空文字列は 0 件
		TEST_METHOD( EmptyString )
		{
			AssertFolders( {}, L"" );
		}

		//! '"' 1 文字だけの場合は、2 文字未満のため取り除かない
		TEST_METHOD( SingleQuoteCharacter )
		{
			AssertFolders( { L"\"" }, L"\"" );
		}

		//! '"' 2 文字だけの場合は、取り除いた結果が空文字列のため結果に含めない
		TEST_METHOD( EmptyQuotedFolder )
		{
			AssertFolders( { L"C:\\a" }, L"\"\";C:\\a" );
		}

		//! 片側だけの '"' は取り除かない
		TEST_METHOD( UnbalancedQuote )
		{
			AssertFolders( { L"\"C:\\a", L"C:\\b\"" }, L"\"C:\\a;C:\\b\"" );
		}

		//! 相対パスも結果に含める (相対パスの判定は呼び出し元で行う)
		TEST_METHOD( RelativeFolder )
		{
			AssertFolders( { L".", L"C:\\a" }, L".;C:\\a" );
		}
	};
}
