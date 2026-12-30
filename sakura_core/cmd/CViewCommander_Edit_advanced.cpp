/*!	@file
@brief CViewCommanderクラスのコマンド(編集系 高度な操作(除単語/行操作))関数群

	2012/12/17	CViewCommander.cpp,CViewCommander_New.cppから分離
*/
/*
	Copyright (C) 1998-2001, Norio Nakatani
	Copyright (C) 2000-2001, jepro, genta, みつ
	Copyright (C) 2001, MIK, Stonee, Misaka, asa-o, novice, hor, YAZAKI
	Copyright (C) 2002, hor, YAZAKI, novice, genta, aroka, Azumaiya, minfu, MIK, oak, すなふき, Moca, ai
	Copyright (C) 2003, MIK, genta, かろと, zenryaku, Moca, ryoji, naoh, KEITA, じゅうじ
	Copyright (C) 2004, isearch, Moca, gis_dur, genta, crayonzen, fotomo, MIK, novice, みちばな, Kazika
	Copyright (C) 2005, genta, novice, かろと, MIK, Moca, D.S.Koba, aroka, ryoji, maru
	Copyright (C) 2006, genta, aroka, ryoji, かろと, fon, yukihane, Moca
	Copyright (C) 2007, ryoji, maru, Uchi
	Copyright (C) 2008, ryoji, nasukoji
	Copyright (C) 2009, ryoji, nasukoji
	Copyright (C) 2010, ryoji
	Copyright (C) 2011, ryoji
	Copyright (C) 2012, Moca, ryoji

	This source code is designed for sakura editor.
	Please contact the copyright holders to use this code for other purpose.
*/

#include "StdAfx.h"
#include "CViewCommander.h"
#include "CViewCommander_inline.h"

#include "uiparts/CWaitCursor.h"
#include "mem/CMemoryIterator.h"	// @@@ 2002.09.28 YAZAKI
#include "util/LineCommentToggle.h"
#include "util/LineIndent.h"
#include "util/LineMove.h"
#include "docplus/CBookmarkManager.h"


using namespace std; // 2002/2/3 aroka to here



/* インデント ver1 */
void CViewCommander::Command_INDENT( wchar_t wcChar, EIndentType eIndent )
{
	Command_INDENT( &wcChar, CLogicInt(1), eIndent );
	return;
}



