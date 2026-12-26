/*!
 *	@file
 *	@brief	プリプロセッサの条件分岐の強調表示の位置の登録
 *
 * カーソルが #if などの上にあるとき、対応する #else・#endif などを探し、強調表示する位置として登録する。
 * 登録の内容が変わった行だけを描き直す。色は、通常の描画の中で Color_PreprocessorConditional が付ける。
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
#include "doc/CEditDoc.h"
#include "doc/layout/CLayout.h"
#include "util/PreprocessorConditional.h"
#include "window/CEditWnd.h"
#include <algorithm>

/*!
 * operator== - 強調表示する条件指令の位置が同じかを返す
 *
 *	@return true: 同じ / false: 異なる
 */
static bool operator==(
	const PreprocessorConditionalPosition& rLeft,	//!< [in] 比較する位置
	const PreprocessorConditionalPosition& rRight	//!< [in] 比較する位置
)
{
	return rLeft.line == rRight.line && rLeft.start == rRight.start && rLeft.end == rRight.end;
}

/*!
 * ParseLayoutConditional - レイアウト行から条件指令を取り出す
 *
 * 論理行の先頭ではないレイアウト行と、ブロックコメントの途中から始まる行は、条件指令ではないとみなす
 *
 *	@return 条件指令の種類と位置
 */
static PreprocessorConditional ParseLayoutConditional(
	const CLayout* pLayout	//!< [in] レイアウト行
)
{
	const EColorIndexType colorIndexPrev = pLayout->GetColorIndexPrev();
	if( pLayout->GetLogicOffset() != 0 || colorIndexPrev == COLORIDX_BLOCK1 || colorIndexPrev == COLORIDX_BLOCK2 ){
		const PreprocessorConditional none = { PREPROCESSOR_CONDITIONAL_TYPE__NONE, 0, 0 };
		return none;
	}
	const CDocLine* pDocLine = pLayout->GetDocLineRef();
	return ParsePreprocessorConditional( pDocLine->GetPtr(), pDocLine->GetLengthWithEOL() );
}

/*!
 * AddGroupMembers - 起点の行から一方向にたどり、同じ組の条件指令の位置を追加する
 *
 * 組の端、またはファイルの端に達したら終わる
 */
static void AddGroupMembers(
	const CLayout* pStartLayout,								//!< [in] 起点のレイアウト行
	PreprocessorConditionalType startType,						//!< [in] 起点の条件指令の種類
	PreprocessorSearchDirection direction,						//!< [in] たどる向き
	std::vector<PreprocessorConditionalPosition>& rPositions	//!< [in, out] 条件指令の位置
)
{
	PreprocessorConditionalMatcher matcher( startType, direction );
	const CLayout* pLayout = pStartLayout;
	while( !matcher.IsFinished() ){
		pLayout = ( direction == PREPROCESSOR_SEARCH_DIRECTION__FORWARD ) ? pLayout->GetNextLayout() : pLayout->GetPrevLayout();
		if( pLayout == NULL ){
			break;
		}
		const PreprocessorConditional conditional = ParseLayoutConditional( pLayout );
		if( matcher.MatchNext( conditional.type ) ){
			const PreprocessorConditionalPosition position = { pLayout->GetLogicLineNo(), conditional.start, conditional.end };
			rPositions.push_back( position );
		}
	}
}

/*!
 * CEditView::UpdatePreprocessorConditionalHighlight - 条件指令の強調表示を、現在のカーソル位置に合わせて更新する
 *
 * 強調表示する位置を登録し直し、登録の内容が変わった場合は、変わった行を描き直す
 * 描画を止めている場合と、アンドゥ・リドゥの実行中は、何もしない
 */
