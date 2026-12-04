/*!
 *	@file
 *	@brief	TabEolDispCycle (TAB 記号・改行記号の表示の順送り切り替え) の単体テスト
 *
 *	@author	Claude Opus 5.5
 *	@date	2026/12/04 新規作成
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
#include <string>
#include "CppUnitTest.h"
#include "util/TabEolDispCycle.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace BeniZakuraUnitTest
{
	/*!
	 * AssertNextTabEolDisp - 現在の表示状態から、次の表示状態が期待どおりになることを確認する
	 */
	static void AssertNextTabEolDisp(
		bool	bTabDisp,			//!< [in] 現在の TAB 記号の表示
		bool	bEolDisp,			//!< [in] 現在の改行記号の表示
		bool	bExpectedTab,		//!< [in] 期待する次の TAB 記号の表示
		bool	bExpectedEol		//!< [in] 期待する次の改行記号の表示
	)
	{
		bool bNextTab = !bExpectedTab;
		bool bNextEol = !bExpectedEol;
		GetNextTabEolDisp( bTabDisp, bEolDisp, &bNextTab, &bNextEol );
		const std::wstring strMsg = L"tab=" + std::to_wstring( bTabDisp ) + L" eol=" + std::to_wstring( bEolDisp );
		Assert::AreEqual( bExpectedTab, bNextTab, strMsg.c_str() );
		Assert::AreEqual( bExpectedEol, bNextEol, strMsg.c_str() );
	}

	TEST_CLASS( TabEolDispCycleTest )
	{
	public:
		/*!
		 * NextFromTabOnly - TAB のみ表示の次は、改行のみ表示
		 */
		TEST_METHOD( NextFromTabOnly )
		{
			AssertNextTabEolDisp( true, false, false, true );
		}

		/*!
		 * NextFromEolOnly - 改行のみ表示の次は、TAB + 改行を表示
		 */
		TEST_METHOD( NextFromEolOnly )
		{
			AssertNextTabEolDisp( false, true, true, true );
		}

		/*!
		 * NextFromBoth - TAB + 改行を表示の次は、TAB + 改行を非表示
		 */
		TEST_METHOD( NextFromBoth )
		{
			AssertNextTabEolDisp( true, true, false, false );
		}

		/*!
		 * NextFromNone - TAB + 改行を非表示の次は、TAB のみ表示
		 */
		TEST_METHOD( NextFromNone )
		{
			AssertNextTabEolDisp( false, false, true, false );
		}

		/*!
		 * CycleReturnsToStart - どの状態から始めても、4 回で元の状態に戻り、途中で 4 つの状態をすべて通ること
		 */
		TEST_METHOD( CycleReturnsToStart )
		{
			for( int nStart = 0; nStart < 4; nStart++ ){
				const bool bStartTab = ( nStart & 1 ) != 0;
				const bool bStartEol = ( nStart & 2 ) != 0;
				bool bTab = bStartTab;
				bool bEol = bStartEol;
				int nVisited = 0;	// 通った状態のビット (bit = tab + eol * 2)
				for( int i = 0; i < 4; i++ ){
					nVisited |= 1 << ( ( bTab ? 1 : 0 ) + ( bEol ? 2 : 0 ) );
					GetNextTabEolDisp( bTab, bEol, &bTab, &bEol );
				}
				const std::wstring strMsg = L"start=" + std::to_wstring( nStart );
				Assert::AreEqual( bStartTab, bTab, strMsg.c_str() );
				Assert::AreEqual( bStartEol, bEol, strMsg.c_str() );
				Assert::AreEqual( 0x0f, nVisited, strMsg.c_str() );
			}
		}
	};
}