/* インデント ver0 */
/*
	選択された各行の範囲の直前に、与えられた文字列( pData )を挿入する。
	@param eIndent インデントの種別
*/
void CViewCommander::Command_INDENT( const wchar_t* const pData, const CLogicInt nDataLen, EIndentType eIndent )
{
	if( nDataLen <= 0 ) return;

	CWaitCursor cWaitCursor( m_pCommanderView->GetHwnd() );
	CLayoutRange sSelectOld;		//範囲選択
	CLayoutPoint ptInserted;		//挿入後の挿入位置
	const struct IsIndentCharSpaceTab{
		IsIndentCharSpaceTab(){}
		bool operator()( const wchar_t ch ) const
		{ return ch == WCODE::SPACE || ch == WCODE::TAB; }
	} IsIndentChar;
	struct SSoftTabData {
		SSoftTabData( CLayoutInt nTab ) : m_szTab(NULL), m_nTab((Int)nTab) {}
		~SSoftTabData() { delete []m_szTab; }
		operator const wchar_t* ()
		{
			if( !m_szTab ){
				m_szTab = new wchar_t[m_nTab];
				wmemset( m_szTab, WCODE::SPACE, m_nTab );
			}
			return m_szTab;
		}
		int Len( CLayoutInt nCol ) { return m_nTab - ((Int)nCol % m_nTab); }
		wchar_t* m_szTab;
		int m_nTab;
	} stabData( GetDocument()->m_cLayoutMgr.GetTabSpace() );

	const bool bSoftTab = ( eIndent == INDENT_TAB && GetDocument()->m_cDocType.GetDocumentAttribute().m_bInsSpace );
	GetDocument()->m_cDocEditor.SetModified(true,true);	//	Jan. 22, 2002 genta

	if( !m_pCommanderView->GetSelectionInfo().IsTextSelected() ){			/* テキストが選択されているか */
		if( INDENT_NONE != eIndent && !bSoftTab ){
			// ※矩形選択ではないので Command_WCHAR から呼び戻しされるようなことはない
			Command_WCHAR( pData[0] );	// 1文字入力
		}
		else{
			// ※矩形選択ではないのでここへ来るのは実際にはソフトタブのときだけ
			if( bSoftTab && !m_pCommanderView->IsInsMode() ){
				DelCharForOverwrite(pData, nDataLen);
			}
			m_pCommanderView->InsertData_CEditView(
				GetCaret().GetCaretLayoutPos(),
				!bSoftTab? pData: stabData,
				!bSoftTab? nDataLen: stabData.Len(GetCaret().GetCaretLayoutPos().GetX2()),
				&ptInserted,
				true
			);
			GetCaret().MoveCursor( ptInserted, true );
			GetCaret().m_nCaretPosX_Prev = GetCaret().GetCaretLayoutPos().GetX2();
		}
		return;
	}
	m_pCommanderView->SetDrawSwitch(false);	// 2002.01.25 hor
	/* 矩形範囲選択中か */
	if( m_pCommanderView->GetSelectionInfo().IsBoxSelecting() ){
// 2012.10.31 Moca 上書きモードのときの選択範囲削除をやめる
#if 0
		// From Here 2001.12.03 hor
		/* 上書モードのときは選択範囲削除 */
		if( ! m_pCommanderView->IsInsMode() /* Oct. 2, 2005 genta */){
			sSelectOld = GetSelect();
			m_pCommanderView->DeleteData( false );
			GetSelect() = sSelectOld;
			m_pCommanderView->GetSelectionInfo().SetBoxSelect(true);
		}
		// To Here 2001.12.03 hor
#endif

		/* 2点を対角とする矩形を求める */
		CLayoutRange rcSel;
		TwoPointToRange(
			&rcSel,
			GetSelect().GetFrom(),	// 範囲選択開始
			GetSelect().GetTo()		// 範囲選択終了
		);
		/* 現在の選択範囲を非選択状態に戻す */
		m_pCommanderView->GetSelectionInfo().DisableSelectArea( false/*true 2002.01.25 hor*/ );

		/*
			文字を直前に挿入された文字が、それにより元の位置からどれだけ後ろにずれたか。
			これに従い矩形選択範囲を後ろにずらす。
		*/
		CLayoutInt minOffset( -1 );
		/*
			■全角文字の左側の桁揃えについて
			(1) eIndent == INDENT_TAB のとき
				選択範囲がタブ境界にあるときにタブを入力すると、全角文字の前半が選択範囲から
				はみ出している行とそうでない行でタブの幅が、1から設定された最大までと大きく異なり、
				最初に選択されていた文字を選択範囲内にとどめておくことができなくなる。
				最初は矩形選択範囲内にきれいに収まっている行にはタブを挿入せず、ちょっとだけはみ
				出している行にだけタブを挿入することとし、それではどの行にもタブが挿入されない
				とわかったときはやり直してタブを挿入する。
			(2) eIndent == INDENT_SPACE のとき（※従来互換的な動作）
				幅1で選択している場合のみ全角文字の左側を桁揃えする。
				最初は矩形選択範囲内にきれいに収まっている行にはスペースを挿入せず、ちょっとだけはみ
				出している行にだけスペースを挿入することとし、それではどの行にもスペースが挿入されない
				とわかったときはやり直してスペースを挿入する。
		*/
		bool alignFullWidthChar = eIndent == INDENT_TAB && 0 == rcSel.GetFrom().x % this->GetDocument()->m_cLayoutMgr.GetTabSpace();
#if 1	// ↓ここを残せば選択幅1のSPACEインデントで全角文字を揃える機能(2)が追加される。
		alignFullWidthChar = alignFullWidthChar || (eIndent == INDENT_SPACE && 1 == rcSel.GetTo().x - rcSel.GetFrom().x);
#endif
		for( bool insertionWasDone = false; ; alignFullWidthChar = false ) {
			minOffset = CLayoutInt( -1 );
			for( CLayoutInt nLineNum = rcSel.GetFrom().y; nLineNum <= rcSel.GetTo().y; ++nLineNum ){
				const CLayout* pcLayout = GetDocument()->m_cLayoutMgr.SearchLineByLayoutY( nLineNum );
				//	Nov. 6, 2002 genta NULLチェック追加
				//	これがないとEOF行を含む矩形選択中の文字列入力で落ちる
				CLogicInt nIdxFrom, nIdxTo;
				CLayoutInt xLayoutFrom, xLayoutTo;
				bool reachEndOfLayout = false;
				if( pcLayout ) {
					/* 指定された桁に対応する行のデータ内の位置を調べる */
					const struct {
						CLayoutInt keta;
						CLogicInt* outLogicX;
						CLayoutInt* outLayoutX;
					} sortedKetas[] = {
						{ rcSel.GetFrom().x, &nIdxFrom, &xLayoutFrom },
						{ rcSel.GetTo().x, &nIdxTo, &xLayoutTo },
						{ CLayoutInt(-1), 0, 0 }
					};
					CMemoryIterator it( pcLayout, this->GetDocument()->m_cLayoutMgr.GetTabSpace() );
					for( int i = 0; 0 <= sortedKetas[i].keta; ++i ) {
						for( ; ! it.end(); it.addDelta() ) {
							if( sortedKetas[i].keta == it.getColumn() ) {
								break;
							}
							it.scanNext();
							if( sortedKetas[i].keta < it.getColumn() + it.getColumnDelta() ) {
								break;
							}
						}
						*sortedKetas[i].outLogicX = it.getIndex();
						*sortedKetas[i].outLayoutX = it.getColumn();
					}
					reachEndOfLayout = it.end();
				}else{
					nIdxFrom = nIdxTo = CLogicInt(0);
					xLayoutFrom = xLayoutTo = CLayoutInt(0);
					reachEndOfLayout = true;
				}
				const bool emptyLine = ! pcLayout || 0 == pcLayout->GetLengthWithoutEOL();
				const bool selectionIsOutOfLine = reachEndOfLayout && (
					(pcLayout && pcLayout->GetLayoutEol() != EOL_NONE) ? xLayoutFrom == xLayoutTo : xLayoutTo < rcSel.GetFrom().x
				);

				// 入力文字の挿入位置
				const CLayoutPoint ptInsert( selectionIsOutOfLine ? rcSel.GetFrom().x : xLayoutFrom, nLineNum );

				/* TABやスペースインデントの時 */
				if( INDENT_NONE != eIndent ) {
					if( emptyLine || selectionIsOutOfLine ) {
						continue; // インデント文字をインデント対象が存在しない部分(改行文字の後ろや空行)に挿入しない。
					}
					/*
						入力がインデント用の文字のとき、ある条件で入力文字を挿入しないことで
						インデントを揃えることができる。
						http://sakura-editor.sourceforge.net/cgi-bin/cyclamen/cyclamen.cgi?log=dev&v=4103
					*/
					if( nIdxFrom == nIdxTo // 矩形選択範囲の右端までに範囲の左端にある文字の末尾が含まれておらず、
						&& ! selectionIsOutOfLine && pcLayout && IsIndentChar( pcLayout->GetPtr()[nIdxFrom] ) // その、末尾の含まれていない文字がインデント文字であり、
						&& rcSel.GetFrom().x < rcSel.GetTo().x // 幅0矩形選択ではない(<<互換性とインデント文字挿入の使い勝手のために除外する)とき。
					) {
						continue;
					}
					/*
						全角文字の左側の桁揃え
					*/
					if( alignFullWidthChar
						&& (ptInsert.x == rcSel.GetFrom().x || (pcLayout && IsIndentChar( pcLayout->GetPtr()[nIdxFrom] )))
					) {	// 文字の左側が範囲にぴったり収まっている
						minOffset = CLayoutInt(0);
						continue;
					}
				}

				/* 現在位置にデータを挿入 */
				m_pCommanderView->InsertData_CEditView(
					ptInsert,
					!bSoftTab? pData: stabData,
					!bSoftTab? nDataLen: stabData.Len(ptInsert.x),
					&ptInserted,
					false
				);
				insertionWasDone = true;
				minOffset = t_min(
					0 <= minOffset ? minOffset : this->GetDocument()->m_cLayoutMgr.GetMaxLineKetas(),
					ptInsert.x <= ptInserted.x ? ptInserted.x - ptInsert.x : t_max( CLayoutInt(0), this->GetDocument()->m_cLayoutMgr.GetMaxLineKetas() - ptInsert.x)
				);

				GetCaret().MoveCursor( ptInserted, false );
				GetCaret().m_nCaretPosX_Prev = GetCaret().GetCaretLayoutPos().GetX2();
			}
			if( insertionWasDone || !alignFullWidthChar ) {
				break; // ループの必要はない。(1.文字の挿入が行われたから。2.そうではないが文字の挿入を控えたせいではないから)
			}
		}

		// 挿入された文字の分だけ選択範囲を後ろにずらし、rcSelにセットする。
		if( 0 < minOffset ) {
			rcSel.GetFromPointer()->x = t_min( rcSel.GetFrom().x + minOffset, this->GetDocument()->m_cLayoutMgr.GetMaxLineKetas() );
			rcSel.GetToPointer()->x = t_min( rcSel.GetTo().x + minOffset, this->GetDocument()->m_cLayoutMgr.GetMaxLineKetas() );
		}

		/* カーソルを移動 */
		GetCaret().MoveCursor( rcSel.GetFrom(), true );
		GetCaret().m_nCaretPosX_Prev = GetCaret().GetCaretLayoutPos().GetX2();

		if( !m_pCommanderView->m_bDoing_UndoRedo ){	/* アンドゥ・リドゥの実行中か */
			/* 操作の追加 */
			GetOpeBlk()->AppendOpe(
				new CMoveCaretOpe(
					GetCaret().GetCaretLogicPos(),	// 操作前のキャレット位置
					GetCaret().GetCaretLogicPos()	// 操作後のキャレット位置
				)
			);
		}
		GetSelect().SetFrom(rcSel.GetFrom());	//範囲選択開始位置
		GetSelect().SetTo(rcSel.GetTo());		//範囲選択終了位置
		m_pCommanderView->GetSelectionInfo().SetBoxSelect(true);
	}
	else if( GetSelect().IsLineOne() ){	// 通常選択(1行内)
		if( INDENT_NONE != eIndent && !bSoftTab ){
			// ※矩形選択ではないので Command_WCHAR から呼び戻しされるようなことはない
			Command_WCHAR( pData[0] );	// 1文字入力
		}
		else{
			// ※矩形選択ではないのでここへ来るのは実際にはソフトタブのときだけ
			m_pCommanderView->DeleteData( false );
			m_pCommanderView->InsertData_CEditView(
				GetCaret().GetCaretLayoutPos(),
				!bSoftTab? pData: stabData,
				!bSoftTab? nDataLen: stabData.Len(GetCaret().GetCaretLayoutPos().GetX2()),
				&ptInserted,
				false
			);
			GetCaret().MoveCursor( ptInserted, true );
			GetCaret().m_nCaretPosX_Prev = GetCaret().GetCaretLayoutPos().GetX2();
		}
	}
	else{	// 通常選択(複数行)
		sSelectOld.SetFrom(CLayoutPoint(CLayoutInt(0),GetSelect().GetFrom().y));
		sSelectOld.SetTo  (CLayoutPoint(CLayoutInt(0),GetSelect().GetTo().y  ));
		if( GetSelect().GetTo().x > 0 ){
			sSelectOld.GetToPointer()->y++;
		}

		// 現在の選択範囲を非選択状態に戻す
		m_pCommanderView->GetSelectionInfo().DisableSelectArea( false );

		for( CLayoutInt i = sSelectOld.GetFrom().GetY2(); i < sSelectOld.GetTo().GetY2(); i++ ){
			CLayoutInt nLineCountPrev = GetDocument()->m_cLayoutMgr.GetLineCount();
			const CLayout* pcLayout = GetDocument()->m_cLayoutMgr.SearchLineByLayoutY( i );
			if( NULL == pcLayout ||						//	テキストが無いEOLの行は無視
				pcLayout->GetLogicOffset() > 0 ||				//	折り返し行は無視
				pcLayout->GetLengthWithoutEOL() == 0 ){	//	改行のみの行は無視する。
				continue;
			}

			/* カーソルを移動 */
			GetCaret().MoveCursor( CLayoutPoint(CLayoutInt(0), i), false );
			GetCaret().m_nCaretPosX_Prev = GetCaret().GetCaretLayoutPos().GetX2();

			/* 現在位置にデータを挿入 */
			m_pCommanderView->InsertData_CEditView(
				CLayoutPoint(CLayoutInt(0),i),
				!bSoftTab? pData: stabData,
				!bSoftTab? nDataLen: stabData.Len(CLayoutInt(0)),
				&ptInserted,
				false
			);
			/* カーソルを移動 */
			GetCaret().MoveCursor( ptInserted, false );
			GetCaret().m_nCaretPosX_Prev = GetCaret().GetCaretLayoutPos().GetX2();

			if ( nLineCountPrev != GetDocument()->m_cLayoutMgr.GetLineCount() ){
				//	行数が変化した!!
				sSelectOld.GetToPointer()->y += GetDocument()->m_cLayoutMgr.GetLineCount() - nLineCountPrev;
			}
		}

		GetSelect() = sSelectOld;

		// From Here 2001.12.03 hor
		GetCaret().MoveCursor( GetSelect().GetTo(), true );
		GetCaret().m_nCaretPosX_Prev = GetCaret().GetCaretLayoutPos().GetX2();
		if( !m_pCommanderView->m_bDoing_UndoRedo ){	/* アンドゥ・リドゥの実行中か */
			GetOpeBlk()->AppendOpe(
				new CMoveCaretOpe(
					GetCaret().GetCaretLogicPos(),	// 操作前のキャレット位置
					GetCaret().GetCaretLogicPos()	// 操作後のキャレット位置
				)
			);
		}
		// To Here 2001.12.03 hor
	}
	/* 再描画 */
	m_pCommanderView->SetDrawSwitch(true);	// 2002.01.25 hor
	m_pCommanderView->RedrawAll();			// 2002.01.25 hor	// 2009.07.25 ryoji Redraw()->RedrawAll()
	return;
}



