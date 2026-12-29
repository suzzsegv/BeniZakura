/*!
 *	@file
 *	@brief	AutoIndent (自動インデントで次の行に引き継ぐ、先頭の空白の長さの計算) の単体テスト
 *
 * インデントの長さを、対象の文字の種類ごとに確認する。インデントがない行、全角空白の設定、
 * 追加の対象文字、サロゲートペアの文字を含む。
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
#include "util/AutoIndent.h"
#include <string>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace BeniZakuraUnitTest
{
	TEST_CLASS( AutoIndentTest )
	{
	public:
		// TAB と半角空白が、先頭から続く長さを返す
		TEST_METHOD( Length_TabAndSpace )
		{
			Assert::AreEqual( (size_t)1, GetAutoIndentLength( L"\ta", L"", true ) );
			Assert::AreEqual( (size_t)4, GetAutoIndentLength( L"    a", L"", true ) );
			Assert::AreEqual( (size_t)4, GetAutoIndentLength( L"\t  \ta", L"", true ) );
		}

		// インデントがない場合は 0 を返す
		TEST_METHOD( Length_NoIndent )
		{
			Assert::AreEqual( (size_t)0, GetAutoIndentLength( L"", L"", true ) );
			Assert::AreEqual( (size_t)0, GetAutoIndentLength( L"a", L"", true ) );
			Assert::AreEqual( (size_t)0, GetAutoIndentLength( std::wstring( 1, L'\0' ), L"", true ) );
		}

		// 空白だけの行は、全体の長さを返す
		TEST_METHOD( Length_BlankLine )
		{
			Assert::AreEqual( (size_t)3, GetAutoIndentLength( L"\t  ", L"", true ) );
		}

		// 行の途中の空白は含めない
		TEST_METHOD( Length_SpaceInLine )
		{
			Assert::AreEqual( (size_t)1, GetAutoIndentLength( L" a  b", L"", true ) );
		}

		// 全角空白は、設定が有効な場合だけ含める
		TEST_METHOD( Length_FullWidthSpace )
		{
			Assert::AreEqual( (size_t)2, GetAutoIndentLength( L" \u3000a", L"", true ) );
			Assert::AreEqual( (size_t)1, GetAutoIndentLength( L" \u3000a", L"", false ) );
		}

		// 追加の対象文字は、空白と混ざっていても含める
		TEST_METHOD( Length_AdditionalCharacters )
		{
			Assert::AreEqual( (size_t)4, GetAutoIndentLength( L"> *>a", L">*", true ) );
			Assert::AreEqual( (size_t)0, GetAutoIndentLength( L"> *>a", L"", true ) );
		}

		// サロゲートペアの文字は、2 文字分が一致した場合だけ含める
		TEST_METHOD( Length_SurrogatePair )
		{
			Assert::AreEqual( (size_t)3, GetAutoIndentLength( L"\xD83D\xDE00 a", L"\xD83D\xDE00", true ) );
			Assert::AreEqual( (size_t)0, GetAutoIndentLength( L"\xD83D\xDE01 a", L"\xD83D\xDE00", true ) );
		}
	};
}
