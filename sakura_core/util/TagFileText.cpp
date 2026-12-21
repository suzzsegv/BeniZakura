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

#include "util/TagFileText.h"
#include <Windows.h>

/*!
 * DecodeTagFileText - タグファイルの項目のバイト列を Unicode の文字列に変換する
 *
 * 紅桜のフォルダの ctags.exe (Universal Ctags) はファイル名を UTF-8 で書くため,
 * タグファイルの項目を常に UTF-8 として変換する.
 * UTF-8 として正しくないバイト列 (Shift_JIS のソースファイルのキーワードなど) は U+FFFD になる
 *
 *	@return	変換した文字列
 */
std::wstring DecodeTagFileText(
	const char* pText		//!< [in] 項目のバイト列 (NUL 終端)
)
{
	std::wstring text;
	if( pText == NULL || pText[0] == '\0' ){
		return text;
	}
	const int length = ::MultiByteToWideChar( CP_UTF8, 0, pText, -1, NULL, 0 );
	if( length <= 1 ){
		return text;
	}
	text.resize( length );
	::MultiByteToWideChar( CP_UTF8, 0, pText, -1, &text[0], length );
	text.resize( length - 1 );	// 末尾の NUL を除く
	return text;
}

/*!
 * EncodeTagFileText - 検索するキーワードを, タグファイルの項目と比べられる UTF-8 のバイト列に変換する
 *
 * タグファイルの項目は UTF-8 で書かれているため, キーワードも UTF-8 にしてから
 * バイト列のまま比べる
 *
 *	@return	true: 変換した / false: UTF-8 に変換できない文字 (対になっていないサロゲート) を含む
 */
bool EncodeTagFileText(
	std::string* pText,			//!< [out] UTF-8 のバイト列
	const wchar_t* pSource		//!< [in] 変換する文字列 (NUL 終端)
)
{
	pText->clear();
	if( pSource == NULL || pSource[0] == L'\0' ){
		return true;
	}
	const int length = ::WideCharToMultiByte( CP_UTF8, WC_ERR_INVALID_CHARS, pSource, -1, NULL, 0, NULL, NULL );
	if( length <= 0 ){
		return false;
	}
	pText->resize( length );
	::WideCharToMultiByte( CP_UTF8, WC_ERR_INVALID_CHARS, pSource, -1, &(*pText)[0], length, NULL, NULL );
	pText->resize( length - 1 );	// 末尾の NUL を除く
	return true;
}