/* 逆インデント */
void CViewCommander::Command_UNINDENT( wchar_t wcChar )
{
	//	Aug. 9, 2003 genta
	//	選択されていない場合に逆インデントした場合に
	//	注意メッセージを出す
	if( !m_pCommanderView->GetSelectionInfo().IsTextSelected() ){	/* テキストが選択されているか */
		EIndentType eIndent;
		switch( wcChar ){
		case WCODE::TAB:
			eIndent = INDENT_TAB;	// ※[SPACEの挿入]オプションが ON ならソフトタブにする（Wiki BugReport/66）
			break;
		case WCODE::SPACE:
			eIndent = INDENT_SPACE;
			break;
		default:
			eIndent = INDENT_NONE;
		}
		Command_INDENT( wcChar, eIndent );
		m_pCommanderView->SendStatusMessage(L"★逆インデントは選択時のみ");
		return;
	}

	//砂時計
	CWaitCursor cWaitCursor( m_pCommanderView->GetHwnd() );

	/* 矩形範囲選択中か */
	if( m_pCommanderView->GetSelectionInfo().IsBoxSelecting() ){
		ErrorBeep();
//**********************************************
//	 箱型逆インデントについては、保留とする (1998.10.22)
//**********************************************
	}
	else{
		GetDocument()->m_cDocEditor.SetModified(true,true);	//	Jan. 22, 2002 genta

		CLayoutRange sSelectOld;	//範囲選択
		sSelectOld.SetFrom(CLayoutPoint(CLayoutInt(0),GetSelect().GetFrom().y));
		sSelectOld.SetTo  (CLayoutPoint(CLayoutInt(0),GetSelect().GetTo().y  ));
		if( GetSelect().GetTo().x > 0 ){
			sSelectOld.GetToPointer()->y++;
		}

		/* 現在の選択範囲を非選択状態に戻す */
		m_pCommanderView->GetSelectionInfo().DisableSelectArea( false );

		CLogicInt		nDelLen;
		for( CLayoutInt i = sSelectOld.GetFrom().GetY2(); i < sSelectOld.GetTo().GetY2(); i++ ){
			CLayoutInt nLineCountPrev = GetDocument()->m_cLayoutMgr.GetLineCount();

			const CLayout*	pcLayout;
			CLogicInt		nLineLen;
			const wchar_t*	pLine = GetDocument()->m_cLayoutMgr.GetLineStr( i, &nLineLen, &pcLayout );
			if( NULL == pcLayout || pcLayout->GetLogicOffset() > 0 ){ //折り返し以降の行はインデント処理を行わない
				continue;
			}

			if( WCODE::TAB == wcChar ){
				if( pLine[0] == wcChar ){
					nDelLen = CLogicInt(1);
				}
				else{
					//削り取る半角スペース数 (1～タブ幅分) -> nDelLen
					CLogicInt i;
					CLogicInt nTabSpaces = CLogicInt((Int)GetDocument()->m_cLayoutMgr.GetTabSpace());
					for( i = CLogicInt(0); i < nLineLen; i++ ){
						if( WCODE::SPACE != pLine[i] ){
							break;
						}
						//	Sep. 23, 2002 genta LayoutMgrの値を使う
						if( i >= nTabSpaces ){
							break;
						}
					}
					if( 0 == i ){
						continue;
					}
					nDelLen = i;
				}
			}
			else{
				if( pLine[0] != wcChar ){
					continue;
				}
				nDelLen = CLogicInt(1);
			}

			/* カーソルを移動 */
			GetCaret().MoveCursor( CLayoutPoint(CLayoutInt(0), i), false );
			GetCaret().m_nCaretPosX_Prev = GetCaret().GetCaretLayoutPos().GetX2();
			

			CNativeW	pcMemDeleted;
			/* 指定位置の指定長データ削除 */
			m_pCommanderView->DeleteData2(
				CLayoutPoint(CLayoutInt(0),i),
				nDelLen,	// 2001.12.03 hor
				&pcMemDeleted
			);
			if ( nLineCountPrev != GetDocument()->m_cLayoutMgr.GetLineCount() ){
				//	行数が変化した!!
				sSelectOld.GetToPointer()->y += GetDocument()->m_cLayoutMgr.GetLineCount() - nLineCountPrev;
			}
		}
		GetSelect() = sSelectOld;	//範囲選択

		// From Here 2001.12.03 hor
		GetCaret().MoveCursor( GetSelect().GetTo(), true );
		GetCaret().m_nCaretPosX_Prev = GetCaret().GetCaretLayoutPos().GetX2();
		if( !m_pCommanderView->m_bDoing_UndoRedo ){	/* アンドゥ・リドゥの実行中か */
			GetOpeBlk()->AppendOpe(
				new CMoveCaretOpe(
					GetCaret().GetCaretLogicPos(),	// 操作前のキャレット位置
					GetCaret().GetCaretLogicPos()	// 操作後のキャレット位置
				)
			);
		}
		// To Here 2001.12.03 hor
	}

	/* 再描画 */
	m_pCommanderView->RedrawAll();	// 2002.01.25 hor	// 2009.07.25 ryoji Redraw()->RedrawAll()
}



//	from CViewCommander_New.cpp
/*! TRIM Step1
	非選択時はカレント行を選択して m_pCommanderView->ConvSelectedArea → ConvMemory へ
	@author hor
	@date 2001.12.03 hor 新規作成
*/
void CViewCommander::Command_TRIM(
	BOOL bLeft	//!<  [in] FALSE: 右TRIM / それ以外: 左TRIM
)
{
	bool bBeDisableSelectArea = false;
	CViewSelect& cViewSelect = m_pCommanderView->GetSelectionInfo();

	if(!cViewSelect.IsTextSelected()){	//	非選択時は行選択に変更
		cViewSelect.m_sSelect.SetFrom(
			CLayoutPoint(
				CLayoutInt(0),
				GetCaret().GetCaretLayoutPos().GetY()
			)
		);
		cViewSelect.m_sSelect.SetTo  (
			CLayoutPoint(
				GetDocument()->m_cLayoutMgr.GetMaxLineKetas(),
				GetCaret().GetCaretLayoutPos().GetY()
			)
		);
		bBeDisableSelectArea = true;
	}

	if(bLeft){
		m_pCommanderView->ConvSelectedArea( F_LTRIM );
	}
	else{
		m_pCommanderView->ConvSelectedArea( F_RTRIM );
	}

	if(bBeDisableSelectArea)
		cViewSelect.DisableSelectArea( true );
}



