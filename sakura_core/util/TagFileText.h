/*!
 *	@file
 *	@brief	タグファイルの項目と検索するキーワードの文字コードの変換
 *
 * 紅桜のフォルダの ctags.exe (Universal Ctags) は、タグファイルのファイル名を UTF-8 で書く。
 * このため、タグファイルの項目を常に UTF-8 として Unicode に変換し、検索するキーワードも
 * UTF-8 に変換してから、タグファイルの項目とバイト列のまま比べる。
 *
 * プリコンパイル済みヘッダー (StdAfx.h) は使用しない (単体テストからも単独でビルドするため)。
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

#ifndef SAKURA_TAGFILETEXT_H_
#define SAKURA_TAGFILETEXT_H_

#include <string>

std::wstring DecodeTagFileText( const char* pText );	// タグファイルの項目のバイト列を Unicode の文字列に変換する
bool EncodeTagFileText( std::string* pText, const wchar_t* pSource );	// 検索するキーワードを UTF-8 のバイト列に変換する

#endif /* SAKURA_TAGFILETEXT_H_ */