void CEditView::UpdatePreprocessorConditionalHighlight()
{
	if( m_bDoing_UndoRedo || !GetDrawSwitch() ){
		return;
	}

	std::vector<PreprocessorConditionalPosition> positions;
	if( CanHighlightPreprocessorConditional() ){
		positions = FindPreprocessorConditionalGroup();
	}
	if( positions == m_preprocessorConditionalPositions ){
		return;
	}
	positions.swap( m_preprocessorConditionalPositions );

	// 入れ替えた後の positions は、前の登録である
	const std::vector<PreprocessorConditionalPosition>& rNewPositions = m_preprocessorConditionalPositions;
	for( const PreprocessorConditionalPosition& rPosition : positions ){
		if( std::find( rNewPositions.begin(), rNewPositions.end(), rPosition ) == rNewPositions.end() ){
			RedrawLogicLine( rPosition.line );
		}
	}
	for( const PreprocessorConditionalPosition& rPosition : rNewPositions ){
		if( std::find( positions.begin(), positions.end(), rPosition ) == positions.end() ){
			RedrawLogicLine( rPosition.line );
		}
	}
}

/*!
 * CEditView::IsPreprocessorConditionalHighlighted - 指定位置の文字が、強調表示する条件指令に含まれるかを返す
 *
 * 文字を編集した直後は、登録した位置が古い場合がある。このため、行の文字列が登録の内容と一致する場合だけ
 * 含まれるとみなす
 *
 *	@return true: 含まれる / false: 含まれない
 */
bool CEditView::IsPreprocessorConditionalHighlighted(
	const CLayout* pLayout,		//!< [in] 文字があるレイアウト行
	int position				//!< [in] 文字の位置 (論理行の先頭からの文字数)
) const
{
	for( const PreprocessorConditionalPosition& rRegistered : m_preprocessorConditionalPositions ){
		if( rRegistered.line == pLayout->GetLogicLineNo() && rRegistered.start <= position && position < rRegistered.end ){
			const CDocLine* pDocLine = pLayout->GetDocLineRef();
			const PreprocessorConditional conditional = ParsePreprocessorConditional( pDocLine->GetPtr(), pDocLine->GetLengthWithEOL() );
			return conditional.type != PREPROCESSOR_CONDITIONAL_TYPE__NONE
				&& conditional.start == rRegistered.start
				&& conditional.end == rRegistered.end;
		}
	}
	return false;
}

/*!
 * CEditView::CanHighlightPreprocessorConditional - 条件指令を強調表示する状態かを返す
 *
 * 色分け表示の設定、テキストの選択、フォーカス、アクティブな分割画面かどうかで判定する
 *
 *	@return true: 強調表示する / false: 強調表示しない
 */
bool CEditView::CanHighlightPreprocessorConditional() const
{
	return m_pTypeData->m_ColorInfoArr[COLORIDX_BRACKET_PAIR].m_bDisp
		&& m_pTypeData->m_ColorInfoArr[COLORIDX_COMMENT2].m_bDisp
		&& !GetSelectionInfo().IsTextSelected()
		&& !GetSelectionInfo().m_bDrawSelectArea
		&& m_bDrawBracketPairFlag
		&& m_pcEditDoc->m_pcEditWnd->m_nActivePaneIndex == m_nMyIndex;
}

/*!
 * CEditView::FindPreprocessorConditionalGroup - カーソル位置の条件指令と同じ組の条件指令を探す
 *
 *	@return 同じ組の条件指令の位置。強調表示するものがない場合は空
 */
std::vector<PreprocessorConditionalPosition> CEditView::FindPreprocessorConditionalGroup() const
{
	std::vector<PreprocessorConditionalPosition> positions;

	const CLayoutPoint caretLayoutPosition = GetCaret().GetCaretLayoutPos();
	const CLayout* pLayout = m_pcEditDoc->m_cLayoutMgr.SearchLineByLayoutY( caretLayoutPosition.GetY2() );
	while( pLayout != NULL && pLayout->GetLogicOffset() != 0 ){
		pLayout = pLayout->GetPrevLayout();
	}
	if( pLayout == NULL ){
		return positions;
	}

	const PreprocessorConditional conditional = ParseLayoutConditional( pLayout );
	if( conditional.type == PREPROCESSOR_CONDITIONAL_TYPE__NONE ){
		return positions;
	}
	CLogicPoint caretLogicPosition;
	m_pcEditDoc->m_cLayoutMgr.LayoutToLogic( caretLayoutPosition, &caretLogicPosition );
	if( caretLogicPosition.x < conditional.start || conditional.end < caretLogicPosition.x ){
		return positions;
	}

	const PreprocessorConditionalPosition caretConditional = { pLayout->GetLogicLineNo(), conditional.start, conditional.end };
	positions.push_back( caretConditional );
	AddGroupMembers( pLayout, conditional.type, PREPROCESSOR_SEARCH_DIRECTION__BACKWARD, positions );
	AddGroupMembers( pLayout, conditional.type, PREPROCESSOR_SEARCH_DIRECTION__FORWARD, positions );
	if( positions.size() == 1 ){
		// 対応する条件指令がない
		positions.clear();
	}
	else{
		// カーソルが同じ組の中で移動したときに、登録の内容が変わらないようにする
		std::sort( positions.begin(), positions.end(),
			[]( const PreprocessorConditionalPosition& rLeft, const PreprocessorConditionalPosition& rRight ){
				return rLeft.line < rRight.line;
			}
		);
	}
	return positions;
}

