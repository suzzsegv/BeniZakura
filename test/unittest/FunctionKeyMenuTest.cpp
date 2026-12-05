/*!
 *	@file
 *	@brief	FunctionKeyMenu (ファンクションキーのメニューの表示位置) の単体テスト
 *
 * 仮想キーコードから F1～F12 の番号を正しく求め、それ以外のキーを -1 にすることを確認する。
 * ファンクションバーが下・上のそれぞれで、メニューの表示位置と揃え方が、ボタンの矩形に合うことを確認する。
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
#include "func/FunctionKeyMenu.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace BeniZakuraUnitTest
{
	TEST_CLASS( FunctionKeyMenuTest )
	{
	public:
		//! F1～F12 は 0～11 の番号になる
		TEST_METHOD( FunctionKeyIndex )
		{
			Assert::AreEqual( 0, GetFunctionKeyIndex( VK_F1 ) );
			Assert::AreEqual( 4, GetFunctionKeyIndex( VK_F5 ) );
			Assert::AreEqual( 11, GetFunctionKeyIndex( VK_F12 ) );
		}

		//! F1～F12 以外のキーは -1 になる
		TEST_METHOD( FunctionKeyIndexOther )
		{
			Assert::AreEqual( -1, GetFunctionKeyIndex( VK_F13 ) );
			Assert::AreEqual( -1, GetFunctionKeyIndex( 'A' ) );
			Assert::AreEqual( -1, GetFunctionKeyIndex( 0 ) );
		}

		//! ファンクションバーが下の場合は、メニューの左下をボタンの左上に合わせる
		TEST_METHOD( PlacementBarAtBottom )
		{
			const RECT buttonRect = { 100, 500, 180, 520 };
			const FunctionKeyMenuPlacement placement = GetFunctionKeyMenuPlacement( buttonRect, false );
			Assert::AreEqual( 100L, placement.position.x );
			Assert::AreEqual( 500L, placement.position.y );
			Assert::AreEqual( (UINT)( TPM_LEFTALIGN | TPM_BOTTOMALIGN ), placement.alignFlags );
		}

		//! ファンクションバーが上の場合は、メニューの左上をボタンの左下に合わせる
		TEST_METHOD( PlacementBarAtTop )
		{
			const RECT buttonRect = { 100, 50, 180, 70 };
			const FunctionKeyMenuPlacement placement = GetFunctionKeyMenuPlacement( buttonRect, true );
			Assert::AreEqual( 100L, placement.position.x );
			Assert::AreEqual( 70L, placement.position.y );
			Assert::AreEqual( (UINT)( TPM_LEFTALIGN | TPM_TOPALIGN ), placement.alignFlags );
		}
	};
}
