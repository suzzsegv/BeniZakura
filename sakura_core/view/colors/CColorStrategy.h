/*
	Copyright (C) 2008, kobake

	This software is provided 'as-is', without any express or implied
	warranty. In no event will the authors be held liable for any damages
	arising from the use of this software.

	Permission is granted to anyone to use this software for any purpose,
	including commercial applications, and to alter it and redistribute it
	freely, subject to the following restrictions:

		1. The origin of this software must not be misrepresented;
		   you must not claim that you wrote the original software.
		   If you use this software in a product, an acknowledgment
		   in the product documentation would be appreciated but is
		   not required.

		2. Altered source versions must be plainly marked as such,
		   and must not be misrepresented as being the original software.

		3. This notice may not be removed or altered from any source
		   distribution.
*/
#ifndef SAKURA_CCOLORSTRATEGY_BC7B5956_A0AF_4C9C_9C0E_07FE658028AC9_H_
#define SAKURA_CCOLORSTRATEGY_BC7B5956_A0AF_4C9C_9C0E_07FE658028AC9_H_

// 要先行定義
// #include "view/CEditView.h"
#include "EColorIndexType.h"
#include "uiparts/CGraphics.h"

class	CEditView;

bool _IsPosKeywordHead(const CStringRef& cStr, int nPos);


/*!
 * ToColorIndexType_RegularExpression - 色の設定の配列の添字を、正規表現キーワードの色に変換する
 *
 *	@return 正規表現キーワードの色 (COLORIDX_REGEX_FIRST 以降の値)
 */
inline EColorIndexType ToColorIndexType_RegularExpression(
	const int colorInfoIndex	//!< [in] 色の設定の配列の添字
)
{
	return (EColorIndexType)(COLORIDX_REGEX_FIRST + colorInfoIndex);
}

/*!
 * ToColorInfoArrIndex_RegularExpression - 正規表現キーワードの色を、色の設定の配列の添字に戻す
 *
 *	@return 色の設定の配列の添字
 */
inline int ToColorInfoArrIndex_RegularExpression(
	const EColorIndexType colorIndex	//!< [in] 正規表現キーワードの色
)
{
	return colorIndex - COLORIDX_REGEX_FIRST;
}

/*!
 * ToColorInfoArrIndex - 色の種類の番号を、色の設定の配列の添字に変換する
 *
 * ブロックコメントや正規表現キーワードの色など、配列に同じ番号の要素がない色は、対応する要素の添字にする。
 * 対応する要素がない場合は、通常のテキストの添字 (COLORIDX_TEXT) を返す
 *
 *	@return 色の設定の配列の添字
 */
inline int ToColorInfoArrIndex(
	const EColorIndexType colorIndex	//!< [in] 色の種類の番号
)
{
	if( colorIndex>=0 && colorIndex<COLORIDX_LAST )
		return colorIndex;
	else if( colorIndex == COLORIDX_COMMENT_CPP_IF1 )
		return COLORIDX_COMMENT2;
	else if( colorIndex & COLORIDX_BLOCK_BIT )
		return COLORIDX_COMMENT;
	else if( colorIndex & COLORIDX_REGEX_BIT )
		return ToColorInfoArrIndex_RegularExpression( colorIndex );

	assert(0); // ここには来ない
	return COLORIDX_TEXT;
}

// カラー名＜＞インデックス番号の変換	//@@@ 2002.04.30
int GetColorIndexByName( const WCHAR *name );
const WCHAR* GetColorNameByIndex( int index );


// -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- //
//                           基底                              //
// -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- //

struct DispPos;
class CColorStrategy;
#include "view/DispPos.h"

class CColor_Found;
class CColor_Select;
class Color_PreprocessorConditional;

//! 現在の文字の色
struct CurrentColorIndexes {
	EColorIndexType topPriorityColorIndex;		//!< 優先順位が最も高い色。選択範囲の色を含む
	EColorIndexType unselectedColorIndex;		//!< 文字が選択されていないときの色
	EColorIndexType lineBackColorIndex;			//!< 行の背景色
};

struct SColorStrategyInfo{
	SColorStrategyInfo() : sDispPosBegin(0,0), pStrategy(NULL), pStrategyFound(NULL), pStrategySelect(NULL), pStrategyPreprocessorConditional(NULL), m_lineBackColorIndex(COLORIDX_TEXT) {}

	//参照
	CEditView*	pcView;
	CGraphics	gr;	//(SColorInfoでは未使用)

	//スキャン位置
	LPCWSTR			pLineOfLogic;
	CLogicInt		nPosInLogic;
	CLayoutInt		nLayoutLineNum;

	//描画位置
	DispPos*		pDispPos;
	DispPos			sDispPosBegin;

	//色変え
	CColorStrategy*		pStrategy;
	CColor_Found*		pStrategyFound;
	CColor_Select*		pStrategySelect;
	Color_PreprocessorConditional*	pStrategyPreprocessorConditional;
	EColorIndexType		m_lineBackColorIndex;
	ColorStrategyState	colorStrategyState;

