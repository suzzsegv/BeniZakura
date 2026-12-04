/*!
 *	@file
 *	@brief	TAB 記号・改行記号の表示の順送り切り替え
 *
 * 「TAB・改行記号の表示／非表示」コマンドで使う、次の表示状態を決める処理。
 * TAB のみ表示 → 改行のみ表示 → TAB + 改行を表示 → TAB + 改行を非表示 → TAB のみ表示 … の順に切り替える。
 * 紅桜の共有データやウィンドウに依存せず、単体テストからも利用できるようにしている。
 * (プリコンパイル済みヘッダー StdAfx.h を使用しない)
 *
 *	@author	Claude Opus 5.5
 *	@date	2026/12/04 新規作成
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

#ifndef SAKURA_TABEOLDISPCYCLE_H_
#define SAKURA_TABEOLDISPCYCLE_H_

void GetNextTabEolDisp( bool bTabDisp, bool bEolDisp, bool* pbNextTabDisp, bool* pbNextEolDisp );

#endif /* SAKURA_TABEOLDISPCYCLE_H_ */
