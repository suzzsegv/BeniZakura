#include "StdAfx.h"
#include "view/CEditView.h" // SColorStrategyInfo
#include "view/colors/CColorStrategy.h"
#include "CColor_Comment.h"
#include "CColor_Comment_Cpp_If0.h"
#include "CColor_Comment_Cpp_If1.h"
#include "CColor_Quote.h"
#include "CColor_RegexKeyword.h"
#include "CColor_Found.h"
#include "CColor_Url.h"
#include "CColor_Numeric.h"
#include "CColor_KeywordSet.h"
#include "Color_PreprocessorConditional.h"
#include "CColor_Found.h"
#include "doc/layout/CLayout.h"
#include "window/CEditWnd.h"
#include "types/CTypeSupport.h"




bool _IsPosKeywordHead(const CStringRef& cStr, int nPos)
{
	return (nPos==0 || !IS_KEYWORD_CHAR(cStr.At(nPos-1)));
}


CLogicInt SColorStrategyInfo::GetPosInLayout() const
{
	return nPosInLogic - pDispPos->GetLayoutRef()->GetLogicOffset();
}

const CDocLine* SColorStrategyInfo::GetDocLine() const
{
	return pDispPos->GetLayoutRef()->GetDocLineRef();
}

const CLayout* SColorStrategyInfo::GetLayout() const
{
	return pDispPos->GetLayoutRef();
}

/*!
 * SColorStrategyInfo::DoChangeColor - 現在の位置で色が変わるかを調べ、変わる場合は現在の色を返す
 *
 * 選択範囲、検索文字列、プリプロセッサの条件分岐の強調表示、その他の色分け、行の背景色を調べ、
 * それぞれの状態を更新する。描画に使う色は変更しないため、呼び出し元で設定する
 *
 *	@return true: 色が変わる / false: 色は変わらない (pCurrentColorIndexes は変更しない)
 */
bool SColorStrategyInfo::DoChangeColor(
	const CStringRef& cLineStr,					//!< [in] 論理行の文字列
	CurrentColorIndexes *pCurrentColorIndexes,	//!< [out] 現在の色
	ColorStrategyState& rColorStrategyState		//!< [in, out] 色分けの状態
)
{
	CColorStrategyPool* pool = CColorStrategyPool::getInstance();
	pool->SetCurrentView(this->pcView);
	CColor_Found*  pcFound  = pool->GetFoundStrategy();
	CColor_Select* pcSelect = pool->GetSelectStrategy();
	Color_PreprocessorConditional* pPreprocessorConditional = pool->GetPreprocessorConditionalStrategy();
	bool bChange = false;

	//選択範囲色終了
	if(this->pStrategySelect){
		if(this->pStrategySelect->EndColor(cLineStr,this->GetPosInLogic())){
			this->pStrategySelect = NULL;
			bChange = true;
		}
	}
	//選択範囲色開始
	if(!this->pStrategySelect){
		if(pcSelect->BeginColorEx(cLineStr,this->GetPosInLogic(), this->pDispPos->GetLayoutLineRef(), this->GetLayout())){
			this->pStrategySelect = pcSelect;
			bChange = true;
		}
	}

	//検索色終了
	if(this->pStrategyFound){
		if(this->pStrategyFound->EndColor(cLineStr,this->GetPosInLogic())){
			this->pStrategyFound = NULL;
			bChange = true;
		}
	}

	//検索色開始
	if(!this->pStrategyFound){
		if(pcFound->BeginColor(cLineStr,this->GetPosInLogic())){
			this->pStrategyFound = pcFound;
			bChange = true;
		}
	}

	//プリプロセッサの条件分岐の強調表示の終了
	if( this->pStrategyPreprocessorConditional ){
		if( this->pStrategyPreprocessorConditional->EndColor( cLineStr, this->GetPosInLogic() ) ){
			this->pStrategyPreprocessorConditional = NULL;
			bChange = true;
		}
	}

	//プリプロセッサの条件分岐の強調表示の開始
	if( !this->pStrategyPreprocessorConditional ){
		if( pPreprocessorConditional->BeginColorEx( cLineStr, this->GetPosInLogic(), this->GetLayout() ) ){
			this->pStrategyPreprocessorConditional = pPreprocessorConditional;
			bChange = true;
		}
	}

	//色終了
	if(this->pStrategy){
		if( this->pStrategy->EndColor( cLineStr, this->GetPosInLogic( ), rColorStrategyState ) ){
			this->pStrategy = NULL;
			bChange = true;
		}
	}

	//色開始
	if(!this->pStrategy){
		int size = pool->GetStrategyCount();
		for(int i = 0; i < size; i++ ){
			if( pool->GetStrategy( i )->BeginColor( cLineStr, this->GetPosInLogic( ), rColorStrategyState ) ){
				this->pStrategy = pool->GetStrategy(i);
				bChange = true;
				break;
			}
		}
	}

	//カーソル行背景色
	if( this->pcView->IsCaretLineBackgroundVisible() ){
		if(m_lineBackColorIndex==COLORIDX_CARETLINEBG){
			if( this->pDispPos->GetLayoutLineRef() != this->pcView->GetCaret().GetCaretLayoutPos().GetY2() ){
				m_lineBackColorIndex = COLORIDX_TEXT;
				bChange = true;
			}
		}else{
			if( this->pDispPos->GetLayoutLineRef() == this->pcView->GetCaret().GetCaretLayoutPos().GetY2() ){
				m_lineBackColorIndex = COLORIDX_CARETLINEBG;
				bChange = true;
			}
		}
	}

	// 色決定
	if( bChange ){
		pCurrentColorIndexes->topPriorityColorIndex = GetCurrentTopPriorityColor();
		pCurrentColorIndexes->unselectedColorIndex = GetCurrentUnselectedColor();
		pCurrentColorIndexes->lineBackColorIndex = m_lineBackColorIndex;
	}

	return bChange;
}

