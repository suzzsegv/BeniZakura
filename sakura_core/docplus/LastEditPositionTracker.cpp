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

#include "StdAfx.h"
#include "docplus/LastEditPositionTracker.h"
#include "doc/CEditDoc.h"

/*!
 * LastEditPositionTracker::LastEditPositionTracker - 記録がない状態で作成し、文書を観察し始める
 */
LastEditPositionTracker::LastEditPositionTracker(
	CEditDoc*	pDoc		//!< [in] 観察する文書
)
: CDocListenerEx( pDoc )
, m_lastEditPosition( CLogicInt(-1), CLogicInt(-1) )
, m_hasLastEditPosition( false )
{
}

/*!
 * LastEditPositionTracker::OnAfterTextChange - テキストの変更を受け取り、変更した位置を記録する
 *
 * 文書のテキストを変更するたびに、変更の基本関数 (CEditView の挿入・削除・置換) から通知される。記録を上書きする。
 */
void LastEditPositionTracker::OnAfterTextChange(
	const CLogicPoint&	rChangedPosition	//!< [in] 変更した位置 (論理位置)
)
{
	m_lastEditPosition = rChangedPosition;
	m_hasLastEditPosition = true;
}

/*!
 * LastEditPositionTracker::Clear - 記録を消す
 *
 * 文書のクリア (ファイルの読み込み、閉じて (無題) など) のときに、CEditDoc::Clear() から呼ぶ。
 */
void LastEditPositionTracker::Clear()
{
	m_lastEditPosition.Set( CLogicInt(-1), CLogicInt(-1) );
	m_hasLastEditPosition = false;
}

/*!
 * LastEditPositionTracker::GetLastEditPosition - 最後に変更した位置を返す
 *
 *	@return true: 位置を返却 / false: 記録がない
 */
bool LastEditPositionTracker::GetLastEditPosition(
	CLogicPoint*	pPosition		//!< [out] 最後に変更した位置 (論理位置)
) const
{
	if( !m_hasLastEditPosition ){
		return false;
	}
	*pPosition = m_lastEditPosition;
	return true;
}