//	from CViewCommander_New.cpp
/*!	物理行のソートに使う構造体*/
struct SORTDATA {
	const CNativeW* pCmemLine;
	std::wstring  sKey;
};

inline int CNativeW_comp(const CNativeW& lhs, const CNativeW& rhs )
{
	// 比較長には終端NULを含めないといけない
	return wmemcmp(lhs.GetStringPtr(), rhs.GetStringPtr(),
			t_min(lhs.GetStringLength() + 1, rhs.GetStringLength() + 1));
}

/*!	物理行のソートに使う関数(昇順) */
bool SortByLineAsc (SORTDATA* pst1, SORTDATA* pst2) {return CNativeW_comp(*pst1->pCmemLine, *pst2->pCmemLine) < 0;}

/*!	物理行のソートに使う関数(降順) */
bool SortByLineDesc(SORTDATA* pst1, SORTDATA* pst2) {return CNativeW_comp(*pst1->pCmemLine, *pst2->pCmemLine) > 0;}

/*!	物理行のソートに使う関数(昇順) */
bool SortByKeyAsc(SORTDATA* pst1, SORTDATA* pst2)  {return (pst1->sKey < pst2->sKey);}

/*!	物理行のソートに使う関数(降順) */
bool SortByKeyDesc(SORTDATA* pst1, SORTDATA* pst2) {return (pst1->sKey > pst2->sKey);}

/*!	@brief 物理行のソート

	非選択時は何も実行しない．矩形選択時は、その範囲をキーにして物理行をソート．
	
	@note とりあえず改行コードを含むデータをソートしているので、
	ファイルの最終行はソート対象外にしています
	@author hor
	@date 2001.12.03 hor 新規作成
	@date 2001.12.21 hor 選択範囲の調整ロジックを訂正
	@data 2010.07.27 行ソートでコピーを減らす/NULより後ろも比較対照に
*/
void CViewCommander::Command_SORT(BOOL bAsc)	//bAsc:TRUE=昇順,FALSE=降順
{
	CLayoutRange sRangeA;
	CLogicRange sSelectOld;

	int			nColumnFrom, nColumnTo;
	CLayoutInt	nCF(0), nCT(0);
	CLayoutInt	nCaretPosYOLD;
	bool		bBeginBoxSelectOld;
	const wchar_t*	pLine;
	CLogicInt		nLineLen;
	int			j;
	CNativeW	cmemBuf;
	std::vector<SORTDATA*> sta;

	if( !m_pCommanderView->GetSelectionInfo().IsTextSelected() ){			/* テキストが選択されているか */
		return;
	}

	if( m_pCommanderView->GetSelectionInfo().IsBoxSelecting() ){
		sRangeA=m_pCommanderView->GetSelectionInfo().m_sSelect;
		if( m_pCommanderView->GetSelectionInfo().m_sSelect.GetFrom().x==m_pCommanderView->GetSelectionInfo().m_sSelect.GetTo().x ){
			//	Aug. 14, 2005 genta 折り返し幅をLayoutMgrから取得するように
			m_pCommanderView->GetSelectionInfo().m_sSelect.SetToX( GetDocument()->m_cLayoutMgr.GetMaxLineKetas() );
		}
		if(m_pCommanderView->GetSelectionInfo().m_sSelect.GetFrom().x<m_pCommanderView->GetSelectionInfo().m_sSelect.GetTo().x){
			nCF=m_pCommanderView->GetSelectionInfo().m_sSelect.GetFrom().GetX2();
			nCT=m_pCommanderView->GetSelectionInfo().m_sSelect.GetTo().GetX2();
		}else{
			nCF=m_pCommanderView->GetSelectionInfo().m_sSelect.GetTo().GetX2();
			nCT=m_pCommanderView->GetSelectionInfo().m_sSelect.GetFrom().GetX2();
		}
	}
	bBeginBoxSelectOld=m_pCommanderView->GetSelectionInfo().IsBoxSelecting();
	nCaretPosYOLD=GetCaret().GetCaretLayoutPos().GetY();
	GetDocument()->m_cLayoutMgr.LayoutToLogic(
		m_pCommanderView->GetSelectionInfo().m_sSelect,
		&sSelectOld
	);

	if( bBeginBoxSelectOld ){
		sSelectOld.GetToPointer()->y++;
	}
	else{
		// カーソル位置が行頭じゃない ＆ 選択範囲の終端に改行コードがある場合は
		// その行も選択範囲に加える
		if ( sSelectOld.GetTo().x > 0 ) {
			// 2006.03.31 Moca nSelectLineToOldは、物理行なのでLayout系からDocLine系に修正
			const CDocLine* pcDocLine = GetDocument()->m_cDocLineMgr.GetLine( sSelectOld.GetTo().GetY2() );
			if( NULL != pcDocLine && EOL_NONE != pcDocLine->GetEol() ){
				sSelectOld.GetToPointer()->y++;
			}
		}
	}
	sSelectOld.SetFromX(CLogicInt(0));
	sSelectOld.SetToX(CLogicInt(0));

	//行選択されてない
	if(sSelectOld.IsLineOne()){
		return;
	}

	sta.reserve(sSelectOld.GetTo().GetY2() - sSelectOld.GetFrom().GetY2() );
	int nStrDataLength = 0;
	for( CLogicInt i = sSelectOld.GetFrom().GetY2(); i < sSelectOld.GetTo().y; i++ ){
		const CDocLine* pcDocLine = GetDocument()->m_cDocLineMgr.GetLine( i );
		const CNativeW& cmemLine = pcDocLine->_GetDocLineDataWithEOL();
		pLine = cmemLine.GetStringPtr(&nLineLen);
		CLogicInt nLineLenWithoutEOL = pcDocLine->GetLengthWithoutEOL();
		if( NULL == pLine ) continue;
		SORTDATA* pst = new SORTDATA;
		if( bBeginBoxSelectOld ){
			nColumnFrom = m_pCommanderView->LineColumnToIndex( pcDocLine, nCF );
			nColumnTo   = m_pCommanderView->LineColumnToIndex( pcDocLine, nCT );
			if(nColumnTo<nLineLenWithoutEOL){	// BOX選択範囲の右端が行内に収まっている場合
				// 2006.03.31 genta std::string::assignを使って一時変数削除
				pst->sKey.assign( &pLine[nColumnFrom], nColumnTo-nColumnFrom );
			}else if(nColumnFrom<nLineLenWithoutEOL){	// BOX選択範囲の右端が行末より右にはみ出している場合
				pst->sKey.assign( &pLine[nColumnFrom], nLineLenWithoutEOL-nColumnFrom );
			}else{
				// 選択範囲の左端もはみ出している==データなし
				// pst->sKey = L"";
			}
		}
		pst->pCmemLine = &cmemLine;
		nStrDataLength += nLineLen;
		sta.push_back(pst);
	}
	if( bBeginBoxSelectOld ){
		if(bAsc){
			std::stable_sort(sta.begin(), sta.end(), SortByKeyAsc);
		}else{
			std::stable_sort(sta.begin(), sta.end(), SortByKeyDesc);
		}
	}else{
		if(bAsc){
			std::stable_sort(sta.begin(), sta.end(), SortByLineAsc);
		}else{
			std::stable_sort(sta.begin(), sta.end(), SortByLineDesc);
		}
	}
	cmemBuf.SetString(L"");
	cmemBuf.AllocStringBuffer( nStrDataLength );
	j=(int)sta.size();
	for (int i=0; i<j; i++){
		cmemBuf.AppendString( sta[i]->pCmemLine->GetStringPtr(), sta[i]->pCmemLine->GetStringLength() );
		delete sta[i];
	}
	// 2010.08.22 Moca swapで削除
	{
		std::vector<SORTDATA*> temp;
		temp.swap(sta);
	}

	CLayoutRange sSelectOld_Layout;
	GetDocument()->m_cLayoutMgr.LogicToLayout(sSelectOld, &sSelectOld_Layout);
	m_pCommanderView->ReplaceData_CEditView(
		sSelectOld_Layout,
		NULL,					/* 削除されたデータのコピー(NULL可能) */
		cmemBuf.GetStringPtr(),
		cmemBuf.GetStringLength(),
		false,
		m_pCommanderView->m_bDoing_UndoRedo?NULL:GetOpeBlk()
	);

	//	選択エリアの復元
	if(bBeginBoxSelectOld){
		m_pCommanderView->GetSelectionInfo().SetBoxSelect(bBeginBoxSelectOld);
		m_pCommanderView->GetSelectionInfo().m_sSelect=sRangeA;
	}else{
		m_pCommanderView->GetSelectionInfo().m_sSelect=sSelectOld_Layout;
	}
	if(nCaretPosYOLD==m_pCommanderView->GetSelectionInfo().m_sSelect.GetFrom().y || m_pCommanderView->GetSelectionInfo().IsBoxSelecting() ) {
		GetCaret().MoveCursor( m_pCommanderView->GetSelectionInfo().m_sSelect.GetFrom(), true );
	}else{
		GetCaret().MoveCursor( m_pCommanderView->GetSelectionInfo().m_sSelect.GetTo(), true );
	}
	GetCaret().m_nCaretPosX_Prev = GetCaret().GetCaretLayoutPos().GetX();
	if( !m_pCommanderView->m_bDoing_UndoRedo ){	/* アンドゥ・リドゥの実行中か */
		GetOpeBlk()->AppendOpe(
			new CMoveCaretOpe(
				GetCaret().GetCaretLogicPos(),	// 操作前のキャレット位置
				GetCaret().GetCaretLogicPos()	// 操作後のキャレット位置
			)
		);
	}
	m_pCommanderView->RedrawAll();
}



