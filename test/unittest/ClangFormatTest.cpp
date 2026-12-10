/*!
 *	@file
 *	@brief	ClangFormat (clang-format による整形の、画面に依存しない処理) の単体テスト
 *
 * clang-format のコマンドラインが、行の範囲・ファイルのパス・スタイルの指定どおりに組み立てられること、
 * スタイルファイルを、ファイルのフォルダから親フォルダへ順に探せることを確認する。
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
#include "util/ClangFormat.h"
#include "TestTempDir.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace BeniZakuraUnitTest
{
	TEST_CLASS( ClangFormatTest )
	{
	public:
		//! 行の範囲・ファイルのパス・スタイルファイルの指定
		TEST_METHOD( ArgumentsWithStyleFile )
		{
			ClangFormatOptions options;
			options.assumeFilePath = L"C:\\work dir\\main.cpp";
			options.useStyleFile = true;
			options.firstLine = 3;
			options.lastLine = 10;
			Assert::AreEqual(
				std::wstring( L"\"C:\\tools\\clang-format.exe\" --lines=3:10 \"--assume-filename=C:\\work dir\\main.cpp\" -style=file" ),
				BuildClangFormatArguments( L"C:\\tools\\clang-format.exe", options ) );
		}

		//! ファイルのパスがない場合は --assume-filename を付けず、スタイルはマクロと同じものを直接指定する
		TEST_METHOD( ArgumentsWithoutFile )
		{
			ClangFormatOptions options;
			options.useStyleFile = false;
			options.firstLine = 1;
			options.lastLine = 1;
			Assert::AreEqual(
				std::wstring( L"\"clang-format.exe\" --lines=1:1 \"-style={BasedOnStyle: WebKit, TabWidth: 4, UseTab: Always}\"" ),
				BuildClangFormatArguments( L"clang-format.exe", options ) );
		}

		//! スタイルファイルを、ファイルのフォルダから親フォルダへ順に探す
		TEST_METHOD( StyleFileSearch )
		{
			CTestTempDir tempDir;
			tempDir.MakeFile( L"project\\.clang-format", "BasedOnStyle: LLVM\n" );
			tempDir.MakeFile( L"other\\_clang-format", "BasedOnStyle: LLVM\n" );
			tempDir.MakeDir( L"project\\src\\sub" );
			Assert::IsTrue( FindClangFormatStyleFile( tempDir.GetPath( L"project\\main.cpp" ) ) );
			Assert::IsTrue( FindClangFormatStyleFile( tempDir.GetPath( L"project\\src\\sub\\main.cpp" ) ) );
			Assert::IsTrue( FindClangFormatStyleFile( tempDir.GetPath( L"other\\main.cpp" ) ) );
		}

		//! フォルダを含まないパス・空のパスは見つからない
		TEST_METHOD( StyleFileSearchNoFolder )
		{
			Assert::IsFalse( FindClangFormatStyleFile( L"main.cpp" ) );
			Assert::IsFalse( FindClangFormatStyleFile( L"" ) );
		}
	};
}
