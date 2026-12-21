/*!
 *	@file
 *	@brief	TagFileText (タグファイルの項目と検索するキーワードの文字コードの変換) の単体テスト
 *
 * タグファイルの項目のバイト列を UTF-8 として Unicode に変換できること (ASCII 文字・漢字を含むパス・
 * Shift_JIS にない文字・空文字列)、UTF-8 として正しくないバイト列でも異常終了しないこと、
 * 検索するキーワードを UTF-8 に変換でき、対になっていないサロゲートを含む場合は失敗することを確認する。
 *
 *	@author	Claude Opus 5.5
 *	@date	2026/12/21 新規作成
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
#include "util/TagFileText.h"
#include <string>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace BeniZakuraUnitTest
{
	TEST_CLASS( TagFileTextTest )
	{
	public:
		//! ASCII 文字だけの文字列は、そのまま変換する
		TEST_METHOD( DecodeAscii )
		{
			Assert::AreEqual( std::wstring( L"src/a.c" ), DecodeTagFileText( "src/a.c" ) );
		}

		//! UTF-8 の漢字を含むパスは、元の文字列に変換する
		TEST_METHOD( DecodeUtf8Kanji )
		{
			Assert::AreEqual( std::wstring( L"漢字フォルダ/サブ/漢字ファイル.c" ), DecodeTagFileText( "漢字フォルダ/サブ/漢字ファイル.c" ) );
		}

		//! Shift_JIS にない文字を含む UTF-8 も、元の文字列に変換する
		TEST_METHOD( DecodeUtf8NotInShiftJis )
		{
			Assert::AreEqual( std::wstring( L"한글/a.c" ), DecodeTagFileText( "한글/a.c" ) );
		}

		//! 空文字列は、空文字列に変換する
		TEST_METHOD( DecodeEmpty )
		{
			Assert::AreEqual( std::wstring(), DecodeTagFileText( "" ) );
		}

		//! UTF-8 として正しくないバイト列 (Shift_JIS の「漢字関数」) は、U+FFFD を含む文字列になる
		TEST_METHOD( DecodeShiftJis )
		{
			const std::wstring text = DecodeTagFileText( "\x8a\xbf\x8e\x9a\x8a\xd6\x90\x94" );
			Assert::IsFalse( text.empty() );
			Assert::IsTrue( text.find( L'\xFFFD' ) != std::wstring::npos );
		}

		//! ASCII 文字だけの文字列は、そのままのバイト列に変換する
		TEST_METHOD( EncodeAscii )
		{
			std::string text;
			Assert::IsTrue( EncodeTagFileText( &text, L"main" ) );
			Assert::AreEqual( std::string( "main" ), text );
		}

		//! 漢字を含む文字列は、UTF-8 のバイト列に変換する
		TEST_METHOD( EncodeKanji )
		{
			std::string text;
			Assert::IsTrue( EncodeTagFileText( &text, L"漢字関数" ) );
			Assert::AreEqual( std::string( "\xe6\xbc\xa2\xe5\xad\x97\xe9\x96\xa2\xe6\x95\xb0" ), text );
		}

		//! 空文字列は、空のバイト列に変換する
		TEST_METHOD( EncodeEmpty )
		{
			std::string text = "x";
			Assert::IsTrue( EncodeTagFileText( &text, L"" ) );
			Assert::AreEqual( std::string(), text );
		}

		//! 対になっていないサロゲートを含む文字列は、変換に失敗する
		TEST_METHOD( EncodeUnpairedSurrogate )
		{
			std::string text;
			const wchar_t source[] = { L'a', (wchar_t)0xD800, L'b', L'\0' };
			Assert::IsFalse( EncodeTagFileText( &text, source ) );
		}
	};
}