//	from CViewCommander_New.cpp
/*! @brief 物理行のマージ

	連続する物理行で内容が同一の物を1行にまとめます．
	
	矩形選択時はなにも実行しません．
	
	@note 改行コードを含むデータを比較しているので、
	ファイルの最終行はソート対象外にしています
	
	@author hor
	@date 2001.12.03 hor 新規作成
	@date 2001.12.21 hor 選択範囲の調整ロジックを訂正
*/
void CViewCommander::Command_MERGE(void)
{
	CLayoutInt		nCaretPosYOLD;
	const wchar_t*	pLinew;
	CLogicInt		nLineLen;
	int			j;
	CLayoutInt		nMergeLayoutLines;

	if( !m_pCommanderView->GetSelectionInfo().IsTextSelected() ){			/* テキストが選択されているか */
		return;
	}
	if( m_pCommanderView->GetSelectionInfo().IsBoxSelecting() ){
		return;
	}

	nCaretPosYOLD=GetCaret().GetCaretLayoutPos().GetY();
	CLogicRange sSelectOld; //範囲選択
	GetDocument()->m_cLayoutMgr.LayoutToLogic(
		m_pCommanderView->GetSelectionInfo().m_sSelect,
		&sSelectOld
	);

	// 2001.12.21 hor
	// カーソル位置が行頭じゃない ＆ 選択範囲の終端に改行コードがある場合は
	// その行も選択範囲に加える
	if ( sSelectOld.GetTo().x > 0 ) {
#if 0
		const CLayout* pcLayout=GetDocument()->m_cLayoutMgr.SearchLineByLayoutY(m_pCommanderView->GetSelectionInfo().m_sSelect.GetTo().GetY2()); //2007.10.09 kobake 単位混在バグ修正
		if( NULL != pcLayout && EOL_NONE != pcLayout->GetLayoutEol() ){
			sSelectOld.GetToPointer()->y++;
			//sSelectOld.GetTo().y++;
		}
#else
		// 2010.08.22 Moca ソートと仕様を合わせる
		const CDocLine* pcDocLine = GetDocument()->m_cDocLineMgr.GetLine( sSelectOld.GetTo().GetY2() );
		if( NULL != pcDocLine && EOL_NONE != pcDocLine->GetEol() ){
			sSelectOld.GetToPointer()->y++;
		}
#endif
	}

	sSelectOld.SetFromX(CLogicInt(0));
	sSelectOld.SetToX(CLogicInt(0));

	//行選択されてない
	if(sSelectOld.IsLineOne()){
		return;
	}

	j=GetDocument()->m_cDocLineMgr.GetLineCount();
	nMergeLayoutLines = GetDocument()->m_cLayoutMgr.GetLineCount();

	CLayoutRange sSelectOld_Layout;
	GetDocument()->m_cLayoutMgr.LogicToLayout(sSelectOld, &sSelectOld_Layout);

	// 2010.08.22 NUL対応修正
	std::vector<CStringRef> lineArr;
	size_t nMergeDataLen = 0;
	pLinew=NULL;
	int nLineLenw = 0;
	bool bMerge = false;
	lineArr.reserve(sSelectOld.GetTo().y - sSelectOld.GetFrom().GetY2());
	for( CLogicInt i = sSelectOld.GetFrom().GetY2(); i < sSelectOld.GetTo().y; i++ ){
		const wchar_t*	pLine = GetDocument()->m_cDocLineMgr.GetLine(i)->GetDocLineStrWithEOL(&nLineLen);
		if( NULL == pLine ) continue;
		if( NULL == pLinew || nLineLen != nLineLenw || wmemcmp(pLine, pLinew, nLineLen) ){
			lineArr.push_back( CStringRef(pLine, nLineLen) );
			nMergeDataLen += nLineLen;
		}else{
			bMerge = true;
		}
		pLinew=pLine;
		nLineLenw=nLineLen;
	}
	if( bMerge ){
		CNativeW cmemBuf;
		cmemBuf.SetString(L"");
		cmemBuf.AllocStringBuffer( nMergeDataLen );
		int nSize = (int)lineArr.size();
		for( int idx = 0; idx < nSize; idx++ ){
			cmemBuf.AppendString( lineArr[idx].GetPtr(), lineArr[idx].GetLength() );
		}
		m_pCommanderView->ReplaceData_CEditView(
			sSelectOld_Layout,
			NULL,					/* 削除されたデータのコピー(NULL可能) */
			cmemBuf.GetStringPtr(),
			cmemBuf.GetStringLength(),
			false,
			m_pCommanderView->m_bDoing_UndoRedo?NULL:GetOpeBlk()
		);
	}else{
		// 2010.08.23 未変更なら変更しない
	}

	j-=GetDocument()->m_cDocLineMgr.GetLineCount();
	nMergeLayoutLines -= GetDocument()->m_cLayoutMgr.GetLineCount();

	//	選択エリアの復元
	m_pCommanderView->GetSelectionInfo().m_sSelect=sSelectOld_Layout;
	// 2010.08.22 座標混在バグ
	m_pCommanderView->GetSelectionInfo().m_sSelect.GetToPointer()->y -= nMergeLayoutLines;

	if(nCaretPosYOLD==m_pCommanderView->GetSelectionInfo().m_sSelect.GetFrom().y){
		GetCaret().MoveCursor( m_pCommanderView->GetSelectionInfo().m_sSelect.GetFrom(), true );
	}else{
		GetCaret().MoveCursor( m_pCommanderView->GetSelectionInfo().m_sSelect.GetTo(), true );
	}
	GetCaret().m_nCaretPosX_Prev = GetCaret().GetCaretLayoutPos().GetX();
	if( !m_pCommanderView->m_bDoing_UndoRedo ){	/* アンドゥ・リドゥの実行中か */
		GetOpeBlk()->AppendOpe(
			new CMoveCaretOpe(
				GetCaret().GetCaretLogicPos(),	// 操作前のキャレット位置
				GetCaret().GetCaretLogicPos()	// 操作後のキャレット位置
			)
		);
	}
	m_pCommanderView->RedrawAll();

	if(j){
		TopOkMessage( m_pCommanderView->GetHwnd(), L"%d行をマージしました。", j);
	}else{
		InfoMessage( m_pCommanderView->GetHwnd(), L"マージ可能な行がみつかりませんでした。" );
	}
}



