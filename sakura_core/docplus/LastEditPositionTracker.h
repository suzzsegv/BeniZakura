/*!
 *	@file
 *	@brief	文書の最後に変更した位置の記録
 *
 * 文書のリスナーとして、テキストの変更の通知 (OnAfterTextChange) を受け取り、変更した位置 (論理位置) を記録する。
 * 変更のたびに記録を上書きするため、常に最後に変更した位置が残る。アンドゥ・リドゥの変更も対象とする。
 * 文書のクリア (ファイルの読み込み、閉じて (無題) など) で記録を消す。「最後に変更した位置へ移動」で使う。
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

#ifndef SAKURA_LASTEDITPOSITIONTRACKER_H_
#define SAKURA_LASTEDITPOSITIONTRACKER_H_

#include "doc/CDocListener.h"

class CEditDoc;

//! 文書の最後に変更した位置を記録する (「最後に変更した位置へ移動」で使う)
class LastEditPositionTracker : public CDocListenerEx
{
public:
	LastEditPositionTracker( CEditDoc* pDoc );

	virtual void OnAfterTextChange( const CLogicPoint& rChangedPosition );	// テキストの変更を受け取り、変更した位置を記録する
	void Clear();	// 記録を消す
	bool GetLastEditPosition( CLogicPoint* pPosition ) const;	// 最後に変更した位置を返す

private:
	CLogicPoint	m_lastEditPosition;		//!< 最後に変更した位置 (論理位置)
	bool		m_hasLastEditPosition;	//!< 最後に変更した位置を記録しているか
};

#endif /* SAKURA_LASTEDITPOSITIONTRACKER_H_ */