/*!
 * SColorStrategyInfo::GetCurrentTopPriorityColor - 現在の文字に当てはまる色のうち、優先順位が最も高い色を返す
 *
 * 優先順位は高い順に、選択範囲、検索文字列、プリプロセッサの条件分岐の強調表示、その他の色分けである。
 * 文字が選択されていない場合は、GetCurrentUnselectedColor() と同じ色を返す
 *
 *	@return 現在の色
 */
EColorIndexType SColorStrategyInfo::GetCurrentTopPriorityColor() const
{
	if(pStrategySelect){
		return pStrategySelect->GetStrategyColor();
	}else if(pStrategyFound){
		return pStrategyFound->GetStrategyColor();
	}else if( pStrategyPreprocessorConditional ){
		return pStrategyPreprocessorConditional->GetStrategyColor();
	}
	return pStrategy->GetStrategyColorSafe();
}

/*!
 * SColorStrategyInfo::GetCurrentUnselectedColor - 現在の文字が選択されていないときの色を返す
 *
 * 文字が選択されている場合も、選択範囲の色ではなく、選択されていないときの色を返す。
 * 選択範囲の色と混ぜる元の色を得る場合や、選択中かどうかを調べる場合に使う
 *
 *	@return 現在の色
 */
EColorIndexType SColorStrategyInfo::GetCurrentUnselectedColor() const
{
	if(pStrategyFound){
		return pStrategyFound->GetStrategyColor();
	}else if( pStrategyPreprocessorConditional ){
		return pStrategyPreprocessorConditional->GetStrategyColor();
	}
	return pStrategy->GetStrategyColorSafe();
}

/*!
 * SColorStrategyInfo::GetCurrentColorByLineContent - 行の内容だけで決まる、現在の色を返す
 *
 * 行の位置が不正確なままで色を求める CEditView::GetColorIndex() で使う。
 * 行の位置を使って判定する色 (選択範囲と、プリプロセッサの条件分岐の強調表示) は、正しく求められないため含めない
 *
 *	@return 現在の色
 */
