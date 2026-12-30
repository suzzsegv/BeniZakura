/*!
 *	@file
 *	@brief	1 行の書き換えの内容と、書き換えの後の位置の計算
 *
 * 文書の書き換えは、呼び出し元 (CViewCommander::ApplyLineEdits) で行う。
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

#include "util/LineEdit.h"

/*!
 * GetPositionAfterEdit - 書き換えの後の、同じ文字の位置を返す
 *
 * 削除した文字列の中の位置は、削除した位置にする
 *
 *	@return 書き換えの後の位置 (行の先頭からの文字数)
 */
size_t GetPositionAfterEdit(
	size_t position,				//!< [in] 書き換えの前の位置 (行の先頭からの文字数)
	const LineEdit& rEdit,			//!< [in] その行の書き換えの内容
	bool isInsertedTextBefore		//!< [in] 挿入する位置と同じ場合に、挿入した文字列の後ろの位置にするか
)
{
	if( position < rEdit.position || ( position == rEdit.position && !isInsertedTextBefore ) ){
		return position;
	}
	if( position < rEdit.position + rEdit.deletedLength ){
		return rEdit.position + rEdit.insertedText.size();
	}
	return position - rEdit.deletedLength + rEdit.insertedText.size();
}
