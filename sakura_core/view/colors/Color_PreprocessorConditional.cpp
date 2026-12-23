/*!
 *	@file
 *	@brief	プリプロセッサの条件分岐の強調表示の色分け
 *
 * カーソル位置の #if などと、それに対応する #else・#endif などに、対括弧の強調表示の色を付ける。
 *
 *	@author	Claude Opus 5.6
 *	@date	2026/12/23 新規作成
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
#include "view/CEditView.h"
#include "view/colors/Color_PreprocessorConditional.h"
#include "util/PreprocessorConditional.h"

/*!
 * Color_PreprocessorConditional::Color_PreprocessorConditional - メンバー変数を初期化する
 */
Color_PreprocessorConditional::Color_PreprocessorConditional()
	: highlightEnd( 0 )
{
}

/*!
 * Color_PreprocessorConditional::BeginColorEx - 指定位置から強調表示の色を始めるかを返す
 *
 * 折り返しの途中から描き始める場合にも正しい色にするため、先頭の文字かどうかではなく、範囲に含まれるかで判定する
 *
 *	@return true: 始める / false: 始めない
 */
bool Color_PreprocessorConditional::BeginColorEx(
	const CStringRef& rLine,	//!< [in] 論理行の文字列
	int position,				//!< [in] 文字の位置 (論理行の先頭からの文字数)
	const CLayout* pLayout		//!< [in] 描画中のレイアウト行。NULL の場合は false を返す
)
{
	if( pLayout == NULL || !rLine.IsValid() ){
		return false;
	}
	const CEditView* pView = CColorStrategyPool::getInstance()->GetCurrentView();
	if( !pView->IsPreprocessorConditionalHighlighted( pLayout, position ) ){
		return false;
	}
	highlightEnd = ParsePreprocessorConditional( rLine.GetPtr(), rLine.GetLength() ).end;
	return true;
}

/*!
 * Color_PreprocessorConditional::EndColor - 指定位置で強調表示の色を終えるかを返す
 *
 *	@return true: 終える / false: 続ける
 */
bool Color_PreprocessorConditional::EndColor(
	const CStringRef& rLine,	//!< [in] 論理行の文字列
	int position				//!< [in] 文字の位置 (論理行の先頭からの文字数)
)
{
	return highlightEnd <= position;
}