//	from CViewCommander_New.cpp
/* メニューからの再変換対応 minfu 2002.04.09

	@date 2002.04.11 YAZAKI COsVersionInfoのカプセル化を守りましょう。
	@date 2010.03.17 ATOK用はSCS_SETRECONVERTSTRING => ATRECONVERTSTRING_SETに変更
		2002.11.20 Stoneeさんの情報
*/
void CViewCommander::Command_Reconvert(void)
{
	//サイズを取得
	int nSize = m_pCommanderView->SetReconvertStruct(NULL,true);
	if( 0 == nSize )  // サイズ０の時は何もしない
		return ;

	//現在のIMEが対応しているかどうか
	//IMEのプロパティ
	if ( !(ImmGetProperty(GetKeyboardLayout(0),IGP_SETCOMPSTR) & SCS_CAP_SETRECONVERTSTRING) ){
		//対応IMEなし
		return ;
	}

	//IMEのコンテキスト取得
	HIMC hIMC = ::ImmGetContext( m_pCommanderView->GetHwnd() );
	
	//領域確保
	PRECONVERTSTRING pReconv = (PRECONVERTSTRING)::HeapAlloc(
		GetProcessHeap(),
		HEAP_GENERATE_EXCEPTIONS,
		nSize
	);
	
	//構造体設定
	// Sizeはバッファ確保側が設定
	pReconv->dwSize = nSize;
	pReconv->dwVersion = 0;
	m_pCommanderView->SetReconvertStruct( pReconv, true);
	
	//変換範囲の調整
	::ImmSetCompositionString(hIMC, SCS_QUERYRECONVERTSTRING, pReconv, pReconv->dwSize, NULL,0);

	//調整した変換範囲を選択する
	m_pCommanderView->SetSelectionFromReonvert(pReconv, true);
	
	//再変換実行
	::ImmSetCompositionString(hIMC, SCS_SETRECONVERTSTRING, pReconv, pReconv->dwSize, NULL, 0);

	//領域解放
	::HeapFree(GetProcessHeap(),0,(LPVOID)pReconv);
	::ImmReleaseContext( m_pCommanderView->GetHwnd(), hIMC);
}



/*!
 * CViewCommander::GetSelectedLogicLineRange - 選択範囲に含まれる行の範囲を、改行で区切った行の番号で返す
 *
 * 矩形選択の場合は、矩形の上端の行から下端の行までとする。
 * 通常の選択が行の先頭で終わる場合、その行は含めない
 *
 *	@return true: 範囲を返却 / false: 選択範囲がない、または選択範囲に行がない
 */
bool CViewCommander::GetSelectedLogicLineRange(
	int* pFirstLine,	//!< [out] 最初の行 (0 から数える)
	int* pLastLine		//!< [out] 最後の行 (0 から数える)
)
{
	CEditDoc* pDoc = GetDocument();
	CViewSelect& rSelection = m_pCommanderView->GetSelectionInfo();
	const int lineCount = (Int)pDoc->m_cDocLineMgr.GetLineCount();
	if( !rSelection.IsTextSelected() || 0 == lineCount ){
		return false;
	}
	if( rSelection.IsBoxSelecting() ){
		// 矩形選択: 矩形の上端の行から下端の行まで
		const CLayoutInt top = t_min( rSelection.m_sSelect.GetFrom().GetY2(), rSelection.m_sSelect.GetTo().GetY2() );
		const CLayoutInt bottom = t_max( rSelection.m_sSelect.GetFrom().GetY2(), rSelection.m_sSelect.GetTo().GetY2() );
		CLogicPoint topPosition;
		CLogicPoint bottomPosition;
		pDoc->m_cLayoutMgr.LayoutToLogic( CLayoutPoint( CLayoutInt(0), top ), &topPosition );
		pDoc->m_cLayoutMgr.LayoutToLogic( CLayoutPoint( CLayoutInt(0), bottom ), &bottomPosition );
		*pFirstLine = (Int)topPosition.y;
		*pLastLine = (Int)bottomPosition.y;
	}else{
		// 選択範囲を含む行。選択の終了が行頭の場合、その行は含めない
		CLogicRange selectionRange;
		pDoc->m_cLayoutMgr.LayoutToLogic( rSelection.m_sSelect, &selectionRange );
		*pFirstLine = (Int)selectionRange.GetFrom().y;
		*pLastLine = (Int)selectionRange.GetTo().y;
		if( 0 == selectionRange.GetTo().x && *pFirstLine < *pLastLine ){
			(*pLastLine)--;
		}
	}
	if( lineCount <= *pLastLine ){
		*pLastLine = lineCount - 1;
	}
	return *pFirstLine <= *pLastLine;
}



/*!
 * CViewCommander::GetCaretOrSelectedLogicLineRange - カーソル行または選択範囲の行の範囲を、改行で区切った行の番号で返す
 *
 * 長さが 1 以上の選択範囲があれば、選択範囲に含まれる行とし、なければカーソルがある行とする
 *
 *	@return true: 範囲を返却 / false: 行がない (カーソルが EOF だけの行にある場合など)
 */
bool CViewCommander::GetCaretOrSelectedLogicLineRange(
	int* pFirstLine,	//!< [out] 最初の行 (0 から数える)
	int* pLastLine		//!< [out] 最後の行 (0 から数える)
)
{
	if( m_pCommanderView->GetSelectionInfo().HasNonEmptySelection() ){
		return GetSelectedLogicLineRange( pFirstLine, pLastLine );
	}
	*pFirstLine = (Int)GetCaret().GetCaretLogicPos().y;
	*pLastLine = *pFirstLine;
	return *pFirstLine < (Int)GetDocument()->m_cDocLineMgr.GetLineCount();
}



/*!
 * CViewCommander::GetSelectionSnapshot - 現在のカーソルと選択範囲の記録を返す
 *
 * 書き換えで折り返しの位置が変わるため、矩形選択以外は論理位置で記録する
 *
 *	@return カーソルと選択範囲の記録
 */
SelectionSnapshot CViewCommander::GetSelectionSnapshot()
{
	const CViewSelect& rSelection = m_pCommanderView->GetSelectionInfo();
	SelectionSnapshot snapshot;
	snapshot.hasSelection = rSelection.HasNonEmptySelection();
	snapshot.isBoxSelection = snapshot.hasSelection && rSelection.IsBoxSelecting();
	snapshot.isCaretAtSelectionStart = snapshot.hasSelection && GetCaret().GetCaretLayoutPos() == rSelection.m_sSelect.GetFrom();
	snapshot.caretPosition = GetCaret().GetCaretLogicPos();
	snapshot.selectionRange.Set( snapshot.caretPosition );
	if( snapshot.hasSelection ){
		GetDocument()->m_cLayoutMgr.LayoutToLogic( rSelection.m_sSelect, &snapshot.selectionRange );
	}
	snapshot.boxRange = rSelection.m_sSelect;
	return snapshot;
}



/*!
 * CViewCommander::RestoreSelectionSnapshot - 記録したカーソルと選択範囲を戻す
 *
 * 矩形選択は、左右の桁を変えずに、指定した行を囲む矩形にする。
 * リドゥの後にカーソルを同じ位置に置くため、カーソルの位置をアンドゥの記録に追加する
 */
