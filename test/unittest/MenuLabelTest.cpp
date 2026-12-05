/*!
 *	@file
 *	@brief	MenuLabel (文字キーで選ぶメニューの項目の判定) の単体テスト
 *
 * メニューの項目の文字列から、アクセスキーと照合する文字を正しく取り出せること ("&&" の扱いを含む)、
 * 押された文字キーで選ぶ項目が、一致する項目の数と現在の項目に応じて正しく求まることを確認する。
 *
 *	@author	Claude Opus 5.5
 *	@date	2026/12/05 新規作成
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
#include "uiparts/MenuLabel.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace BeniZakuraUnitTest
{
	TEST_CLASS( MenuLabelTest )
	{
	public:
		//! アクセスキーの文字を、大文字で返す
		TEST_METHOD( AccessKey )
		{
			Assert::AreEqual( L'A', GetMenuAccessKey( L"すべて表示(&A)" ) );
			Assert::AreEqual( L'O', GetMenuAccessKey( L"開く(&o)" ) );
		}

		//! "&&" は '&' の文字として扱い、アクセスキーとみなさない
		TEST_METHOD( AccessKeyEscapedAmpersand )
		{
			Assert::AreEqual( L'\0', GetMenuAccessKey( L"A&&B" ) );
			Assert::AreEqual( L'C', GetMenuAccessKey( L"A&&B(&C)" ) );
		}

		//! '&' がない、空、末尾が '&' の文字列は、アクセスキーなし
		TEST_METHOD( AccessKeyNone )
		{
			Assert::AreEqual( L'\0', GetMenuAccessKey( L"main.cpp" ) );
			Assert::AreEqual( L'\0', GetMenuAccessKey( L"" ) );
			Assert::AreEqual( L'\0', GetMenuAccessKey( L"ABC&" ) );
		}

		//! 照合する文字は、アクセスキーがあればアクセスキー、なければ先頭の文字 (大文字)
		TEST_METHOD( SelectKey )
		{
			Assert::AreEqual( L'A', GetMenuSelectKey( L"すべて表示(&A)" ) );
			Assert::AreEqual( L'M', GetMenuSelectKey( L"main.cpp" ) );
			Assert::AreEqual( L'&', GetMenuSelectKey( L"&&a.txt" ) );
			Assert::AreEqual( L'\0', GetMenuSelectKey( L"" ) );
		}

		//! 一致する項目が 1 つなら、その項目を実行する
		TEST_METHOD( FindExecute )
		{
			const std::vector<std::wstring> labels = { L"パス名一覧に切替える(&W)", L"", L"a.cpp", L"b.h" };
			int foundIndex = -1;
			Assert::IsTrue( MENU_CHAR_RESULT_TYPE__EXECUTE == FindMenuItemByKey( labels, L'b', -1, &foundIndex ) );
			Assert::AreEqual( 3, foundIndex );
			Assert::IsTrue( MENU_CHAR_RESULT_TYPE__EXECUTE == FindMenuItemByKey( labels, L'W', 2, &foundIndex ) );
			Assert::AreEqual( 0, foundIndex );
		}

		//! 一致する項目が複数なら、現在の項目の次の一致する項目を選ぶ (末尾の次は先頭)
		TEST_METHOD( FindSelectNext )
		{
			const std::vector<std::wstring> labels = { L"a.cpp", L"b.h", L"a.h", L"", L"A.txt" };
			int foundIndex = -1;
			Assert::IsTrue( MENU_CHAR_RESULT_TYPE__SELECT == FindMenuItemByKey( labels, L'a', -1, &foundIndex ) );
			Assert::AreEqual( 0, foundIndex );
			Assert::IsTrue( MENU_CHAR_RESULT_TYPE__SELECT == FindMenuItemByKey( labels, L'a', 0, &foundIndex ) );
			Assert::AreEqual( 2, foundIndex );
			Assert::IsTrue( MENU_CHAR_RESULT_TYPE__SELECT == FindMenuItemByKey( labels, L'A', 2, &foundIndex ) );
			Assert::AreEqual( 4, foundIndex );
			Assert::IsTrue( MENU_CHAR_RESULT_TYPE__SELECT == FindMenuItemByKey( labels, L'a', 4, &foundIndex ) );
			Assert::AreEqual( 0, foundIndex );
			// 一致しない項目を選んでいる場合は、その次の一致する項目
			Assert::IsTrue( MENU_CHAR_RESULT_TYPE__SELECT == FindMenuItemByKey( labels, L'a', 1, &foundIndex ) );
			Assert::AreEqual( 2, foundIndex );
		}

		//! 一致する項目がない場合と、セパレータ (空の文字列) は一致しない
		TEST_METHOD( FindNone )
		{
			const std::vector<std::wstring> labels = { L"a.cpp", L"", L"b.h" };
			int foundIndex = -1;
			Assert::IsTrue( MENU_CHAR_RESULT_TYPE__NONE == FindMenuItemByKey( labels, L'z', -1, &foundIndex ) );
			Assert::IsTrue( MENU_CHAR_RESULT_TYPE__NONE == FindMenuItemByKey( labels, L'\0', -1, &foundIndex ) );
			Assert::IsTrue( MENU_CHAR_RESULT_TYPE__NONE == FindMenuItemByKey( std::vector<std::wstring>(), L'a', -1, &foundIndex ) );
		}
	};
}
