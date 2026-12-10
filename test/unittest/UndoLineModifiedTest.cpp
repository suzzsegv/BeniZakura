/*!
 *	@file
 *	@brief	UndoLineModified (アンドゥ・リドゥでの行の変更フラグの復元の判定) の単体テスト
 *
 * アンドゥ・リドゥで、操作に記録した行の変更フラグを戻せるかの判定が、保存位置との前後関係
 * (保存位置の側へ近づくか、離れるか) と、保存位置が無効な場合に正しいことを確認する。
 * 挿入するテキストで変わる行の数 (改行の数 + 1) を、改行コードの種類ごとに正しく求められることも確認する。
 *
 *	@author	Claude Opus 5.5
 *	@date	2026/12/10 新規作成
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
#include "util/UndoLineModified.h"
#include <string>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace BeniZakuraUnitTest
{
	/*!
	 * CountLines - 文字列を挿入したときに変わる行の数を返す (CountTextLines の呼び出しの補助)
	 *
	 *	@return 行の数
	 */
	static int CountLines(
		const std::wstring&	rText		//!< [in] テキスト
	)
	{
		return CountTextLines( rText.c_str(), (int)rText.length() );
	}

	TEST_CLASS( UndoLineModifiedTest )
	{
	public:
		//! アンドゥ: 戻る状態が保存位置と同じか後ろなら戻せる。保存位置より前へ戻る場合は戻せない
		TEST_METHOD( UndoSavePosition )
		{
			Assert::IsTrue( CanRestoreLineModifiedOnUndo( 3, 3 ) );		// 保存位置に着く
			Assert::IsTrue( CanRestoreLineModifiedOnUndo( 4, 3 ) );		// 保存位置の後ろで、保存位置に近づく
			Assert::IsTrue( CanRestoreLineModifiedOnUndo( 0, 0 ) );		// ファイルを開いた状態に戻る
			Assert::IsFalse( CanRestoreLineModifiedOnUndo( 2, 3 ) );	// 保存位置から離れる
			Assert::IsFalse( CanRestoreLineModifiedOnUndo( 0, 1 ) );
		}

		//! リドゥ: 進む状態が保存位置と同じか前なら戻せる。保存位置より後ろへ進む場合は戻せない
		TEST_METHOD( RedoSavePosition )
		{
			Assert::IsTrue( CanRestoreLineModifiedOnRedo( 3, 3 ) );		// 保存位置に着く
			Assert::IsTrue( CanRestoreLineModifiedOnRedo( 2, 3 ) );		// 保存位置の前で、保存位置に近づく
			Assert::IsFalse( CanRestoreLineModifiedOnRedo( 4, 3 ) );	// 保存位置から離れる
			Assert::IsFalse( CanRestoreLineModifiedOnRedo( 1, 0 ) );
		}

		//! 保存位置が無効 (-1) の場合は、アンドゥ・リドゥとも戻せない
		TEST_METHOD( InvalidSavePosition )
		{
			Assert::IsFalse( CanRestoreLineModifiedOnUndo( 0, -1 ) );
			Assert::IsFalse( CanRestoreLineModifiedOnUndo( 5, -1 ) );
			Assert::IsFalse( CanRestoreLineModifiedOnRedo( 1, -1 ) );
			Assert::IsFalse( CanRestoreLineModifiedOnRedo( 5, -1 ) );
		}

		//! 行の数は改行の数 + 1。CRLF は 1 つ、LF・CR はそれぞれ 1 つの改行として数える
		TEST_METHOD( CountLinesEol )
		{
			Assert::AreEqual( 1, CountLines( L"" ) );
			Assert::AreEqual( 1, CountLines( L"abc" ) );
			Assert::AreEqual( 2, CountLines( L"abc\r\n" ) );
			Assert::AreEqual( 2, CountLines( L"abc\ndef" ) );
			Assert::AreEqual( 2, CountLines( L"abc\rdef" ) );
			Assert::AreEqual( 4, CountLines( L"a\r\nb\nc\rd" ) );
			Assert::AreEqual( 3, CountLines( L"\r\n\r\n" ) );
			Assert::AreEqual( 3, CountLines( L"\n\r" ) );		// LF の後の CR は、別の改行
			Assert::AreEqual( 2, CountLines( L"abc\r" ) );		// 末尾の CR
		}

		//! 長さで指定した範囲だけを数える (範囲の外の改行は数えない)
		TEST_METHOD( CountLinesLength )
		{
			const std::wstring text = L"a\r\nb\r\nc";
			Assert::AreEqual( 1, CountTextLines( text.c_str(), 1 ) );
			Assert::AreEqual( 2, CountTextLines( text.c_str(), 2 ) );	// CR まで (CRLF の途中で終わる)
			Assert::AreEqual( 2, CountTextLines( text.c_str(), 3 ) );
			Assert::AreEqual( 3, CountTextLines( text.c_str(), (int)text.length() ) );
		}
	};
}
