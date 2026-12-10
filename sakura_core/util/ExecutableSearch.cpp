/*!
 *	@file
 *	@brief	環境変数 PATH からの実行ファイルの検索
 *
 * 環境変数 PATH のうち絶対パスのフォルダからだけ、実行ファイルを探す。
 * 相対名で CreateProcess() に渡すと、カレントディレクトリなどに置かれた同名の実行ファイルが
 * 起動される恐れがあるため、絶対パスで起動するために使う (Command_ExecThgAnnotate() と同じ探し方)。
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
#include "util/file.h"
#include <vector>

/*!
 * FindExecutableInAbsolutePath - 環境変数 PATH の絶対パスのフォルダから、実行ファイルを探す
 *
 * PATH を ';' で分け、前後の '"' を除き、相対パスのフォルダ (".", 空文字列など) は対象外とする。
 * カレントディレクトリなどに置かれた同名の実行ファイルを起動しないためである。
 *
 *	@return true: 見つかった / false: 見つからない
 */
bool FindExecutableInAbsolutePath(
	const std::wstring&	rFileName,		//!< [in] 実行ファイルの名前 (例: L"clang-format.exe")
	std::wstring*		pFullPath		//!< [out] 見つかった実行ファイルのパス
)
{
	const DWORD environmentLength = ::GetEnvironmentVariableW( L"PATH", NULL, 0 );
	if( 0 == environmentLength ){
		return false;
	}
	std::vector<wchar_t> environmentPath( environmentLength + 1, L'\0' );
	::GetEnvironmentVariableW( L"PATH", &environmentPath[0], environmentLength );

	const wchar_t* pCurrent = &environmentPath[0];
	while( L'\0' != *pCurrent ){
		const wchar_t* pEnd = wcschr( pCurrent, L';' );
		if( NULL == pEnd ){
			pEnd = pCurrent + wcslen( pCurrent );
		}
		std::wstring folder( pCurrent, pEnd );
		pCurrent = ( L';' == *pEnd ) ? pEnd + 1 : pEnd;

		// 前後の " を取り除く
		if( 2 <= folder.length() && L'"' == folder[0] && L'"' == folder[folder.length() - 1] ){
			folder = folder.substr( 1, folder.length() - 2 );
		}
		// 相対パス (".", 空文字列など) は対象外
		if( folder.empty() || _IS_REL_PATH( folder.c_str() ) ){
			continue;
		}
		if( L'\\' != folder[folder.length() - 1] ){
			folder += L'\\';
		}
		const std::wstring candidate = folder + rFileName;
		const DWORD attributes = ::GetFileAttributesW( candidate.c_str() );
		if( INVALID_FILE_ATTRIBUTES != attributes && 0 == ( attributes & FILE_ATTRIBUTE_DIRECTORY ) ){
			*pFullPath = candidate;
			return true;
		}
	}
	return false;
}
