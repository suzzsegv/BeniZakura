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

#ifndef SAKURA_UNDOLINEMODIFIED_H_
#define SAKURA_UNDOLINEMODIFIED_H_

bool CanRestoreLineModifiedOnUndo( int targetIndex, int noModifiedIndex );
bool CanRestoreLineModifiedOnRedo( int targetIndex, int noModifiedIndex );
int CountTextLines( const wchar_t* pText, int length );

#endif /* SAKURA_UNDOLINEMODIFIED_H_ */