EColorIndexType SColorStrategyInfo::GetCurrentColorByLineContent() const
{
	if( pStrategyFound ){
		return pStrategyFound->GetStrategyColor();
	}
	return pStrategy->GetStrategyColorSafe();
}


// -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- //
//                          プール                             //
// -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- //

CColorStrategyPool::CColorStrategyPool()
{
	m_pcView = &(CEditWnd::getInstance()->GetView(0));
	m_pcSelectStrategy = new CColor_Select();
	m_pcFoundStrategy = new CColor_Found();
	m_pPreprocessorConditionalStrategy = new Color_PreprocessorConditional();
//	m_vStrategies.push_back(new CColor_Found);				// マッチ文字列
	m_vStrategies.push_back(new CColor_RegexKeyword);		// 正規表現キーワード
	m_vStrategies.push_back(new CColor_LineComment);		// 行コメント
	m_vStrategies.push_back(new CColor_BlockComment(COLORIDX_BLOCK1));	// ブロックコメント
	m_vStrategies.push_back(new CColor_BlockComment(COLORIDX_BLOCK2));	// ブロックコメント2
	m_vStrategies.push_back(new CColor_Comment_Cpp_If0());		// C++コメント
	m_vStrategies.push_back(new CColor_Comment_Cpp_If1());	// C++ "#if 1" コメントアウトブロック
	m_vStrategies.push_back(new CColor_SingleQuote);		// シングルクォーテーション文字列
	m_vStrategies.push_back(new CColor_DoubleQuote);		// ダブルクォーテーション文字列
	m_vStrategies.push_back(new CColor_Url);				// URL
	m_vStrategies.push_back(new CColor_Numeric);			// 半角数字
	m_vStrategies.push_back(new CColor_KeywordSet);			// キーワードセット

	// 設定更新
	OnChangeSetting();

	// UpdateColorStrategy 用
	m_pcLineComment = (CColor_LineComment*)GetStrategyByColor(COLORIDX_COMMENT);	// 行コメント
	m_pcBlockComment1 = (CColor_BlockComment*)GetStrategyByColor(COLORIDX_BLOCK1);	// ブロックコメント
	m_pcBlockComment2 = (CColor_BlockComment*)GetStrategyByColor(COLORIDX_BLOCK2);	// ブロックコメント2
	m_pcCommentCpp = (CColor_Comment_Cpp_If0*)GetStrategyByColor(COLORIDX_COMMENT2);	// C++ プリプロセッサによるコメントアウトブロック
	pCommentCppIf1 = (CColor_Comment_Cpp_If1*)GetStrategyByColor(COLORIDX_COMMENT_CPP_IF1);
																					// C++ "#if 1" コメントアウトブロック
	m_pcSingleQuote = (CColor_SingleQuote*)GetStrategyByColor(COLORIDX_SSTRING);	// シングルクォーテーション文字列
	m_pcDoubleQuote = (CColor_DoubleQuote*)GetStrategyByColor(COLORIDX_WSTRING);	// ダブルクォーテーション文字列
}

CColorStrategyPool::~CColorStrategyPool()
{
	SAFE_DELETE(m_pcSelectStrategy);
	SAFE_DELETE(m_pcFoundStrategy);
	SAFE_DELETE( m_pPreprocessorConditionalStrategy );
	int size = (int)m_vStrategies.size();
	for(int i = 0; i < size; i++ ){
		delete m_vStrategies[i];
	}
	m_vStrategies.clear();
}

/*!
 * CColorStrategyPool::GetStrategyByColor - 指定した色を付ける、色分けの処理を返す
 *
 *	@return 色分けの処理。該当するものがない場合は NULL
 */