void CViewCommander::RestoreSelectionSnapshot(
	const SelectionSnapshot& rSnapshot,	//!< [in] カーソルと選択範囲の記録
	int firstLine,						//!< [in] 対象の最初の行 (0 から数える)
	int lastLine						//!< [in] 対象の最後の行 (0 から数える)
)
{
	CEditDoc* pDoc = GetDocument();
	CViewSelect& rSelection = m_pCommanderView->GetSelectionInfo();
	CLayoutPoint newCaretPosition;
	if( rSnapshot.hasSelection ){
		CLayoutRange newSelection;
		bool isCaretAtNewSelectionStart = rSnapshot.isCaretAtSelectionStart;
		if( rSnapshot.isBoxSelection ){
			// 左右の桁を変えずに、対象の行を囲む矩形にする
			const CDocLine* pLastLine = pDoc->m_cDocLineMgr.GetLine( CLogicInt( lastLine ) );
			const CLogicInt lastLineLength = ( NULL != pLastLine ) ? pLastLine->GetLengthWithoutEOL() : CLogicInt(0);	// NULL は EOF だけの行
			CLayoutPoint top;
			CLayoutPoint bottom;
			pDoc->m_cLayoutMgr.LogicToLayout( CLogicPoint( CLogicInt(0), CLogicInt( firstLine ) ), &top );
			pDoc->m_cLayoutMgr.LogicToLayout( CLogicPoint( lastLineLength, CLogicInt( lastLine ) ), &bottom );
			CLayoutPoint start( rSnapshot.boxRange.GetFrom().x, top.y );
			CLayoutPoint end( rSnapshot.boxRange.GetTo().x, bottom.y );
			if( start.y == end.y && end.x < start.x ){
				// 矩形が 1 行になった場合も、始点が終点より前になるようにする
				std::swap( start, end );
				isCaretAtNewSelectionStart = !isCaretAtNewSelectionStart;
			}
			newSelection.SetFrom( start );
			newSelection.SetTo( end );
		}else{
			pDoc->m_cLayoutMgr.LogicToLayout( rSnapshot.selectionRange, &newSelection );
		}
		newCaretPosition = isCaretAtNewSelectionStart ? newSelection.GetFrom() : newSelection.GetTo();
		if( !newSelection.IsOne() || rSnapshot.isBoxSelection ){
			// 選択の原点を、カーソルの反対側の端にする (続けて選択範囲を伸縮できるようにするため)
			rSelection.m_sSelectBgn.Set( isCaretAtNewSelectionStart ? newSelection.GetTo() : newSelection.GetFrom() );
			rSelection.m_sSelect = newSelection;
			rSelection.SetBoxSelect( rSnapshot.isBoxSelection );
		}
	}else{
		pDoc->m_cLayoutMgr.LogicToLayout( rSnapshot.caretPosition, &newCaretPosition );
	}
	GetCaret().MoveCursor( newCaretPosition, true );
	GetCaret().m_nCaretPosX_Prev = GetCaret().GetCaretLayoutPos().GetX2();
	if( !m_pCommanderView->m_bDoing_UndoRedo ){
		// リドゥの後に、カーソルを同じ位置に置くための記録
		GetOpeBlk()->AppendOpe(
			new CMoveCaretOpe(
				GetCaret().GetCaretLogicPos(),	// 操作前のキャレット位置
				GetCaret().GetCaretLogicPos()	// 操作後のキャレット位置
			)
		);
	}
}



/*!
 * GetLogicPositionAfterEdits - 行ごとの書き換えの後の、同じ文字の論理位置を返す
 *
 *	@return 書き換えの後の論理位置 (書き換えていない行の場合は、そのままの位置)
 */
static CLogicPoint GetLogicPositionAfterEdits(
	const CLogicPoint&				rPosition,				//!< [in] 書き換えの前の論理位置
	const std::vector<LineEdit>&	rEdits,					//!< [in] 書き換えの内容
	int								firstLine,				//!< [in] 対象の最初の行 (0 から数える)
	bool							isInsertedTextBefore	//!< [in] 挿入する位置と同じ場合に、挿入した文字列の後ろの位置にするか
)
{
	for( const LineEdit& rEdit : rEdits ){
		if( firstLine + (int)rEdit.lineIndex == (Int)rPosition.y ){
			const size_t position = GetPositionAfterEdit( (size_t)(Int)rPosition.x, rEdit, isInsertedTextBefore );
			return CLogicPoint( CLogicInt( (int)position ), rPosition.y );
		}
	}
	return rPosition;
}



/*!
 * CViewCommander::GetLineTexts - 指定した範囲の行の文字列を返す
 *
 *	@return 行の文字列 (改行を除く)
 */
std::vector<std::wstring> CViewCommander::GetLineTexts(
	int firstLine,		//!< [in] 最初の行 (0 から数える)
	int lastLine		//!< [in] 最後の行 (0 から数える)
)
{
	std::vector<std::wstring> lines;
	const CDocLine* pLine = GetDocument()->m_cDocLineMgr.GetLine( CLogicInt( firstLine ) );
	for( int line = firstLine; line <= lastLine && NULL != pLine; line++ ){
		lines.push_back( std::wstring( pLine->GetPtr(), (Int)pLine->GetLengthWithoutEOL() ) );
		pLine = pLine->GetNextLine();
	}
	return lines;
}



/*!
 * CViewCommander::ApplyLineEdits - 各行を書き換え、カーソルと選択範囲を同じ文字の位置に戻す
 *
 * 行の数が変わらない書き換えに使う。書き換えは 1 回のアンドゥで戻る。
 * 書き換えの後に、画面全体を 1 回描画する
 */
void CViewCommander::ApplyLineEdits(
	const std::vector<LineEdit>& rEdits,	//!< [in] 書き換えの内容 (1 つ以上)
	int firstLine,							//!< [in] 対象の最初の行 (0 から数える)
	int lastLine							//!< [in] 対象の最後の行 (0 から数える)
)
{
	SelectionSnapshot snapshot = GetSelectionSnapshot();

	// 文書を書き換える (選択範囲は、置き換えで解除される)
	CWaitCursor waitCursor( m_pCommanderView->GetHwnd() );
	m_pCommanderView->SetDrawSwitch( false );
	for( const LineEdit& rEdit : rEdits ){
		const CLogicInt line( firstLine + (int)rEdit.lineIndex );
		CLogicRange replaceRange;
		replaceRange.SetFrom( CLogicPoint( CLogicInt( (int)rEdit.position ), line ) );
		replaceRange.SetTo( CLogicPoint( CLogicInt( (int)( rEdit.position + rEdit.deletedLength ) ), line ) );
		m_pCommanderView->ReplaceData_CEditView2(
			replaceRange,
			NULL,
			rEdit.insertedText.c_str(),
			CLogicInt( (int)rEdit.insertedText.size() ),
			false,
			m_pCommanderView->m_bDoing_UndoRedo ? NULL : GetOpeBlk()
		);
	}

	// カーソルと選択範囲を戻す
	snapshot.caretPosition = GetLogicPositionAfterEdits( snapshot.caretPosition, rEdits, firstLine, true );
	snapshot.selectionRange.SetFrom( GetLogicPositionAfterEdits( snapshot.selectionRange.GetFrom(), rEdits, firstLine, false ) );
	snapshot.selectionRange.SetTo( GetLogicPositionAfterEdits( snapshot.selectionRange.GetTo(), rEdits, firstLine, true ) );
	RestoreSelectionSnapshot( snapshot, firstLine, lastLine );

	m_pCommanderView->SetDrawSwitch( true );
	m_pCommanderView->RedrawAll();
}



/*!
 * CViewCommander::Command_ToggleLineComment - カーソル行または選択範囲の行の、行コメントを切り替える
 *
 * コメント記号はタイプ別設定から取得する。書き換えは 1 回のアンドゥで戻る。
 * 選択範囲は、実行後も残す
 */
void CViewCommander::Command_ToggleLineComment()
{
	CEditDoc* pDoc = GetDocument();
	CViewSelect& rSelection = m_pCommanderView->GetSelectionInfo();
	if( !pDoc->IsEditable() || rSelection.IsMouseSelecting() ){
		ErrorBeep();
		return;
	}

	// 位置の指定がないコメント記号を集める (位置の指定がある言語は、挿入で後ろの桁がずれるため対象外)
	std::vector<std::wstring> commentMarkers;
	CLineComment& rLineComment = pDoc->m_cDocType.GetDocumentAttribute().m_cLineComment;
	for( int i = 0; i < COMMENT_DELIMITER_NUM; i++ ){
		if( L'\0' != rLineComment.getLineComment( i )[0] && rLineComment.getLineCommentPos( i ) < 0 ){
			commentMarkers.push_back( rLineComment.getLineComment( i ) );
		}
	}
	if( commentMarkers.empty() ){
		m_pCommanderView->SendStatusMessage( L"行コメントの記号が設定されていません。" );
		return;
	}

	// 対象の行の範囲
	int firstLine;
	int lastLine;
	if( !GetCaretOrSelectedLogicLineRange( &firstLine, &lastLine ) ){
		ErrorBeep();
		return;
	}

	const std::vector<LineEdit> edits = CreateLineCommentEdits( GetLineTexts( firstLine, lastLine ), commentMarkers );
	ApplyLineEdits( edits, firstLine, lastLine );
}