/*!
 * CEditView::FindNextPreprocessorConditional - カーソル位置の条件指令と同じ組の、次の条件指令の位置を返す
 *
 * カーソルが組の末尾の条件指令にある場合は、組の先頭の条件指令の位置を返す
 *
 *	@return true: 位置を返却 / false: カーソルが条件指令の上にない、または対応する条件指令がない
 */
bool CEditView::FindNextPreprocessorConditional(
	CLayoutPoint* pLayoutPosition	//!< [out] 次の条件指令の '#' の位置 (レイアウト座標)
) const
{
	const std::vector<PreprocessorConditionalPosition> positions = FindPreprocessorConditionalGroup();
	if( positions.empty() ){
		return false;
	}

	CLogicPoint caretLogicPosition;
	m_pcEditDoc->m_cLayoutMgr.LayoutToLogic( GetCaret().GetCaretLayoutPos(), &caretLogicPosition );

	// positions は行の順に並んでいる
	PreprocessorConditionalPosition next = positions.front();
	for( const PreprocessorConditionalPosition& rPosition : positions ){
		if( caretLogicPosition.y < rPosition.line ){
			next = rPosition;
			break;
		}
	}
	m_pcEditDoc->m_cLayoutMgr.LogicToLayout( CLogicPoint( CLogicInt( next.start ), next.line ), pLayoutPosition );
	return true;
}

/*!
 * CEditView::RedrawLogicLine - 指定した論理行のうち、表示範囲にある部分を描き直す
 */
void CEditView::RedrawLogicLine(
	CLogicInt line		//!< [in] 論理行番号 (0 開始)
)
{
	if( line >= m_pcEditDoc->m_cDocLineMgr.GetLineCount() ){
		return;
	}

	CLayoutPoint layoutPosition;
	m_pcEditDoc->m_cLayoutMgr.LogicToLayout( CLogicPoint( CLogicInt(0), line ), &layoutPosition );
	const CLayoutInt firstLine = layoutPosition.GetY2();
	CLayoutInt lastLine = firstLine;
	const CLayout* pLayout = m_pcEditDoc->m_cLayoutMgr.SearchLineByLayoutY( firstLine );
	while( pLayout != NULL && ( pLayout = pLayout->GetNextLayout() ) != NULL && pLayout->GetLogicLineNo() == line ){
		lastLine++;
	}

	const CLayoutInt top = t_max( firstLine, GetTextArea().GetViewTopLine() );
	const CLayoutInt bottom = t_min( lastLine, GetTextArea().GetBottomLine() );
	if( top > bottom ){
		return;
	}

	PAINTSTRUCT paintStruct;
	paintStruct.rcPaint.left = GetTextArea().GetAreaLeft();
	paintStruct.rcPaint.right = GetTextArea().GetAreaRight();
	paintStruct.rcPaint.top = GetTextArea().GenerateYPx( top );
	paintStruct.rcPaint.bottom = GetTextArea().GenerateYPx( bottom + CLayoutInt(1) );

	HDC deviceContext = GetDC();
	OnPaint( deviceContext, &paintStruct, FALSE );
	ReleaseDC( deviceContext );
}
