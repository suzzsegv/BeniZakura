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

#include "func/FunctionKeyMenu.h"

/*!
 * GetFunctionKeyIndex - 仮想キーコードから、ファンクションキーの番号を返す
 *
 *	@return ファンクションキーの番号 (VK_F1 = 0～VK_F12 = 11) / F1～F12 以外は -1
 */
int GetFunctionKeyIndex(
	int		virtualKeyCode		//!< [in] 仮想キーコード
)
{
	if( VK_F1 <= virtualKeyCode && virtualKeyCode <= VK_F12 ){
		return virtualKeyCode - VK_F1;
	}
	return -1;
}

/*!
 * GetFunctionKeyMenuPlacement - ファンクションバーのボタンに合わせた、メニューの表示位置を返す
 *
 * ファンクションバーが下にある場合は、メニューの下辺をボタンの上辺に、左辺をボタンの左辺に合わせる。
 * 上にある場合は、メニューの上辺をボタンの下辺に、左辺をボタンの左辺に合わせる。
 *
 *	@return メニューの表示位置と揃え方
 */
FunctionKeyMenuPlacement GetFunctionKeyMenuPlacement(
	const RECT&	rButtonRect,			//!< [in] ボタンの矩形 (スクリーン座標)
	bool		isFunctionBarAtTop		//!< [in] true: ファンクションバーが上 / false: 下
)
{
	FunctionKeyMenuPlacement placement;
	placement.position.x = rButtonRect.left;
	if( isFunctionBarAtTop ){
		placement.position.y = rButtonRect.bottom;
		placement.alignFlags = TPM_LEFTALIGN | TPM_TOPALIGN;
	}else{
		placement.position.y = rButtonRect.top;
		placement.alignFlags = TPM_LEFTALIGN | TPM_BOTTOMALIGN;
	}
	return placement;
}
