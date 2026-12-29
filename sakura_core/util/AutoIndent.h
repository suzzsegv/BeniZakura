/*!
 *	@file
 *	@brief	自動インデントで次の行に引き継ぐ、先頭の空白の長さの計算
 *
 * 行の先頭から続く、TAB、半角空白、設定で追加した文字の長さを求める。
 * Enter キーでの改行と、「上に行を挿入」で使う。
 *
 * プリコンパイル済みヘッダー (StdAfx.h) は使用しない (単体テストからも単独でビルドするため)。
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

#ifndef SAKURA_AUTOINDENT_H_
#define SAKURA_AUTOINDENT_H_

#include <string>

// 自動インデントで次の行に引き継ぐ、先頭の空白の文字数を返す
size_t GetAutoIndentLength( const std::wstring& rText, const std::wstring& rAdditionalCharacters, bool isFullWidthSpaceIncluded );

#endif /* SAKURA_AUTOINDENT_H_ */
