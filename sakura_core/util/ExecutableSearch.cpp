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

#include "StdAfx.h"
#include "util/ExecutableSearch.h"
#include "util/FolderList.h"
#include "util/file.h"
#include "util/module.h"
#include <vector>

/*!
 * IsExecutableFile - 指定したパスに、実行ファイルの候補となるファイルがあるか調べる
 *
 * GetFileAttributesW() で、存在して、フォルダではないことを確かめる。
 *
 *	@return true: ファイルがある / false: ない、またはフォルダ
 */
static bool IsExecutableFile(
	const std::wstring&	rPath			//!< [in] 調べるパス
)
{
	const DWORD attributes = ::GetFileAttributesW( rPath.c_str() );
	return INVALID_FILE_ATTRIBUTES != attributes && 0 == ( attributes & FILE_ATTRIBUTE_DIRECTORY );
}

/*!
 * FindExecutableInPath - 環境変数 PATH の絶対パスのフォルダから、実行ファイルを探す
 *
 * PATH を SplitFolderList() でフォルダに分け、相対パスのフォルダ (".", "bin" など) は探さない。
 * カレントディレクトリなどに置かれた同名の実行ファイルを起動しないためである。
 *
 *	@return true: 見つかった / false: 見つからない
 */
bool FindExecutableInPath(
	const std::wstring&	rFileName,		//!< [in] 実行ファイルの名前 (例: L"thg.exe")
	std::wstring*		pFullPath		//!< [out] 見つかった実行ファイルのパス
)
{
	const DWORD environmentLength = ::GetEnvironmentVariableW( L"PATH", NULL, 0 );
	if( 0 == environmentLength ){
		return false;
	}
	std::vector<wchar_t> environmentPath( environmentLength + 1, L'\0' );
	::GetEnvironmentVariableW( L"PATH", &environmentPath[0], environmentLength );

	const std::vector<std::wstring> folders = SplitFolderList( &environmentPath[0] );
	for( size_t i = 0; i < folders.size(); i++ ){
		std::wstring folder = folders[i];
		if( _IS_REL_PATH( folder.c_str() ) ){
			continue;
		}
		if( L'\\' != folder[folder.length() - 1] ){
			folder += L'\\';
		}
		const std::wstring candidate = folder + rFileName;
		if( IsExecutableFile( candidate ) ){
			*pFullPath = candidate;
			return true;
		}
	}
	return false;
}

/*!
 * FindExecutableInEditorFolder - 紅桜のフォルダから、実行ファイルを探す
 *
 * 紅桜の実行ファイル (BeniZakura.exe) と同じフォルダに、指定した名前のファイルがあるかを調べる。
 * 同じ名前のフォルダは、実行ファイルとみなさない。
 *
 *	@return true: 見つかった / false: 見つからない
 */
bool FindExecutableInEditorFolder(
	const std::wstring&	rFileName,		//!< [in] 実行ファイルの名前 (例: L"diff.exe")
	std::wstring*		pFullPath		//!< [out] 見つかった実行ファイルのパス
)
{
	wchar_t candidate[_MAX_PATH];
	GetExedir( candidate, rFileName.c_str() );
	if( !IsExecutableFile( candidate ) ){
		return false;
	}
	*pFullPath = candidate;
	return true;
}

/*!
 * FindExecutableInEditorFolderOrPath - 紅桜のフォルダ、環境変数 PATH の絶対パスのフォルダの順に、実行ファイルを探す
 *
 * 紅桜のフォルダを先に探すため、紅桜に同梱した実行ファイルを、PATH にあるものより優先して使う。
 * PATH の相対パスのフォルダは探さない (FindExecutableInPath() と同じ)。
 *
 *	@return true: 見つかった / false: 見つからない
 */
bool FindExecutableInEditorFolderOrPath(
	const std::wstring&	rFileName,		//!< [in] 実行ファイルの名前 (例: L"clang-format.exe")
	std::wstring*		pFullPath		//!< [out] 見つかった実行ファイルのパス
)
{
	if( FindExecutableInEditorFolder( rFileName, pFullPath ) ){
		return true;
	}
	return FindExecutableInPath( rFileName, pFullPath );
}