/*!
 * CViewCommander::Command_IndentLines - カーソル行または選択範囲の行の、インデントを 1 段深くする
 *
 * 選択した文字列は置き換えない。カーソルと選択範囲は、同じ文字の位置に残す
 */
void CViewCommander::Command_IndentLines()
{
	const CEditDoc* pDoc = GetDocument();
	if( !pDoc->IsEditable() || m_pCommanderView->GetSelectionInfo().IsMouseSelecting() ){
		ErrorBeep();
		return;
	}

	int firstLine;
	int lastLine;
	if( !GetCaretOrSelectedLogicLineRange( &firstLine, &lastLine ) ){
		ErrorBeep();
		return;
	}

	const size_t tabWidth = (size_t)(Int)pDoc->m_cLayoutMgr.GetTabSpace();
	const std::wstring indentText = pDoc->m_cDocType.GetDocumentAttribute().m_bInsSpace ? std::wstring( tabWidth, L' ' ) : L"\t";
	ApplyLineEdits( CreateLineIndentEdits( GetLineTexts( firstLine, lastLine ), indentText ), firstLine, lastLine );
}



/*!
 * CViewCommander::Command_UnindentLines - カーソル行または選択範囲の行の、インデントを 1 段浅くする
 *
 * カーソルと選択範囲は、同じ文字の位置に残す。
 * 削除できる空白がない場合は、何もしない
 */
void CViewCommander::Command_UnindentLines()
{
	const CEditDoc* pDoc = GetDocument();
	if( !pDoc->IsEditable() || m_pCommanderView->GetSelectionInfo().IsMouseSelecting() ){
		ErrorBeep();
		return;
	}

	int firstLine;
	int lastLine;
	if( !GetCaretOrSelectedLogicLineRange( &firstLine, &lastLine ) ){
		ErrorBeep();
		return;
	}

	const size_t tabWidth = (size_t)(Int)pDoc->m_cLayoutMgr.GetTabSpace();
	const std::vector<LineEdit> edits = CreateLineUnindentEdits( GetLineTexts( firstLine, lastLine ), tabWidth );
	if( edits.empty() ){
		return;		// 削除できる空白がない
	}
	ApplyLineEdits( edits, firstLine, lastLine );
}



/*!
 * CViewCommander::Command_MoveLines - カーソル行または選択範囲の行を、1 行上または 1 行下に移動する
 *
 * 隣の 1 行と順番を入れ替える。ブックマーク、カーソル、選択範囲は、移動した行に付いていく。
 * 移動先の行がない場合は、何もしない
 */
void CViewCommander::Command_MoveLines(
	LineMoveDirection direction		//!< [in] 移動する方向
)
{
	CEditDoc* pDoc = GetDocument();
	const CViewSelect& rSelection = m_pCommanderView->GetSelectionInfo();
	if( !pDoc->IsEditable() || rSelection.IsMouseSelecting() ){
		ErrorBeep();
		return;
	}

	// 対象の行の範囲
	int firstLine;
	int lastLine;
	if( !GetCaretOrSelectedLogicLineRange( &firstLine, &lastLine ) ){
		ErrorBeep();
		return;
	}

	// 書き換える範囲 (対象の行と、入れ替わる隣の行)
	const int lineOffset = ( LINE_MOVE_DIRECTION__UP == direction ) ? -1 : 1;
	const int firstReplacedLine = t_min( firstLine, firstLine + lineOffset );
	const int lastReplacedLine = t_max( lastLine, lastLine + lineOffset );
	const int documentLineCount = (Int)pDoc->m_cDocLineMgr.GetLineCount();
	if( firstReplacedLine < 0 || documentLineCount <= lastReplacedLine ){
		return;		// 移動先の行がない
	}
	SelectionSnapshot snapshot = GetSelectionSnapshot();

	// 書き換える範囲の行の内容と、ブックマークの有無を集める
	std::vector<std::wstring> lines;
	std::vector<std::wstring> lineEndings;
	std::vector<bool> bookmarks;
	const CDocLine* pLine = pDoc->m_cDocLineMgr.GetLine( CLogicInt( firstReplacedLine ) );
	for( int line = firstReplacedLine; line <= lastReplacedLine; line++ ){
		const int lengthWithoutEol = (Int)pLine->GetLengthWithoutEOL();
		lines.push_back( std::wstring( pLine->GetPtr(), lengthWithoutEol ) );
		lineEndings.push_back( std::wstring( pLine->GetPtr() + lengthWithoutEol, (Int)pLine->GetLengthWithEOL() - lengthWithoutEol ) );
		bookmarks.push_back( CBookmarkGetter( pLine ).IsBookmarked() );
		pLine = pLine->GetNextLine();
	}

	// 文書を書き換える (次の行のブックマークと変更フラグに影響しないように、最後の行の改行は範囲に含めない)
	const std::wstring movedText = CreateMovedLinesText( lines, lineEndings, direction );
	CLogicRange replaceRange;
	replaceRange.SetFrom( CLogicPoint( CLogicInt(0), CLogicInt( firstReplacedLine ) ) );
	replaceRange.SetTo( CLogicPoint( CLogicInt( (int)lines.back().size() ), CLogicInt( lastReplacedLine ) ) );
	CWaitCursor waitCursor( m_pCommanderView->GetHwnd() );
	m_pCommanderView->SetDrawSwitch( false );
	m_pCommanderView->ReplaceData_CEditView2(
		replaceRange,
		NULL,
		movedText.c_str(),
		CLogicInt( (int)movedText.size() ),
		false,
		m_pCommanderView->m_bDoing_UndoRedo ? NULL : GetOpeBlk()
	);

	// ブックマークを、移動した行に付け直す
	const std::vector<size_t> lineOrder = GetLineOrderAfterMove( lines.size(), direction );
	CDocLine* pMovedLine = pDoc->m_cDocLineMgr.GetLine( CLogicInt( firstReplacedLine ) );
	for( size_t i = 0; i < lineOrder.size() && NULL != pMovedLine; i++ ){
		CBookmarkSetter( pMovedLine ).SetBookmark( bookmarks[lineOrder[i]] );
		pMovedLine = pMovedLine->GetNextLine();
	}

	// カーソルと選択範囲を、対象の行と一緒に動かして戻す
	const CLogicInt newDocumentLineCount = pDoc->m_cDocLineMgr.GetLineCount();
	snapshot.caretPosition.y += CLogicInt( lineOffset );
	CLogicPoint selectionStart = snapshot.selectionRange.GetFrom();
	CLogicPoint selectionEnd = snapshot.selectionRange.GetTo();
	selectionStart.y += CLogicInt( lineOffset );
	selectionEnd.y += CLogicInt( lineOffset );
	const CDocLine* pBottomLine = pDoc->m_cDocLineMgr.GetDocLineBottom();
	if( newDocumentLineCount <= selectionEnd.y && EOL_NONE == pBottomLine->GetEol() ){
		// 選択範囲の終わりの行がないため、文書の末尾にする
		selectionEnd = CLogicPoint( pBottomLine->GetLengthWithoutEOL(), newDocumentLineCount - CLogicInt(1) );
	}
	snapshot.selectionRange.SetFrom( selectionStart );
	snapshot.selectionRange.SetTo( selectionEnd );
	RestoreSelectionSnapshot( snapshot, firstLine + lineOffset, lastLine + lineOffset );

	m_pCommanderView->SetDrawSwitch( true );
	m_pCommanderView->RedrawAll();
}
