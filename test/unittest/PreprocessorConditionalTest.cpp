/*!
 *	@file
 *	@brief	PreprocessorConditional (プリプロセッサの条件分岐の指令の判定) の単体テスト
 *
 * 1 行の文字列から条件指令の種類と位置を正しく取り出すこと、入れ子を含む条件指令の並びから、
 * 同じ組の条件指令を見分けることを確認する。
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
#include <string>
#include <vector>
#include "CppUnitTest.h"
#include "util/PreprocessorConditional.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace BeniZakuraUnitTest
{
	TEST_CLASS( PreprocessorConditionalTest )
	{
	private:
		/*!
		 * CheckConditional - 1 行の文字列から取り出した条件指令の種類と位置を確認する (テスト用)
		 */
		static void CheckConditional(
			const std::wstring& rLine,					//!< [in] 1 行の文字列
			PreprocessorConditionalType expectedType,	//!< [in] 種類の期待値
			int expectedStart,							//!< [in] '#' の位置の期待値
			int expectedEnd								//!< [in] 語の末尾の次の位置の期待値
		)
		{
			const PreprocessorConditional actual = ParsePreprocessorConditional( rLine.c_str(), (int)rLine.size() );
			Assert::AreEqual( (int)expectedType, (int)actual.type, rLine.c_str() );
			Assert::AreEqual( expectedStart, actual.start, rLine.c_str() );
			Assert::AreEqual( expectedEnd, actual.end, rLine.c_str() );
		}

		/*!
		 * CheckNotConditional - 条件指令とみなされないことを確認する (テスト用)
		 */
		static void CheckNotConditional(
			const std::wstring& rLine	//!< [in] 1 行の文字列
		)
		{
			CheckConditional( rLine, PREPROCESSOR_CONDITIONAL_TYPE__NONE, 0, 0 );
		}

		/*!
		 * FindGroup - 条件指令の並びから、起点と同じ組の番号を求める (テスト用)
		 *
		 *	@return 同じ組の番号を小さい順に並べた文字列。端に達しなかった向きがある場合は、
		 *			先頭側なら前に、末尾側なら後ろに "?" を付ける
		 */
		static std::wstring FindGroup(
			const std::vector<std::wstring>& rLines,	//!< [in] 1 行ごとの文字列
			int startIndex								//!< [in] 起点の番号
		)
		{
			const PreprocessorConditionalType startType = GetType( rLines[startIndex] );
			std::wstring group = std::to_wstring( startIndex );

			PreprocessorConditionalMatcher backward( startType, PREPROCESSOR_SEARCH_DIRECTION__BACKWARD );
			for( int i = startIndex - 1; i >= 0 && !backward.IsFinished(); i-- ){
				if( backward.MatchNext( GetType( rLines[i] ) ) ){
					group = std::to_wstring( i ) + L" " + group;
				}
			}
			PreprocessorConditionalMatcher forward( startType, PREPROCESSOR_SEARCH_DIRECTION__FORWARD );
			for( int i = startIndex + 1; i < (int)rLines.size() && !forward.IsFinished(); i++ ){
				if( forward.MatchNext( GetType( rLines[i] ) ) ){
					group += L" " + std::to_wstring( i );
				}
			}
			return ( backward.IsFinished() ? L"" : L"? " ) + group + ( forward.IsFinished() ? L"" : L" ?" );
		}

		/*!
		 * GetType - 1 行の文字列の条件指令の種類を返す (テスト用)
		 *
		 *	@return 条件指令の種類
		 */
		static PreprocessorConditionalType GetType(
			const std::wstring& rLine	//!< [in] 1 行の文字列
		)
		{
			return ParsePreprocessorConditional( rLine.c_str(), (int)rLine.size() ).type;
		}

	public:
		TEST_METHOD( Parse_AllWords )
		{
			CheckConditional( L"#if A\r\n", PREPROCESSOR_CONDITIONAL_TYPE__BEGIN, 0, 3 );
			CheckConditional( L"#ifdef A\r\n", PREPROCESSOR_CONDITIONAL_TYPE__BEGIN, 0, 6 );
			CheckConditional( L"#ifndef A\r\n", PREPROCESSOR_CONDITIONAL_TYPE__BEGIN, 0, 7 );
			CheckConditional( L"#elif A\r\n", PREPROCESSOR_CONDITIONAL_TYPE__MIDDLE, 0, 5 );
			CheckConditional( L"#elifdef A\r\n", PREPROCESSOR_CONDITIONAL_TYPE__MIDDLE, 0, 8 );
			CheckConditional( L"#elifndef A\r\n", PREPROCESSOR_CONDITIONAL_TYPE__MIDDLE, 0, 9 );
			CheckConditional( L"#else\r\n", PREPROCESSOR_CONDITIONAL_TYPE__MIDDLE, 0, 5 );
			CheckConditional( L"#endif\r\n", PREPROCESSOR_CONDITIONAL_TYPE__END, 0, 6 );
		}

		TEST_METHOD( Parse_Blank )
		{
			CheckConditional( L"  \t#else", PREPROCESSOR_CONDITIONAL_TYPE__MIDDLE, 3, 8 );
			CheckConditional( L"# \tif A", PREPROCESSOR_CONDITIONAL_TYPE__BEGIN, 0, 5 );
			CheckConditional( L" # endif ", PREPROCESSOR_CONDITIONAL_TYPE__END, 1, 8 );
		}

		TEST_METHOD( Parse_CharacterAfterWord )
		{
			CheckConditional( L"#if(A)", PREPROCESSOR_CONDITIONAL_TYPE__BEGIN, 0, 3 );
			CheckConditional( L"#if!A", PREPROCESSOR_CONDITIONAL_TYPE__BEGIN, 0, 3 );
			CheckConditional( L"#endif//A", PREPROCESSOR_CONDITIONAL_TYPE__END, 0, 6 );
			CheckConditional( L"#endif/*A*/", PREPROCESSOR_CONDITIONAL_TYPE__END, 0, 6 );
			CheckConditional( L"#else\n", PREPROCESSOR_CONDITIONAL_TYPE__MIDDLE, 0, 5 );
			CheckConditional( L"#else", PREPROCESSOR_CONDITIONAL_TYPE__MIDDLE, 0, 5 );
		}

		TEST_METHOD( Parse_NotConditional )
		{
			CheckNotConditional( L"" );
			CheckNotConditional( L"\r\n" );
			CheckNotConditional( L" \t" );
			CheckNotConditional( L"#" );
			CheckNotConditional( L"# \r\n" );
			CheckNotConditional( L"#i" );
			CheckNotConditional( L"#iffy" );
			CheckNotConditional( L"#if_A" );
			CheckNotConditional( L"#if0" );
			CheckNotConditional( L"#define A" );
			CheckNotConditional( L"#IF A" );
			CheckNotConditional( L"if A" );
			CheckNotConditional( L"int a; #if A" );
			CheckNotConditional( L"##if A" );
		}

		TEST_METHOD( Parse_DoesNotReadBeyondLength )
		{
			const PreprocessorConditional conditional = ParsePreprocessorConditional( L"#ifdef", 3 );
			Assert::AreEqual( (int)PREPROCESSOR_CONDITIONAL_TYPE__BEGIN, (int)conditional.type );
			Assert::AreEqual( 3, conditional.end );
		}

		TEST_METHOD( Match_SameResultFromEveryMember )
		{
			const std::vector<std::wstring> lines = { L"#if A", L"x", L"#elif B", L"#elif C", L"#else", L"#endif" };
			for( int start : { 0, 2, 3, 4, 5 } ){
				Assert::AreEqual( std::wstring( L"0 2 3 4 5" ), FindGroup( lines, start ) );
			}
		}

		TEST_METHOD( Match_Nest )
		{
			const std::vector<std::wstring> lines = {
				L"#if A",			// 0
				L"#ifdef B",		// 1
				L"#ifndef C",		// 2
				L"#else",			// 3
				L"#endif",			// 4
				L"#else",			// 5
				L"#endif",			// 6
				L"#else",			// 7
				L"#if D",			// 8
				L"#endif",			// 9
				L"#endif",			// 10
			};
			for( int start : { 0, 7, 10 } ){
				Assert::AreEqual( std::wstring( L"0 7 10" ), FindGroup( lines, start ) );
			}
			for( int start : { 1, 5, 6 } ){
				Assert::AreEqual( std::wstring( L"1 5 6" ), FindGroup( lines, start ) );
			}
			for( int start : { 2, 3, 4 } ){
				Assert::AreEqual( std::wstring( L"2 3 4" ), FindGroup( lines, start ) );
			}
			for( int start : { 8, 9 } ){
				Assert::AreEqual( std::wstring( L"8 9" ), FindGroup( lines, start ) );
			}
		}

		TEST_METHOD( Match_AdjacentGroups )
		{
			const std::vector<std::wstring> lines = { L"#if A", L"#endif", L"#if B", L"#else", L"#endif", L"#if C", L"#endif" };
			Assert::AreEqual( std::wstring( L"0 1" ), FindGroup( lines, 1 ) );
			Assert::AreEqual( std::wstring( L"2 3 4" ), FindGroup( lines, 3 ) );
			Assert::AreEqual( std::wstring( L"5 6" ), FindGroup( lines, 5 ) );
		}

		TEST_METHOD( Match_Unclosed )
		{
			Assert::AreEqual( std::wstring( L"0 1 ?" ), FindGroup( { L"#if A", L"#else", L"#if B", L"#endif" }, 0 ) );
			Assert::AreEqual( std::wstring( L"? 0 1" ), FindGroup( { L"#else", L"#endif" }, 1 ) );
			Assert::AreEqual( std::wstring( L"0 ?" ), FindGroup( { L"#if A", L"x" }, 0 ) );
			Assert::AreEqual( std::wstring( L"? 0" ), FindGroup( { L"#endif" }, 0 ) );
		}
	};
}
