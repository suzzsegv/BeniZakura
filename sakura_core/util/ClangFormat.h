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

#ifndef SAKURA_CLANGFORMAT_H_
#define SAKURA_CLANGFORMAT_H_

#include <Windows.h>
#include <string>

//! clang-format の実行の指定
struct ClangFormatOptions {
	std::wstring	assumeFilePath;		//!< --assume-filename に指定するパス (空なら指定しない)
	bool			useStyleFile;		//!< true: -style=file / false: マクロと同じスタイルを直接指定する
	int				firstLine;			//!< 整形する最初の行 (1 から数える)
	int				lastLine;			//!< 整形する最後の行 (1 から数える)
};

std::wstring BuildClangFormatArguments( const std::wstring& rExecutablePath, const ClangFormatOptions& rOptions );	// clang-format のコマンドライン引数を組み立てる
bool FindClangFormatStyleFile( const std::wstring& rFilePath );	// ファイルのフォルダから上の階層に、clang-format のスタイルファイルがあるか調べる

#endif /* SAKURA_CLANGFORMAT_H_ */
