/*!
 *	@file
 *	@brief	アンドゥ・リドゥでの行の変更フラグの復元の判定
 *
 * アンドゥ・リドゥで書き換えた行の変更フラグ (変更マーク) を、操作に記録した値に戻せるかを判定する。
 * 記録した値は、記録した時点の保存位置 (ファイルを開いた・保存した時点の、アンドゥバッファの位置) を基準にしているため、
 * 保存位置の側へ近づくアンドゥ・リドゥでだけ戻せる。挿入するテキストで変わる行の数も求める。
 *
 * プリコンパイル済みヘッダー (StdAfx.h) は使用しない (単体テストからも単独でビルドするため)。
 *
 *	@author	Claude Opus 5.5
 *	@date	2026/12/10 新規作成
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

#include "UndoLineModified.h"

/*!
 * CanRestoreLineModifiedOnUndo - アンドゥで、操作の前の変更フラグを戻せるかを返す
 *
 * 保存位置が有効で、アンドゥで戻る状態が保存位置と同じか後ろの場合に戻せる。
 * 保存位置より前へ戻る (保存位置から離れる) アンドゥでは、書き換えた行は保存した内容と異なるとみなす。
 *
 *	@return true: 戻せる / false: 戻せない (書き換えた行は変更ありのままにする)
 */
bool CanRestoreLineModifiedOnUndo(
	int	targetIndex,		//!< [in] アンドゥで戻る状態 (アンドゥの後の現在位置)
	int	noModifiedIndex		//!< [in] 保存位置 (無効の場合は -1)
)
{
	return 0 <= noModifiedIndex && noModifiedIndex <= targetIndex;
}

/*!
 * CanRestoreLineModifiedOnRedo - リドゥで、操作の後の変更フラグを戻せるかを返す
 *
 * 保存位置が有効で、リドゥで進む状態が保存位置と同じか前の場合に戻せる。
 * 保存位置より後ろへ進む (保存位置から離れる) リドゥでは、書き換えた行は保存した内容と異なるとみなす。
 *
 *	@return true: 戻せる / false: 戻せない (書き換えた行は変更ありのままにする)
 */
bool CanRestoreLineModifiedOnRedo(
	int	targetIndex,		//!< [in] リドゥで進む状態 (リドゥの後の現在位置)
	int	noModifiedIndex		//!< [in] 保存位置 (無効の場合は -1)
)
{
	return 0 <= noModifiedIndex && targetIndex <= noModifiedIndex;
}

/*!
 * CountTextLines - テキストを挿入したときに変わる行の数を返す
 *
 * 改行 (CRLF・LF・CR) の数 + 1 を返す。CRLF は 1 つの改行として数える。
 *
 *	@return 行の数
 */
int CountTextLines(
	const wchar_t*	pText,		//!< [in] テキスト
	int				length		//!< [in] テキストの長さ (文字数)
)
{
	int lineCount = 1;
	for( int i = 0; i < length; ++i ){
		if( pText[i] == L'\r' ){
			if( i + 1 < length && pText[i + 1] == L'\n' ){
				++i;
			}
			++lineCount;
		}
		else if( pText[i] == L'\n' ){
			++lineCount;
		}
	}
	return lineCount;
}
