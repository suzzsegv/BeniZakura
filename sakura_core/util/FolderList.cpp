/*!
 *	@file
 *	@brief	';' 区切りのフォルダの一覧 (環境変数 PATH の形式) の分解
 *
 * 環境変数 PATH の形式の文字列を、フォルダのパスの一覧に分ける。
 * 実行ファイルの検索 (util/ExecutableSearch) から使う。
 *
 * プリコンパイル済みヘッダー (StdAfx.h) は使用しない (単体テストからも単独でビルドするため)。
 *
 *	@author	Claude Opus 5.5
 *	@date	2026/12/11 新規作成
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

#include "util/FolderList.h"

/*!
 * SplitFolderList - 環境変数 PATH の形式の文字列を、フォルダのパスに分ける
 *
 * ';' で分け、前後の '"' を取り除く。空文字列のフォルダは結果に含めない。
 * 相対パスかどうかは判定しない (呼び出し元で判定する)。
 *
 *	@return フォルダのパスの一覧 (PATH に書かれた順)
 */
std::vector<std::wstring> SplitFolderList(
	const std::wstring&	rFolderList		//!< [in] ';' 区切りのフォルダの一覧 (例: 環境変数 PATH の値)
)
{
	std::vector<std::wstring> folders;
	size_t start = 0;
	for( ;; ){
		size_t end = rFolderList.find( L';', start );
		const bool isLast = ( std::wstring::npos == end );
		if( isLast ){
			end = rFolderList.length();
		}
		std::wstring folder = rFolderList.substr( start, end - start );

		// 前後の " を取り除く
		if( 2 <= folder.length() && L'"' == folder[0] && L'"' == folder[folder.length() - 1] ){
			folder = folder.substr( 1, folder.length() - 2 );
		}
		if( !folder.empty() ){
			folders.push_back( folder );
		}
		if( isLast ){
			break;
		}
		start = end + 1;
	}
	return folders;
}
