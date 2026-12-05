/*!
 *	@file
 *	@brief	ファンクションキーで表示するメニューの、ファンクションバーのボタンに合わせた表示位置
 *
 * 仮想キーコードからファンクションキー (F1～F12) の番号を求める。
 * ファンクションバーのボタンの矩形から、メニューの左辺をボタンの左辺に、メニューの下辺をボタンの上辺に
 * (ファンクションバーが上にある場合は、メニューの上辺をボタンの下辺に) 合わせる表示位置を求める。
 *
 * プリコンパイル済みヘッダー (StdAfx.h) は使用しない (単体テストからも単独でビルドするため)。
 *
 *	@author	Claude Opus 5.5
 *	@date	2026/12/05 新規作成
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

#ifndef SAKURA_FUNCTIONKEYMENU_H_
#define SAKURA_FUNCTIONKEYMENU_H_

#include <Windows.h>

//! ファンクションバーのボタンに合わせたメニューの表示位置
struct FunctionKeyMenuPlacement {
	POINT	position;		//!< TrackPopupMenuEx() に指定する位置 (スクリーン座標)
	UINT	alignFlags;		//!< TrackPopupMenuEx() に指定する揃え方 (TPM_LEFTALIGN など)
};

int GetFunctionKeyIndex( int virtualKeyCode );	// 仮想キーコードから、ファンクションキーの番号を返す
FunctionKeyMenuPlacement GetFunctionKeyMenuPlacement( const RECT& rButtonRect, bool isFunctionBarAtTop );	// ファンクションバーのボタンに合わせた、メニューの表示位置を返す

#endif /* SAKURA_FUNCTIONKEYMENU_H_ */
