#include "StdAfx.h"
#include "docplus/CModifyManager.h"
#include "doc/CEditDoc.h"
#include "doc/logic/CDocLineMgr.h"
#include "doc/logic/CDocLine.h"


void CModifyManager::OnAfterSave(const SSaveInfo& sSaveInfo)
{
	CEditDoc* pcDoc = GetListeningDoc();

	// 行変更状態をすべてリセット
	CModifyVisitor().ResetAllModifyFlag(&pcDoc->m_cDocLineMgr);
}



bool CModifyVisitor::IsLineModified(const CDocLine* pcDocLine) const
{
	return pcDocLine->m_sMark.m_cModified;
}
void CModifyVisitor::SetLineModified(CDocLine* pcDocLine, bool bModified)
{
	pcDocLine->m_sMark.m_cModified = bModified;
}

/*!
 * CModifyVisitor::GetLineModifiedRange - 連続した行の変更フラグを取得する
 *
 * 指定行から指定した数の行の変更フラグを、順に配列に格納する。
 * 文書の最後の行を越える分は格納しない (配列は指定した数より短くなる)。
 */
void CModifyVisitor::GetLineModifiedRange(
	const CDocLineMgr*	pDocLineMgr,		//!< [in] 文書の行の管理
	CLogicInt			firstLine,			//!< [in] 最初の行 (論理行)
	CLogicInt			lineCount,			//!< [in] 行の数
	std::vector<bool>*	pLineModified		//!< [out] 行の変更フラグ
) const
{
	pLineModified->clear();
	const CDocLine* pDocLine = pDocLineMgr->GetLine( firstLine );
	for( int i = 0; i < (Int)lineCount && pDocLine; ++i ){
		pLineModified->push_back( IsLineModified( pDocLine ) );
		pDocLine = pDocLine->GetNextLine();
	}
}

/*!
 * CModifyVisitor::SetLineModifiedRange - 連続した行の変更フラグを設定する
 *
 * 指定行から、配列の要素の数と指定した最大の数の少ない方の行に、変更フラグを順に設定する。
 * 文書の最後の行を越える分は設定しない。
 */
void CModifyVisitor::SetLineModifiedRange(
	CDocLineMgr*				pDocLineMgr,	//!< [in] 文書の行の管理
	CLogicInt					firstLine,		//!< [in] 最初の行 (論理行)
	CLogicInt					maxLineCount,	//!< [in] 設定する行の最大の数
	const std::vector<bool>&	rLineModified	//!< [in] 行の変更フラグ
)
{
	int count = (int)rLineModified.size();
	if( (Int)maxLineCount < count ){
		count = (Int)maxLineCount;
	}
	CDocLine* pDocLine = pDocLineMgr->GetLine( firstLine );
	for( int i = 0; i < count && pDocLine; ++i ){
		SetLineModified( pDocLine, rLineModified[i] );
		pDocLine = pDocLine->GetNextLine();
	}
}

/* 行変更状態をすべてリセット */
/*
  ・変更フラグCDocLineオブジェクト作成時にはTRUEである
  ・変更回数はCDocLineオブジェクト作成時には1である

  ファイルを読み込んだときは変更フラグを FALSEにする
  ファイルを読み込んだときは変更回数を 0にする

  ファイルを上書きした時は変更フラグを FALSEにする
  ファイルを上書きした時は変更回数は変えない

  変更回数はUndoしたときに-1される
  変更回数が0になった場合は変更フラグをFALSEにする
*/
void CModifyVisitor::ResetAllModifyFlag(CDocLineMgr* pcDocLineMgr)
{
	CDocLine* pDocLine = pcDocLineMgr->GetDocLineTop();
	while( pDocLine ){
		CDocLine* pDocLineNext = pDocLine->GetNextLine();
		SetLineModified(pDocLine, false);
		pDocLine = pDocLineNext;
	}
}


