/*!
 *	@file
 *	@brief	clang-format による整形の、画面に依存しない処理
 *
 * clang-format のコマンドラインの組み立てと、スタイルファイル (.clang-format / _clang-format) の検索を行う。
 * 「整形 (clang-format)」コマンド (CViewCommander::Command_ClangFormat) から使う。
 *
 * プリコンパイル済みヘッダー (StdAfx.h) は使用しない (単体テストからも単独でビルドするため)。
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

#include "util/ClangFormat.h"

//! スタイルファイルがない場合に使うスタイル (従来のマクロ tools/clang-format.js と同じ)
static const wchar_t DEFAULT_STYLE[] = L"{BasedOnStyle: WebKit, TabWidth: 4, UseTab: Always}";

/*!
 * BuildClangFormatArguments - clang-format のコマンドライン引数を組み立てる
 *
 * 実行ファイルのパスと、ClangFormatOptions の指定から、CreateProcess() に渡すコマンドラインを作る。
 * パスは " で囲む。行の範囲は --lines で指定する。スタイルを直接指定する場合は、マクロと同じスタイルを指定する。
 *
 *	@return コマンドライン
 */
std::wstring BuildClangFormatArguments(
	const std::wstring&			rExecutablePath,	//!< [in] clang-format.exe のパス
	const ClangFormatOptions&	rOptions			//!< [in] 実行の指定
)
{
	std::wstring commandLine = L"\"" + rExecutablePath + L"\"";
	commandLine += L" --lines=" + std::to_wstring( rOptions.firstLine ) + L":" + std::to_wstring( rOptions.lastLine );
	if( !rOptions.assumeFilePath.empty() ){
		commandLine += L" \"--assume-filename=" + rOptions.assumeFilePath + L"\"";
	}
	if( rOptions.useStyleFile ){
		commandLine += L" -style=file";
	}else{
		commandLine += L" \"-style=";
		commandLine += DEFAULT_STYLE;
		commandLine += L"\"";
	}
	return commandLine;
}

/*!
 * FindClangFormatStyleFile - ファイルのフォルダから上の階層に、clang-format のスタイルファイルがあるか調べる
 *
 * ".clang-format" または "_clang-format" を、ファイルのフォルダから親フォルダへ順に探す。
 *
 *	@return true: 見つかった / false: 見つからない
 */
bool FindClangFormatStyleFile(
	const std::wstring&	rFilePath		//!< [in] 文書のファイルのパス
)
{
	static const wchar_t* const STYLE_FILE_NAMES[] = { L".clang-format", L"_clang-format" };

	std::wstring folder = rFilePath;
	for( ;; ){
		// 末尾の要素 (ファイル名、またはフォルダ名) を取り除いて、親フォルダにする
		const size_t separator = folder.find_last_of( L"\\/" );
		if( std::wstring::npos == separator ){
			return false;
		}
		folder.erase( separator );
		if( folder.empty() ){
			return false;
		}
		for( size_t i = 0; i < sizeof( STYLE_FILE_NAMES ) / sizeof( STYLE_FILE_NAMES[0] ); i++ ){
			const std::wstring candidate = folder + L"\\" + STYLE_FILE_NAMES[i];
			const DWORD attributes = ::GetFileAttributesW( candidate.c_str() );
			if( INVALID_FILE_ATTRIBUTES != attributes && 0 == ( attributes & FILE_ATTRIBUTE_DIRECTORY ) ){
				return true;
			}
		}
	}
}
