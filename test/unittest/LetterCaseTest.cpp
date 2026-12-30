/*!
 *	@file
 *	@brief	LetterCase (半角英字の大文字と小文字の入れ替え) の単体テスト
 *
 * すべての半角英字が入れ替わることと、それ以外の文字が変わらないことを確認する。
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
#include "util/LetterCase.h"
#include <string>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace BeniZakuraUnitTest
{
	/*!
	 * ToggleEachCharacter - 文字列のすべての文字の、大文字と小文字を入れ替えて返す
	 *
	 *	@return 入れ替えた文字列
	 */
	static std::wstring ToggleEachCharacter(
		const std::wstring& rText	//!< [in] 変換する文字列
	)
	{
		std::wstring text = rText;
		for( wchar_t& rCharacter : text ){
			rCharacter = ToggleLetterCase( rCharacter );
		}
		return text;
	}

	TEST_CLASS( LetterCaseTest )
	{
	public:
		// 大文字は小文字に、小文字は大文字に変わる
		TEST_METHOD( Toggle_AllLetters )
		{
			const std::wstring upperLetters = L"ABCDEFGHIJKLMNOPQRSTUVWXYZ";
			const std::wstring lowerLetters = L"abcdefghijklmnopqrstuvwxyz";
			Assert::AreEqual( lowerLetters, ToggleEachCharacter( upperLetters ) );
			Assert::AreEqual( upperLetters, ToggleEachCharacter( lowerLetters ) );
		}

		// 英字の範囲の前後の文字は変わらない
		TEST_METHOD( Toggle_AdjacentCharacters )
		{
			Assert::AreEqual( std::wstring( L"@[`{" ), ToggleEachCharacter( L"@[`{" ) );
		}

		// 半角英字以外の文字は変わらない
		TEST_METHOD( Toggle_OtherCharacters )
		{
			const std::wstring text = L"09_ \t\r\n\uff21\uff3a\uff41\uff5a\u00c0\u00e0\u3042";
			Assert::AreEqual( text, ToggleEachCharacter( text ) );
		}
	};
}
