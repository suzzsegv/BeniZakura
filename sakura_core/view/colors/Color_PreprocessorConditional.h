/*!
 *	@file
 *	@brief	プリプロセッサの条件分岐の強調表示の色分け
 *
 * カーソル位置の #if などと、それに対応する #else・#endif などに、対括弧の強調表示の色を付ける。
 * 強調表示する位置は CEditView が登録し、このクラスは描画中の文字がその位置に含まれるかを判定する。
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

#ifndef SAKURA_COLOR_PREPROCESSORCONDITIONAL_H_
#define SAKURA_COLOR_PREPROCESSORCONDITIONAL_H_

#include "view/colors/CColorStrategy.h"

//! プリプロセッサの条件分岐の強調表示
class Color_PreprocessorConditional : public CColorStrategy {
public:
	Color_PreprocessorConditional();

	virtual EColorIndexType GetStrategyColor() const{ return COLORIDX_BRACKET_PAIR; }
	virtual void InitStrategyStatus(){}

	bool BeginColorEx( const CStringRef& rLine, int position, const CLayout* pLayout );
	virtual bool EndColor( const CStringRef& rLine, int position );

private:
	int highlightEnd;	//!< 強調表示の終わりの次の位置 (論理行の先頭からの文字数)
};

#endif /* SAKURA_COLOR_PREPROCESSORCONDITIONAL_H_ */