CColorStrategy*	CColorStrategyPool::GetStrategyByColor(
	EColorIndexType colorIndex	//!< [in] 検索する色
) const
{
	if( COLORIDX_SEARCH <= colorIndex && colorIndex <= COLORIDX_SEARCHTAIL ){
		return m_pcFoundStrategy;
	}
	int size = (int)m_vStrategies.size();
	for(int i = 0; i < size; i++ ){
		if(m_vStrategies[i]->GetStrategyColor()==colorIndex){
			return m_vStrategies[i];
		}
	}
	return NULL;
}

void CColorStrategyPool::NotifyOnStartScanLogic()
{
	m_pcSelectStrategy->OnStartScanLogic();
	m_pcFoundStrategy->OnStartScanLogic();
	int size = GetStrategyCount();
	for(int i = 0; i < size; i++ ){
		GetStrategy(i)->OnStartScanLogic();
	}
}


/*!
 * CColorStrategyPool::UpdateColorStrategy - 指定位置で始まる、または終わる色分けに合わせて、現在の色分けを切り替える
 *
 * レイアウト処理で、次の行へ引き継ぐ色を求めるために使う。
 * 調べる色分けは、コメント、#if 0 などで無効になる範囲、引用符で囲まれた文字列である
 *
 *	@return true: 現在の色分けが終わった (次の色分けの始まりは調べていない) / false: それ以外
 */
bool CColorStrategyPool::UpdateColorStrategy(
	CColorStrategy**	ppcColorStrategy,	//!< [in, out] 現在の色分け. NULL: 色分けなし
	int					nPos,				//!< [in] 調べる位置 (cLineStr の先頭からの文字数)
	const CStringRef&	cLineStr,			//!< [in] 論理行の文字列
	ColorStrategyState& rColorStrategyState	//!< [in, out] 色分けの状態
)
{
	//色終了
	if(*ppcColorStrategy){
		if( ( *ppcColorStrategy )->EndColor( cLineStr, nPos, rColorStrategyState ) ){
			*ppcColorStrategy = NULL;
			return true;
		}
	}

	//色開始
	if(!*ppcColorStrategy){
		// UpdateColorStrategy はレイアウト処理全体のボトルネックになるくらい頻繁に呼び出される
		// 基本クラスからの動的仮想関数呼び出しを使用すると無視できないほどのオーバヘッドになる模様
		// ここはエレガントさよりも性能優先で個々の派生クラスから BeginColor() を呼び出す
		if(m_pcLineComment->BeginColor(cLineStr,nPos)){ *ppcColorStrategy = m_pcLineComment; return false; }
		if(m_pcBlockComment1->BeginColor(cLineStr,nPos)){ *ppcColorStrategy = m_pcBlockComment1; return false; }
		if(m_pcBlockComment2->BeginColor(cLineStr,nPos)){ *ppcColorStrategy = m_pcBlockComment2; return false; }
		if( m_pcCommentCpp->BeginColor( cLineStr, nPos, rColorStrategyState ) ){
			*ppcColorStrategy = m_pcCommentCpp;
			return false;
		}
		if( pCommentCppIf1->BeginColor( cLineStr, nPos, rColorStrategyState ) ){
			*ppcColorStrategy = pCommentCppIf1;
			return false;
		}
		if(m_pcSingleQuote->BeginColor(cLineStr,nPos)){ *ppcColorStrategy = m_pcSingleQuote; return false; }
		if(m_pcDoubleQuote->BeginColor(cLineStr,nPos)){ *ppcColorStrategy = m_pcDoubleQuote; return false; }
	}

	return false;
}

/*! 設定更新
*/
void CColorStrategyPool::OnChangeSetting(void)
{
	m_pcSelectStrategy->Update();
	m_pcFoundStrategy->Update();
	m_pPreprocessorConditionalStrategy->Update();
	int size = (int)m_vStrategies.size();
	for(int i = 0; i < size; i++){
		m_vStrategies[i]->Update();
	}
}

