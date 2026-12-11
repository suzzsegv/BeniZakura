/*!
 *	@file
 *	@brief	外部の実行ファイルの検索
 *
 * 外部の実行ファイルを、探す場所ごとの関数で探す。
 * 紅桜のフォルダ (同梱の実行ファイル)、環境変数 PATH のうち絶対パスのフォルダ、その両方の順、の 3 通りがある。
 * 相対名で CreateProcess() に渡すと、カレントディレクトリなどに置かれた同名の実行ファイルが
 * 起動される恐れがあるため、見つけたフルパスで起動するために使う。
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

#ifndef SAKURA_EXECUTABLESEARCH_H_
#define SAKURA_EXECUTABLESEARCH_H_

#include <string>

bool FindExecutableInPath( const std::wstring& rFileName, std::wstring* pFullPath );	// 環境変数 PATH の絶対パスのフォルダから、実行ファイルを探す
bool FindExecutableInEditorFolder( const std::wstring& rFileName, std::wstring* pFullPath );	// 紅桜のフォルダから、実行ファイルを探す
bool FindExecutableInEditorFolderOrPath( const std::wstring& rFileName, std::wstring* pFullPath );	// 紅桜のフォルダ、環境変数 PATH の絶対パスのフォルダの順に、実行ファイルを探す

#endif /* SAKURA_EXECUTABLESEARCH_H_ */