	//! 色の切り替え
	bool DoChangeColor(const CStringRef& cLineStr, CurrentColorIndexes *pCurrentColorIndexes, ColorStrategyState& rColorStrategyState);
	EColorIndexType GetCurrentTopPriorityColor() const;
	EColorIndexType GetCurrentUnselectedColor() const;
	EColorIndexType GetCurrentColorByLineContent() const;

	/*!
	 * SColorStrategyInfo::GetCurrentLineBackColor - 現在の行の背景色を返す
	 *
	 *	@return カーソル行の背景色 (COLORIDX_CARETLINEBG), または通常のテキストの色 (COLORIDX_TEXT)
	 */
	EColorIndexType GetCurrentLineBackColor() const{ return m_lineBackColorIndex; }

	//! 現在のスキャン位置
	CLogicInt GetPosInLogic() const
	{
		return nPosInLogic;
	}
	CLogicInt GetPosInLayout() const;
	const CDocLine* GetDocLine() const;
	const CLayout* GetLayout() const;
};

class CColorStrategy{
public:
	virtual ~CColorStrategy(){}
	//! 色定義
	virtual EColorIndexType GetStrategyColor() const = 0;
	//! 色切り替え開始を検出したら、その直前までの描画を行い、さらに色設定を行う。
	virtual void InitStrategyStatus() = 0;

	virtual bool BeginColor(const CStringRef& cStr, int nPos){ return false; }
	virtual bool EndColor(const CStringRef& cStr, int nPos){ return true; }

	virtual bool BeginColor( const CStringRef& cStr, int nPos, ColorStrategyState& rColorStrategyState )
	{
		return BeginColor( cStr, nPos );
	}

	virtual bool EndColor( const CStringRef& cStr, int nPos, ColorStrategyState& rColorStrategyState )
	{
		return EndColor( cStr, nPos );
	}

	//イベント
	virtual void OnStartScanLogic(){}

	//! 設定更新
	virtual void Update(void)
	{
		m_pCEditDoc = CEditDoc::GetInstance(0);
		m_pTypeData = &m_pCEditDoc->m_cDocType.GetDocumentAttribute();
	}

	//#######ラップ
	EColorIndexType GetStrategyColorSafe() const{ if(this)return GetStrategyColor(); else return COLORIDX_TEXT; }

protected:
	const CEditDoc* m_pCEditDoc;
	const STypeConfig* m_pTypeData;
};

#include "util/design_template.h"
#include <vector>
class CColor_LineComment;
class CColor_BlockComment;
class CColor_BlockComment;
class CColor_Comment_Cpp_If0;
class CColor_Comment_Cpp_If1;
class CColor_SingleQuote;
class CColor_DoubleQuote;

class CColorStrategyPool : public TSingleton<CColorStrategyPool>{
public:
	//コンストラクタ・デストラクタ
	CColorStrategyPool();
	virtual ~CColorStrategyPool();

	//取得
	CColorStrategy*	GetStrategy(int nIndex) const{ return m_vStrategies[nIndex]; }
	int				GetStrategyCount() const{ return (int)m_vStrategies.size(); }
	CColorStrategy*	GetStrategyByColor(EColorIndexType colorIndex) const;

	//特定取得
	CColor_Found*   GetFoundStrategy() const{ return m_pcFoundStrategy; }
	CColor_Select*  GetSelectStrategy() const{ return m_pcSelectStrategy; }
	Color_PreprocessorConditional*	GetPreprocessorConditionalStrategy() const{ return m_pPreprocessorConditionalStrategy; }

	//イベント
	void NotifyOnStartScanLogic();

	/*
	|| 色分け
	*/
	//@@@ 2002.09.22 YAZAKI
	// 2005.11.21 Moca 引用符の色分け情報を引数から除去
	bool UpdateColorStrategy(
			CColorStrategy** ppcColorStrategy,
			int nPos,
			const CStringRef& cLineStr,
			ColorStrategyState& rColorStrategyState
		);

	//設定変更
	void OnChangeSetting(void);

	//ビューの設定・取得
	CEditView* GetCurrentView(void) const{ return m_pcView; }
	void SetCurrentView(CEditView* pcView) { m_pcView = pcView; }

private:
	std::vector<CColorStrategy*>	m_vStrategies;
	CColor_Found*					m_pcFoundStrategy;
	CColor_Select*					m_pcSelectStrategy;
	Color_PreprocessorConditional*	m_pPreprocessorConditionalStrategy;

	CColor_LineComment*				m_pcLineComment;
	CColor_BlockComment*			m_pcBlockComment1;
	CColor_BlockComment*			m_pcBlockComment2;
	CColor_Comment_Cpp_If0*				m_pcCommentCpp;
	CColor_Comment_Cpp_If1*			pCommentCppIf1;
	CColor_SingleQuote*				m_pcSingleQuote;
	CColor_DoubleQuote*				m_pcDoubleQuote;

	CEditView*						m_pcView;
};

#endif /* SAKURA_CCOLORSTRATEGY_BC7B5956_A0AF_4C9C_9C0E_07FE658028AC9_H_ */
/*[EOF]*/