/*!
  iniの色設定を番号でなく文字列で書き出す。(added by Stonee, 2001/01/12, 2001/01/15)
  配列の順番は共有メモリ中のデータの順番と一致している。

  @note 数値による内部的対応は EColorIndexType CColorStrategy.h
  日本語名などは  ColorInfo_DEFAULT doc/CColorTheme.cpp
  CShareDataからglobalに移動
*/
const SColorAttributeData g_ColorAttributeArr[] =
{
	{L"TXT", COLOR_ATTRIB_FORCE_DISP | COLOR_ATTRIB_NO_EFFECTS},
	{L"RUL", COLOR_ATTRIB_NO_EFFECTS},
	{L"CAR", COLOR_ATTRIB_FORCE_DISP | COLOR_ATTRIB_NO_BACK | COLOR_ATTRIB_NO_EFFECTS},	// キャレット		// 2006.12.07 ryoji
	{L"IME", COLOR_ATTRIB_NO_BACK | COLOR_ATTRIB_NO_EFFECTS},	// IMEキャレット	// 2006.12.07 ryoji
	{L"CBK", COLOR_ATTRIB_NO_TEXT | COLOR_ATTRIB_NO_EFFECTS},
	{L"UND", COLOR_ATTRIB_NO_BACK | COLOR_ATTRIB_NO_EFFECTS},
	{L"CVL", COLOR_ATTRIB_NO_BACK | ( COLOR_ATTRIB_NO_EFFECTS & ~COLOR_ATTRIB_NO_BOLD )}, // 2007.09.09 Moca カーソル位置縦線
	{L"LNO", 0},
	{L"MOD", 0},
	{L"TAB", 0},
	{L"SPC", 0},	//2002.04.28 Add By KK
	{L"ZEN", 0},
	{L"CTL", 0},
	{L"EOL", 0},
	{L"RAP", 0},
	{L"VER", 0},  // 2005.11.08 Moca 指定桁縦線
	{L"EOF", 0},
	{L"NUM", 0},	//@@@ 2001.02.17 by MIK 半角数値の強調
	{L"BRC", 0},	//対括弧	// 02/09/18 ai Add
	{L"SEL", 0},
	{L"FND", 0},
	{L"FN2", 0},
	{L"FN3", 0},
	{L"FN4", 0},
	{L"FN5", 0},
	{L"CMT", 0},
	{L"CM2", 0},
	{L"SQT", 0},
	{L"WQT", 0},
	{L"URL", 0},
	{L"KW1", 0},
	{L"KW2", 0},
	{L"KW3", 0},	//@@@ 2003.01.13 by MIK 強調キーワード3-10
	{L"KW4", 0},
	{L"KW5", 0},
	{L"KW6", 0},
	{L"KW7", 0},
	{L"KW8", 0},
	{L"KW9", 0},
	{L"KWA", 0},
	{L"RK1", 0},	//@@@ 2001.11.17 add MIK
	{L"RK2", 0},	//@@@ 2001.11.17 add MIK
	{L"RK3", 0},	//@@@ 2001.11.17 add MIK
	{L"RK4", 0},	//@@@ 2001.11.17 add MIK
	{L"RK5", 0},	//@@@ 2001.11.17 add MIK
	{L"RK6", 0},	//@@@ 2001.11.17 add MIK
	{L"RK7", 0},	//@@@ 2001.11.17 add MIK
	{L"RK8", 0},	//@@@ 2001.11.17 add MIK
	{L"RK9", 0},	//@@@ 2001.11.17 add MIK
	{L"RKA", 0},	//@@@ 2001.11.17 add MIK
	{L"MRK", 0},	//ブックマーク	// 02/10/16 ai Add
	{L"LAST", 0}	// Not Used
};



/*
 * カラー名からインデックス番号に変換する
 */
int GetColorIndexByName( const WCHAR *name )
{
	int	i;
	for( i = 0; i < COLORIDX_LAST; i++ )
	{
		if( wcscmp( name, g_ColorAttributeArr[i].szName ) == 0 ) return i;
	}
	return -1;
}

/*
 * インデックス番号からカラー名に変換する
 */
const WCHAR* GetColorNameByIndex( int index )
{
	return g_ColorAttributeArr[index].szName;
}
