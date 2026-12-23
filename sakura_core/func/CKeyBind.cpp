/*!	@file
	@brief キー割り当てに関するクラス

	@author Norio Nakatani
	@date 1998/03/25 新規作成
	@date 1998/05/16 クラス内にデータを持たないように変更
*/
/*
	Copyright (C) 1998-2001, Norio Nakatani
	Copyright (C) 2001, jepro, genta
	Copyright (C) 2002, YAZAKI, aroka
	Copyright (C) 2007, ryoji
	Copyright (C) 2008, nasukoji

	This source code is designed for sakura editor.
	Please contact the copyright holder to use this code for other purpose.
*/

#include "StdAfx.h"
#include "func/CKeyBind.h"
#include "env/CShareData.h"
#include "env/DLLSHAREDATA.h"
#include "macro/CSMacroMgr.h"// 2002/2/10 aroka
#include "util/MarkdownTable.h"



CKeyBind::CKeyBind()
{
}


CKeyBind::~CKeyBind()
{
}




/*! Windows アクセラレータの作成
	@date 2007.02.22 ryoji デフォルト機能割り当てに関する処理を追加
*/
HACCEL CKeyBind::CreateAccerelator(
		int			nKeyNameArrNum,
		KeyData*	pKeyNameArr
)
{
	ACCEL*	pAccelArr;
	HACCEL	hAccel;
	int		j, k;

	// 機能が割り当てられているキーの数をカウント -> nAccelArrNum
	int nAccelArrNum = 0;
	for( int i = 0; i < nKeyNameArrNum; ++i ){
		if( 0 != pKeyNameArr[i].m_nKeyCode ){
			for( j = 0; j < 8; ++j ){
				if( 0 != GetFuncCodeAt( pKeyNameArr[i], j ) ){
					nAccelArrNum++;
				}
			}
		}
	}


	if( nAccelArrNum <= 0 ){
		/* 機能割り当てがゼロ */
		return NULL;
	}
	pAccelArr = new ACCEL[nAccelArrNum];
	k = 0;
	for( int i = 0; i < nKeyNameArrNum; ++i ){
		if( 0 != pKeyNameArr[i].m_nKeyCode ){
			for( j = 0; j < 8; ++j ){
				if( 0 != GetFuncCodeAt( pKeyNameArr[i], j ) ){
					pAccelArr[k].fVirt = FNOINVERT | FVIRTKEY;
					pAccelArr[k].fVirt |= ( j & _SHIFT ) ? FSHIFT   : 0;
					pAccelArr[k].fVirt |= ( j & _CTRL  ) ? FCONTROL : 0;
					pAccelArr[k].fVirt |= ( j & _ALT   ) ? FALT     : 0;

					pAccelArr[k].key = pKeyNameArr[i].m_nKeyCode;
					pAccelArr[k].cmd = pKeyNameArr[i].m_nKeyCode | (((WORD)j)<<8) ;

					k++;
				}
			}
		}
	}
	hAccel = ::CreateAcceleratorTable( pAccelArr, nAccelArrNum );
	delete [] pAccelArr;
	return hAccel;
}






/*! アクラセレータ識別子に対応するコマンド識別子を返す．
	対応するアクラセレータ識別子がない場合または機能未割り当ての場合は0を返す．

	@date 2007.02.22 ryoji デフォルト機能割り当てに関する処理を追加
*/
EFunctionCode CKeyBind::GetFuncCode(
		WORD		nAccelCmd,
		int			nKeyNameArrNum,
		KeyData*	pKeyNameArr,
		BOOL		bGetDefFuncCode /* = TRUE */
)
{
	int nCmd = (int)( nAccelCmd & 0x00ff );
	int nSts = (int)( ( nAccelCmd & 0xff00 ) >> 8 );
	for( int i = 0; i < nKeyNameArrNum; ++i ){
		if( nCmd == pKeyNameArr[i].m_nKeyCode ){
			return GetFuncCodeAt( pKeyNameArr[i], nSts, bGetDefFuncCode );
		}
	}
	return F_DEFAULT;
}






/*!
	@return 機能が割り当てられているキーストロークの数
	
	@date Oct. 31, 2001 genta 動的な機能名に対応するため引数追加
	@date 2007.02.22 ryoji デフォルト機能割り当てに関する処理を追加
*/
int CKeyBind::CreateKeyBindList(
	HINSTANCE		hInstance,		//!< [in] インスタンスハンドル
	int				nKeyNameArrNum,	//!< [in]
	KeyData*		pKeyNameArr,	//!< [out]
	CNativeW&		cMemList,		//!<
	CFuncLookup*	pcFuncLookup,	//!< [in] 機能番号→名前の対応を取る
	BOOL			bGetDefFuncCode //!< [in] ON:デフォルト機能割り当てを使う/OFF:使わない デフォルト:TRUE
)
{
	int		i;
	int		j;
	int		nValidKeys;
	WCHAR	pszStr[256];
	WCHAR	szFuncName[256];
	WCHAR	szFuncNameJapanese[256];

	nValidKeys = 0;
	cMemList.SetString(LTEXT(""));
	const WCHAR*	pszSHIFT = LTEXT("Shift+");
	const WCHAR*	pszCTRL  = LTEXT("Ctrl+");
	const WCHAR*	pszALT   = LTEXT("Alt+");
	const WCHAR*	pszTAB   = LTEXT("\t");
	const WCHAR*	pszCR    = LTEXT("\r\n");	//\r=0x0d=CRを追加


	cMemList.AppendString( LTEXT("キー\t機能名\t関数名\t機能番号\tキーマクロ記録可/不可") );
	cMemList.AppendString( pszCR );
	cMemList.AppendString( LTEXT("-----\t-----\t-----\t-----\t-----") );
	cMemList.AppendString( pszCR );

	for( j = 0; j < 8; ++j ){
		for( i = 0; i < nKeyNameArrNum; ++i ){
			int iFunc = GetFuncCodeAt( pKeyNameArr[i], j, bGetDefFuncCode );

			if( 0 != iFunc ){
				nValidKeys++;
				if( j & _SHIFT ){
					cMemList.AppendString( pszSHIFT );
				}
				if( j & _CTRL ){
					cMemList.AppendString( pszCTRL );
				}
				if( j & _ALT ){
					cMemList.AppendString( pszALT );
				}
				cMemList.AppendString( to_wchar(pKeyNameArr[i].m_szKeyName) );
				//	Oct. 31, 2001 genta 
				if( !pcFuncLookup->Funccode2Name(
					iFunc,
					szFuncNameJapanese, 255 )){
					auto_strcpy( szFuncNameJapanese, LTEXT("---名前が定義されていない-----") );
				}
				auto_strcpy( szFuncName, LTEXT("")/*"---unknown()--"*/ );

//				/* 機能名日本語 */
//				::LoadString(
//					hInstance,
//					pKeyNameArr[i].m_nFuncCodeArr[j],
//					 szFuncNameJapanese, 255
//				);
				cMemList.AppendString( pszTAB );
				cMemList.AppendString( szFuncNameJapanese );

				/* 機能ID→関数名，機能名日本語 */
				//@@@ 2002.2.2 YAZAKI マクロをCSMacroMgrに統一
				CSMacroMgr::GetFuncInfoByID(
					hInstance,
					iFunc,
					szFuncName,
					szFuncNameJapanese
				);

				/* 関数名 */
				cMemList.AppendString( pszTAB );
				cMemList.AppendString( szFuncName );

				/* 機能番号 */
				cMemList.AppendString( pszTAB );
				auto_sprintf( pszStr, LTEXT("%d"), iFunc );
				cMemList.AppendString( pszStr );

				/* キーマクロに記録可能な機能かどうかを調べる */
				cMemList.AppendString( pszTAB );
				//@@@ 2002.2.2 YAZAKI マクロをCSMacroMgrに統一
				if( CSMacroMgr::CanFuncIsKeyMacro( iFunc ) ){
					cMemList.AppendString( LTEXT("○") );
				}else{
					cMemList.AppendString( LTEXT("×") );
				}



				cMemList.AppendString( pszCR );
			}
		}
	}
	return nValidKeys;
}

/*!
 * GetDisplayWidth - 文字列の表示幅を返す
 *
 * 画面のレイアウトと同じ基準 (現在のフォント) で、半角文字を 1、全角文字を 2 として数える
 *
 *	@return 表示幅 (半角文字の数)
 */
static int GetDisplayWidth(
	const std::wstring& rText	//!< [in] 文字列
)
{
	const int textLength = (int)rText.size();
	int displayWidth = 0;
	for( int i = 0; i < textLength; i++ ){
		displayWidth += (Int)CNativeW::GetKetaOfChar( rText.c_str(), textLength, i );
	}
	return displayWidth;
}

/*!
 * GetFunctionNameWithMenuNumber - 機能名を返す (カスタムメニューの場合は番号を付ける)
 *
 * カスタムメニューの機能名は、利用者が設定したメニューの名前だけのため、
 * 「カスタムメニュー6: メニューの名前」の形にして、カスタムメニューであることが分かるようにする
 *
 *	@return 機能名
 */
static std::wstring GetFunctionNameWithMenuNumber(
	EFunctionCode functionCode,			//!< [in] 機能コード
	const CFuncLookup& rFunctionLookup	//!< [in] 機能コードから機能名を調べるオブジェクト
)
{
	WCHAR name[256];
	rFunctionLookup.Funccode2Name( functionCode, name, _countof( name ) );
	if( F_CUSTMENU_1 <= functionCode && functionCode < F_CUSTMENU_BASE + MAX_CUSTOM_MENU ){
		return L"カスタムメニュー" + std::to_wstring( functionCode - F_CUSTMENU_BASE ) + L": " + name;
	}
	return name;
}

/*!
 * CKeyBind::CreateKeyBindTableText - キー割り当て一覧を Markdown の表で作る
 *
 * 機能が割り当てられているキーと、標準の動作があるキーを、1 行に 1 つずつ出力する。
 * 修飾キーの組み合わせごとにまとめ、その中はキーの一覧の順に並べる
 *
 *	@return 表の文字列 (最後の行にも改行を付ける)
 */
std::wstring CKeyBind::CreateKeyBindTableText(
	const struct CommonSetting_KeyBind& rKeyBind,	//!< [in] キー割り当ての設定
	const CFuncLookup& rFunctionLookup,				//!< [in] 機能コードから機能名を調べるオブジェクト
	const std::wstring& rEndOfLine					//!< [in] 改行の文字列
)
{
	std::vector<std::vector<std::wstring>> rows;
	for( int modifierState = 0; modifierState < 8; modifierState++ ){
		std::wstring modifierText;
		if( modifierState & _SHIFT ){
			modifierText += L"Shift+";
		}
		if( modifierState & _CTRL ){
			modifierText += L"Ctrl+";
		}
		if( modifierState & _ALT ){
			modifierText += L"Alt+";
		}

		for( int i = 0; i < rKeyBind.m_nKeyNameArrNum; i++ ){
			KeyData keyData = rKeyBind.m_pKeyNameArr[i];
			std::wstring functionName;
			const EFunctionCode assignedFunction = GetFuncCodeAt( keyData, modifierState, FALSE );
			if( F_DEFAULT != assignedFunction ){
				functionName = GetFunctionNameWithMenuNumber( assignedFunction, rFunctionLookup );
			}else{
				const EFunctionCode standardFunction = GetDefFuncCode( keyData.m_nKeyCode, modifierState );
				if( F_DEFAULT == standardFunction ){
					continue;
				}
				functionName = L"(標準の動作: " + GetFunctionNameWithMenuNumber( standardFunction, rFunctionLookup ) + L")";
			}

			std::vector<std::wstring> row;
			row.push_back( modifierText + keyData.m_szKeyName );
			row.push_back( functionName );
			rows.push_back( row );
		}
	}

	std::vector<std::wstring> headers;
	headers.push_back( L"キー" );
	headers.push_back( L"機能名" );
	return CreateMarkdownTableText( headers, rows, GetDisplayWidth, rEndOfLine );
}

/** 機能に対応するキー名のサーチ(補助関数)

	与えられたシフト状態に対して，指定された範囲のキーエリアから
	当該機能に対応するキーがあるかを調べ，見つかったら
	対応するキー文字列をセットする．
	
	関数から出るときには検索開始位置(nKeyNameArrBegin)に
	次に処理するindexを設定する．

	@param[in,out] nKeyNameArrBegin 調査開始INDEX (終了時には次回の開始INDEXに書き換えられる)
	@param[in] nKeyNameArrBegin 調査終了INDEX + 1
	@param[in] pKeyNameArr キー配列
	@param[in] nShiftState シフト状態
	@param[out] cMemList キー文字列設定先
	@param[in]	nFuncId 検索対象機能ID
	@param[in]	bGetDefFuncCode 標準機能を取得するかどうか
*/
bool CKeyBind::GetKeyStrSub(
		int&		nKeyNameArrBegin,
		int			nKeyNameArrEnd,
		KeyData*	pKeyNameArr,
		int			nShiftState,
		CNativeW&	cMemList,
		int			nFuncId,
		BOOL		bGetDefFuncCode /* = TRUE */
)
{
	const WCHAR*	pszSHIFT = L"Shift+";
	const WCHAR*	pszCTRL  = L"Ctrl+";
	const WCHAR*	pszALT   = L"Alt+";

	int i;
	for( i = nKeyNameArrBegin; i < nKeyNameArrEnd; ++i ){
		if( nFuncId == GetFuncCodeAt( pKeyNameArr[i], nShiftState, bGetDefFuncCode ) ){
			if( nShiftState & _SHIFT ){
				cMemList.AppendString( pszSHIFT );
			}
			if( nShiftState & _CTRL ){
				cMemList.AppendString( pszCTRL );
			}
			if( nShiftState & _ALT ){
				cMemList.AppendString( pszALT );
			}
			cMemList.AppendString( pKeyNameArr[i].m_szKeyName );
			nKeyNameArrBegin = i + 1;
			return true;
		}
	}
	nKeyNameArrBegin = i;
	return false;
}


/** 機能に対応するキー名の取得
	@date 2007.02.22 ryoji デフォルト機能割り当てに関する処理を追加
	@date 2007.11.04 genta マウスクリックよりキー割り当ての優先度を上げる
	@date 2007.11.04 genta 共通機能のサブルーチン化
*/
int CKeyBind::GetKeyStr(
		HINSTANCE	hInstance,
		int			nKeyNameArrNum,
		KeyData*	pKeyNameArr,
		CNativeW&	cMemList,
		int			nFuncId,
		BOOL		bGetDefFuncCode /* = TRUE */
)
{
	int		i;
	int		j;
	cMemList.SetString(L"");

	//	先にキー部分を調査する
	for( j = 0; j < 8; ++j ){
		for( i = MOUSEFUNCTION_KEYBEGIN; i < nKeyNameArrNum; /* 1を加えてはいけない */ ){
			if( GetKeyStrSub( i, nKeyNameArrNum, pKeyNameArr, j, cMemList, nFuncId, bGetDefFuncCode )){
				return 1;
			}
		}
	}

	//	後にマウス部分を調査する
	for( j = 0; j < 8; ++j ){
		for( i = 0; i < MOUSEFUNCTION_KEYBEGIN; /* 1を加えてはいけない */ ){
			if( GetKeyStrSub( i, nKeyNameArrNum, pKeyNameArr, j, cMemList, nFuncId, bGetDefFuncCode )){
				return 1;
			}
		}
	}
	return 0;
}


/** 機能に対応するキー名の取得(複数)
	@date 2007.02.22 ryoji デフォルト機能割り当てに関する処理を追加
	@date 2007.11.04 genta 共通機能のサブルーチン化
*/
int CKeyBind::GetKeyStrList(
	HINSTANCE	hInstance,
	int			nKeyNameArrNum,
	KeyData*	pKeyNameArr,
	CNativeW***	pppcMemList,
	int			nFuncId,
	BOOL		bGetDefFuncCode /* = TRUE */
)
{
	int		i;
	int		j;
	int		nAssignedKeysNum;

	nAssignedKeysNum = 0;
	if( 0 == nFuncId ){
		return 0;
	}
	for( j = 0; j < 8; ++j ){
		for( i = 0; i < nKeyNameArrNum; ++i ){
			if( nFuncId == GetFuncCodeAt( pKeyNameArr[i], j, bGetDefFuncCode ) ){
				nAssignedKeysNum++;
			}
		}
	}
	if( 0 == nAssignedKeysNum ){
		return 0;
	}
	(*pppcMemList) = new CNativeW*[nAssignedKeysNum + 1];
	for( i = 0; i < nAssignedKeysNum; ++i ){
		(*pppcMemList)[i] = new CNativeW;
	}
	(*pppcMemList)[i] = NULL;


	nAssignedKeysNum = 0;
	for( j = 0; j < 8; ++j ){
		for( i = 0; i < nKeyNameArrNum; /* 1を加えてはいけない */ ){
			//	2007.11.04 genta 共通機能のサブルーチン化
			if( GetKeyStrSub( i, nKeyNameArrNum, pKeyNameArr, j,
					*((*pppcMemList)[nAssignedKeysNum]), nFuncId, bGetDefFuncCode )){
				nAssignedKeysNum++;
			}
		}
	}
	return nAssignedKeysNum;
}




// アクセスキー付きの文字列の作成
WCHAR*	CKeyBind::MakeMenuLabel(const WCHAR* sName, const WCHAR* sKey)
{
	static	WCHAR	sLabel[300];
	const	WCHAR*	p;

	if (sKey == NULL || sKey[0] == L'\0') {
		return const_cast<WCHAR*>( to_wchar(sName) );
	}
	else {
		if (!CShareData::getInstance()->GetShareData()->m_Common.m_sMainMenu.m_bMainMenuKeyParentheses
			  && (p = auto_strchr( sName, sKey[0] )) != NULL) {
			// 欧文風、使用している文字をアクセスキーに
			auto_strcpy_s( sLabel, _countof(sLabel), sName );
			sLabel[p-sName] = L'&';
			auto_strcpy_s( sLabel + (p-sName) + 1, _countof(sLabel), p );
		}
		else if( (p = auto_strchr( sName, L'(' )) != NULL
			  && (p = auto_strchr( p, sKey[0] )) != NULL) {
			// (付その後にアクセスキー
			auto_strcpy_s( sLabel, _countof(sLabel), sName );
			sLabel[p-sName] = L'&';
			auto_strcpy_s( sLabel + (p-sName) + 1, _countof(sLabel), p );
		}
		else if (wcscmp( sName + wcslen(sName) - 3, L"..." ) == 0) {
			// 末尾...
			auto_strcpy_s( sLabel, _countof(sLabel), sName );
			sLabel[wcslen(sName) - 3] = '\0';						// 末尾の...を取る
			auto_strcat_s( sLabel, _countof(sLabel), L"(&" );
			auto_strcat_s( sLabel, _countof(sLabel), sKey );
			auto_strcat_s( sLabel, _countof(sLabel), L")..." );
		}
		else {
			auto_sprintf_s( sLabel, _countof(sLabel), L"%ts(&%ts)", sName, sKey );
		}

		return sLabel;
	}
}

/*! メニューラベルの作成
	@date 2007.02.22 ryoji デフォルト機能割り当てに関する処理を追加
	2010/5/17	アクセスキーの追加
*/
WCHAR* CKeyBind::GetMenuLabel(
		HINSTANCE	hInstance,
		int			nKeyNameArrNum,
		KeyData*	pKeyNameArr,
		int			nFuncId,
		WCHAR*      pszLabel,   //!< [in,out] バッファは256以上と仮定
		const WCHAR*	pszKey,
		BOOL		bKeyStr,
		BOOL		bGetDefFuncCode /* = TRUE */
)
{
	const int LABEL_MAX = 256;

	if( L'\0' == pszLabel[0] ){
		::LoadString( hInstance, nFuncId, pszLabel, LABEL_MAX );
	}
	if( L'\0' == pszLabel[0] ){
		wcscpy( pszLabel, L"-- undefined name --" );
	}
	// アクセスキーの追加	2010/5/17 Uchi
	wcsncpy_s( pszLabel, LABEL_MAX, MakeMenuLabel( pszLabel, pszKey ), _TRUNCATE );

	/* 機能に対応するキー名を追加するか */
	if( bKeyStr ){
		CNativeW    cMemAccessKey;
		// 2010.07.11 Moca メニューラベルの「\t」の付加条件変更
		// [ファイル/フォルダ/ウィンドウ一覧以外]から[アクセスキーがあるときのみ]に付加するように変更
		/* 機能に対応するキー名の取得 */
		if( GetKeyStr( hInstance, nKeyNameArrNum, pKeyNameArr, cMemAccessKey, nFuncId, bGetDefFuncCode ) ){
			// バッファが足りないときは入れない
			if( wcslen( pszLabel ) + (Int)cMemAccessKey.GetStringLength() + 1 < LABEL_MAX ){
				wcscat( pszLabel, L"\t" );
				wcscat( pszLabel, cMemAccessKey.GetStringPtr() );
			}
		}
	}
	return pszLabel;
}


/*! キーのデフォルト機能を取得する

	@param nKeyCode [in] キーコード
	@param nState [in] Shift,Ctrl,Altキー状態

	@return 機能番号

	@date 2007.02.22 ryoji 新規作成
*/
EFunctionCode CKeyBind::GetDefFuncCode( int nKeyCode, int nState )
{
	DLLSHAREDATA* pShareData = CShareData::getInstance()->GetShareData();
	if( pShareData == NULL )
		return F_DEFAULT;

	EFunctionCode nDefFuncCode = F_DEFAULT;
	if( nKeyCode == VK_F4 ){
		if( nState == _CTRL ){
			nDefFuncCode = F_FILECLOSE;	// 閉じて(無題)
			if( pShareData->m_Common.m_sTabBar.m_bDispTabWnd && !pShareData->m_Common.m_sTabBar.m_bDispTabWndMultiWin ){
				nDefFuncCode = F_WINCLOSE;	// 閉じる
			}
		}
		else if( nState == _ALT ){
			nDefFuncCode = F_WINCLOSE;	// 閉じる
			if( pShareData->m_Common.m_sTabBar.m_bDispTabWnd && !pShareData->m_Common.m_sTabBar.m_bDispTabWndMultiWin ){
				if( !pShareData->m_Common.m_sTabBar.m_bTab_CloseOneWin ){
					nDefFuncCode = F_GROUPCLOSE;	// グループを閉じる	// 2007.06.20 ryoji
				}
			}
		}
	}
	return nDefFuncCode;
}


/*! 特定のキー情報から機能コードを取得する

	@param KeyData [in] キー情報
	@param nState [in] Shift,Ctrl,Altキー状態
	@param bGetDefFuncCode [in] デフォルト機能を取得するかどうか

	@return 機能番号

	@date 2007.03.07 ryoji インライン関数から通常の関数に変更（BCCの最適化バグ対策）
*/
EFunctionCode CKeyBind::GetFuncCodeAt( KeyData& rKeyData, int nState, BOOL bGetDefFuncCode )
{
	if( 0 != rKeyData.m_nFuncCodeArr[nState] )
		return rKeyData.m_nFuncCodeArr[nState];
	if( bGetDefFuncCode )
		return GetDefFuncCode( rKeyData.m_nKeyCode, nState );
	return F_DEFAULT;
}



//! 初期値を割り当てるキー
struct DefaultKey
{
	short			keyCode;	//!< キーコード
	const WCHAR*	pName;		//!< キーの名前
};

//! 初期値を割り当てるキーの一覧 (各プリセットで共通)
// 下の機能コードの表 (○○DefaultKeyBindTable) は、この表と同じ順番に並べる
static const DefaultKey DefaultKeyTable[] = {
	/* マウスボタン */
	{ 0,	L"ダブルクリック" },
	{ 0,	L"右クリック" },
	{ 0,	L"中クリック" },
	{ 0,	L"左サイドクリック" },
	{ 0,	L"右サイドクリック" },
	{ 0,	L"トリプルクリック" },
	{ 0,	L"クアドラプルクリック" },

	/* ファンクションキー */
	{ VK_F1,	L"F1" },
	{ VK_F2,	L"F2" },
	{ VK_F3,	L"F3" },
	{ VK_F4,	L"F4" },
	{ VK_F5,	L"F5" },
	{ VK_F6,	L"F6" },
	{ VK_F7,	L"F7" },
	{ VK_F8,	L"F8" },
	{ VK_F9,	L"F9" },
	{ VK_F10,	L"F10" },
	{ VK_F11,	L"F11" },
	{ VK_F12,	L"F12" },
	{ VK_F13,	L"F13" },
	{ VK_F14,	L"F14" },
	{ VK_F15,	L"F15" },
	{ VK_F16,	L"F16" },
	{ VK_F17,	L"F17" },
	{ VK_F18,	L"F18" },
	{ VK_F19,	L"F19" },
	{ VK_F20,	L"F20" },
	{ VK_F21,	L"F21" },
	{ VK_F22,	L"F22" },
	{ VK_F23,	L"F23" },
	{ VK_F24,	L"F24" },

	/* 特殊キー */
	{ VK_TAB,	L"Tab" },
	{ VK_RETURN,	L"Enter" },
	{ VK_ESCAPE,	L"Esc" },
	{ VK_BACK,	L"BkSp" },
	{ VK_INSERT,	L"Ins" },
	{ VK_DELETE,	L"Del" },
	{ VK_HOME,	L"Home" },
	{ VK_END,	L"End(Help)" },
	{ VK_PAUSE,	L"Pause" },
	{ VK_LEFT,	L"←" },
	{ VK_UP,	L"↑" },
	{ VK_RIGHT,	L"→" },
	{ VK_DOWN,	L"↓" },
	{ VK_NEXT,	L"PgDn(RollUp)" },
	{ VK_PRIOR,	L"PgUp(RollDn)" },
	{ VK_SPACE,	L"Space" },

	/* 数字 */
	{ '0',	L"0" },
	{ '1',	L"1" },
	{ '2',	L"2" },
	{ '3',	L"3" },
	{ '4',	L"4" },
	{ '5',	L"5" },
	{ '6',	L"6" },
	{ '7',	L"7" },
	{ '8',	L"8" },
	{ '9',	L"9" },

	/* アルファベット */
	{ 'A',	L"A" },
	{ 'B',	L"B" },
	{ 'C',	L"C" },
	{ 'D',	L"D" },
	{ 'E',	L"E" },
	{ 'F',	L"F" },
	{ 'G',	L"G" },
	{ 'H',	L"H" },
	{ 'I',	L"I" },
	{ 'J',	L"J" },
	{ 'K',	L"K" },
	{ 'L',	L"L" },
	{ 'M',	L"M" },
	{ 'N',	L"N" },
	{ 'O',	L"O" },
	{ 'P',	L"P" },
	{ 'Q',	L"Q" },
	{ 'R',	L"R" },
	{ 'S',	L"S" },
	{ 'T',	L"T" },
	{ 'U',	L"U" },
	{ 'V',	L"V" },
	{ 'W',	L"W" },
	{ 'X',	L"X" },
	{ 'Y',	L"Y" },
	{ 'Z',	L"Z" },

	/* 記号 */
	{ 0x00bd,	L"-" },
	{ 0x00de,	L"^(英語')" },
	{ 0x00dc,	L"\\" },
	{ 0x00c0,	L"@(英語`)" },
	{ 0x00db,	L"[" },
	{ 0x00bb,	L";" },
	{ 0x00ba,	L":" },
	{ 0x00dd,	L"]" },
	{ 0x00bc,	L"," },
	{ 0x00be,	L"." },
	{ 0x00bf,	L"/" },
	{ 0x00e2,	L"_" },
	{ 0x00df,	L"_(PC-98)" },
	{ VK_APPS,	L"アプリキー" },
};
static_assert( _countof( DefaultKeyTable ) <= MAX_KEY_BIND, "キーの数が MAX_KEY_BIND を超えています" );

// キー割り当てのプリセットごとの機能コードの表
// 実行ファイルを小さくするため、機能コードだけを 2 バイトで持つ (行末のコメントは、DefaultKeyTable の同じ行のキーの名前)
static const WORD BenizakuraDefaultKeyBindTable[][8] = {

	// key binding
	// 順番は2進で下位3ビット[Alt][Ctrl][Shift]の組合せの順(それに2を加えた値)
	// 0,		1,		 			2(000),				3(001),				4(010),						5(011),				6(100),					7(101),				8(110),					9(111)			

	/* マウスボタン */
	//	なし,				Shitf+,				Ctrl+,						Shift+Ctrl+,		Alt+,					Shit+Alt+,			Ctrl+Alt+,				Shift+Ctrl+Alt+
	{	F_SEARCH_WORD,		F_SELECTWORD,		F_SELECTWORD,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "ダブルクリック"
	{	F_MENU_RBUTTON,		F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "右クリック"
	{	F_AUTOSCROLL,		F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "中クリック"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "左サイドクリック"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "右サイドクリック"
	{	F_SELECTLINE,		F_SELECTLINE,		F_SELECTLINE,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "トリプルクリック"
	{	F_SELECTALL,		F_SELECTALL,		F_SELECTALL,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "クアドラプルクリック"

	/* ファンクションキー */
	//	なし,				Shitf+,				Ctrl+,						Shift+Ctrl+,		Alt+,					Shit+Alt+,			Ctrl+Alt+,				Shift+Ctrl+Alt+
	{	F_CUSTMENU_1,		F_RECKEYMACRO,		F_EXECMD_DIALOG,			F_0,				F_0,					F_0,				F_0,					F_0				},	// "F1"
	{	F_CUSTMENU_2,		F_EXECKEYMACRO,		F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F2"
	{	F_CUSTMENU_3,		F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F3"
	{	F_CUSTMENU_4,		F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F4"
	{	F_CUSTMENU_5,		F_BOOKMARK_VIEW,	F_OPTION_TYPE,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "F5"
	{	F_BEGIN_SEL,		F_BEGIN_BOX,		F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F6"
	{	F_CUT,				F_EXEC_CALC,		F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F7"
	{	F_COPY,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F8"
	{	F_PASTE,			F_PASTEBOX,			F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F9"
	{	F_TAGJUMP,			F_TAGJUMPBACK,		F_SYMBOL_SEARCH,			F_0,				F_TAGS_MAKE,			F_0,				F_0,					F_0				},	// "F10"
	{	F_OUTLINE,			F_OUTLINE_TOGGLE,	F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F11"
	{	F_BOOKMARK_VIEW,	F_TAB_LIST_MENU,	F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F12"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F13"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F14"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F15"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F16"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F17"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F18"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F19"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F20"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F21"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F22"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F23"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F24"

	/* 特殊キー */
	//	なし,				Shitf+,				Ctrl+,						Shift+Ctrl+,		Alt+,					Shit+Alt+,			Ctrl+Alt+,				Shift+Ctrl+Alt+
	{	F_INDENT_TAB,		F_UNINDENT_TAB,		F_NEXTWINDOW,				F_PREVWINDOW,		F_0,					F_0,				F_0,					F_0				},	// "Tab"
	{	F_0,				F_0,				F_0,						F_0,				F_MAXIMIZE,				F_0,				F_0,					F_0				},	// "Enter"
	{	F_CANCEL_MODE,		F_UNDO,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "Esc"
	{	F_DELETE_BACK,		F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "BkSp"
	{	F_CHGMOD_INS,		F_PASTE,			F_PASTE,					F_0,				F_0,					F_0,				F_0,					F_0				},	// "Ins"
	{	F_DELETE,			F_WordDelete,		F_WordDelete,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "Del"
	{	F_NEXTWINDOW,		F_PREVWINDOW,		F_PREVWINDOW,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "Home"
	{	F_PREVWINDOW,		F_NEXTWINDOW,		F_NEXTWINDOW,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "End(Help)"
	{	F_NEXTWINDOW,		F_PREVWINDOW,		F_PREVWINDOW,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "Pause"
	{	F_LEFT,				F_GOLINETOP,		F_WORDLEFT,					F_WORDLEFT_SEL,		F_LEFT_BOX,				F_0,				F_0,					F_0				},	// "←"
	{	F_UP,				F_UP_SEL,			F_UP2,						F_UP2_SEL,			F_UP_BOX,				F_0,				F_0,					F_0				},	// "↑"
	{	F_RIGHT,			F_GOLINEEND,		F_WORDRIGHT,				F_WORDRIGHT_SEL,	F_RIGHT_BOX,			F_0,				F_0,					F_0				},	// "→"
	{	F_DOWN,				F_DOWN_SEL,			F_DOWN2,					F_DOWN2_SEL,		F_DOWN_BOX,				F_0,				F_0,					F_0				},	// "↓"
	{	F_HalfPageDown,		F_1PageDown,		F_NEXTWINDOW,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "PgDn(RollUp)"
	{	F_HalfPageUp,		F_1PageUp,			F_PREVWINDOW,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "PgUp(RollDn)"
	{	F_INDENT_SPACE,		F_UNINDENT_SPACE,	F_HOKAN,					F_0,				F_0,					F_0,				F_0,					F_0				},	// "Space"

	/* 数字 */
	//	なし,				Shitf+,				Ctrl+,						Shift+Ctrl+,		Alt+,					Shit+Alt+,			Ctrl+Alt+,				Shift+Ctrl+Alt+
	{	F_0,				F_0,				F_FONT_ZOOM_RESET,			F_0,				F_0,					F_0,				F_0,					F_0				},	// "0"
	{	F_0,				F_0,				F_FONT_MINIMIZE,			F_0,				F_0,					F_0,				F_0,					F_0				},	// "1"
	{	F_0,				F_0,				F_TAB_WIDTH_2,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "2"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "3"
	{	F_0,				F_0,				F_TAB_WIDTH_4,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "4"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "5"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "6"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "7"
	{	F_0,				F_0,				F_TAB_WIDTH_8,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "8"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "9"

	/* アルファベット */
	//	なし,				Shitf+,				Ctrl+,						Shift+Ctrl+,		Alt+,					Shit+Alt+,			Ctrl+Alt+,				Shift+Ctrl+Alt+
	{	F_0,				F_0,				F_SELECTALL,				F_EXEC_THG_ANNOTATE,F_0,					F_0,				F_0,					F_0				},	// "A"
	{	F_0,				F_0,				F_DUPLICATELINE,			F_CLANG_FORMAT,		F_0,					F_0,				F_0,					F_0				},	// "B"
	{	F_0,				F_0,				F_COPY,						F_GOFILEEND,		F_0,					F_0,				F_0,					F_0				},	// "C"
	{	F_0,				F_0,				F_WordDelete,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "D"
	{	F_0,				F_0,				F_WINLIST,					F_0,				F_0,					F_0,				F_0,					F_0				},	// "E"
	{	F_0,				F_0,				F_SEARCH_DIALOG,			F_EXEC_EXPLORER,	F_0,					F_0,				F_0,					F_0				},	// "F"
	{	F_0,				F_0,				F_GREP_DIALOG,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "G"
	{	F_0,				F_0,				F_OPEN_HfromtoC,			F_0,				F_0,					F_0,				F_0,					F_0				},	// "H"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "I"
	{	F_0,				F_0,				F_JUMP_DIALOG,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "J"
	{	F_0,				F_0,				F_BRACKETPAIR,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "K"
	{	F_0,				F_0,				F_SEARCH_WORD,				F_0,				F_SEARCH_WORDEND,		F_0,				F_0,					F_0				},	// "L"
	{	F_0,				F_0,				F_BOOKMARK_SET,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "M"
	{	F_0,				F_0,				F_SEARCH_NEXT,				F_0,				F_NEXTWINDOW,			F_0,				F_0,					F_0				},	// "N"
	{	F_0,				F_0,				F_SYMBOL_SEARCH,			F_SYMBOL_SEARCH,	F_0,					F_0,				F_0,					F_0				},	// "O"
	{	F_0,				F_0,				F_SEARCH_PREV,				F_0,				F_PREVWINDOW,			F_0,				F_0,					F_0				},	// "P"
	{	F_0,				F_0,				F_CUSTMENU_6,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "Q"
	{	F_0,				F_0,				F_REPLACE_DIALOG,			F_GOFILETOP,		F_0,					F_EXEC_EXPLORER,	F_0,					F_0				},	// "R"
	{	F_0,				F_0,				F_FILESAVE,					F_0,				F_0,					F_0,				F_0,					F_0				},	// "S"
	{	F_0,				F_0,				F_LineDeleteToEnd,			F_LineDeleteToEnd,	F_0,					F_0,				F_0,					F_0				},	// "T"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "U"
	{	F_0,				F_0,				F_PASTE,					F_LineDeleteToStart,F_0,					F_0,				F_0,					F_0				},	// "V"
	{	F_0,				F_0,				F_WINCLOSE,					F_0,				F_0,					F_0,				F_0,					F_0				},	// "W"
	{	F_0,				F_0,				F_CUT,						F_EXEC_CMD_PROMPT,	F_0,					F_0,				F_0,					F_0				},	// "X"
	{	F_0,				F_0,				F_CUT_LINE,					F_0,				F_0,					F_0,				F_0,					F_0				},	// "Y"
	{	F_0,				F_0,				F_UNDO,						F_REDO,				F_REDO,					F_0,				F_0,					F_0				},	// "Z"

	/* 記号 */
	//	なし,				Shitf+,				Ctrl+,						Shift+Ctrl+,		Alt+,					Shit+Alt+,			Ctrl+Alt+,				Shift+Ctrl+Alt+
	{	F_0,				F_0,				F_FONT_ZOOM_OUT,			F_0,				F_0,					F_0,				F_0,					F_0				},	// "-"
	{	F_0,				F_0,				F_COPYTAG,					F_0,				F_0,					F_0,				F_0,					F_0				},	// "^(英語')"
	{	F_0,				F_0,				F_COPYPATH,					F_BRACKETPAIR,		F_0,					F_0,				F_0,					F_0				},	// "\\"
	{	F_0,				F_0,				F_COPYLINES,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "@(英語`)"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "["
	{	F_0,				F_0,				F_FONT_ZOOM_IN,				F_FONT_ZOOM_IN,		F_0,					F_0,				F_0,					F_0				},	// ";"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// ":"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "]"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// ","
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "."
	{	F_0,				F_0,				F_SHOW_TAB_EOL_CHAR_CYCLE,	F_0,				F_0,					F_0,				F_0,					F_0				},	// "/"
	{	F_0,				F_0,				F_SHOW_LINE_NUMBER,			F_0,				F_0,					F_0,				F_0,					F_0				},	// "_"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "_(PC-98)"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "アプリキー"
};
static_assert( _countof( BenizakuraDefaultKeyBindTable ) == _countof( DefaultKeyTable ), "DefaultKeyTable と行数が異なります" );

#define _COPYWITHLINENUM F_COPYLINESWITHLINENUMBER

static const WORD SakuraDefaultKeyBindTable[][8] = {

	// key binding
	// 順番は2進で下位3ビット[Alt][Ctrl][Shift]の組合せの順(それに2を加えた値)
	// 0,		1,		 			2(000),				3(001),				4(010),						5(011),				6(100),					7(101),				8(110),					9(111)			

	/* マウスボタン */
	//	なし,				Shitf+,				Ctrl+,						Shift+Ctrl+,		Alt+,					Shit+Alt+,			Ctrl+Alt+,				Shift+Ctrl+Alt+
	{	F_SELECTWORD,		F_SELECTWORD,		F_SELECTWORD,				F_SELECTWORD,		F_SELECTWORD,			F_SELECTWORD,		F_SELECTWORD,			F_SELECTWORD	},	// "ダブルクリック"
	{	F_MENU_RBUTTON,		F_MENU_RBUTTON,		F_MENU_RBUTTON,				F_MENU_RBUTTON,		F_0,					F_0,				F_0,					F_0				},	// "右クリック"
	{	F_AUTOSCROLL,		F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "中クリック"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "左サイドクリック"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "右サイドクリック"
	{	F_SELECTLINE,		F_SELECTLINE,		F_SELECTLINE,				F_SELECTLINE,		F_SELECTLINE,			F_SELECTLINE,		F_SELECTLINE,			F_SELECTLINE	},	// "トリプルクリック"
	{	F_SELECTALL,		F_SELECTALL,		F_SELECTALL,				F_SELECTALL,		F_SELECTALL,			F_SELECTALL,		F_SELECTALL,			F_SELECTALL		},	// "クアドラプルクリック"

	/* ファンクションキー */
	//	なし,				Shitf+,				Ctrl+,						Shift+Ctrl+,		Alt+,					Shit+Alt+,			Ctrl+Alt+,				Shift+Ctrl+Alt+
	{	F_0,				F_MENU_ALLFUNC,		F_0,						F_ABOUT,			F_0,					F_0,				F_0,					F_0				},	// "F1"
	{	F_BOOKMARK_NEXT,	F_BOOKMARK_PREV,	F_BOOKMARK_SET,				F_BOOKMARK_RESET,	F_BOOKMARK_VIEW,		F_0,				F_0,					F_0				},	// "F2"
	{	F_SEARCH_NEXT,		F_SEARCH_PREV,		F_SEARCH_CLEARMARK,			F_JUMP_SRCHSTARTPOS,F_0,					F_0,				F_0,					F_0				},	// "F3"
	{	F_SPLIT_V,			F_SPLIT_H,			F_0,						F_FILECLOSE_OPEN,	F_0,					F_EXITALLEDITORS,	F_EXITALL,				F_0				},	// "F4"
	{	F_REDRAW,			F_0,				F_EXECMD_DIALOG,			F_0,				F_0,					F_0,				F_TABTOSPACE,			F_SPACETOTAB	},	// "F5"
	{	F_BEGIN_SEL,		F_BEGIN_BOX,		F_TOLOWER,					F_0,				F_0,					F_0,				F_0,					F_0				},	// "F6"
	{	F_CUT,				F_0,				F_TOUPPER,					F_0,				F_0,					F_0,				F_0,					F_0				},	// "F7"
	{	F_COPY,				F_COPY_CRLF,		F_TOHANKAKU,				F_0,				F_CODECNV_UTF82SJIS,	F_CODECNV_SJIS2UTF8,F_FILE_REOPEN_UTF8,		F_0				},	// "F8"
	{	F_PASTE,			F_PASTEBOX,			F_TOZENKAKUKATA,			F_0,				F_CODECNV_UNICODE2SJIS,	F_0,				F_FILE_REOPEN_UNICODE,	F_0				},	// "F9"
	{	F_0,				F_DUPLICATELINE,	F_TOZENKAKUHIRA,			F_0,				F_CODECNV_EUC2SJIS,		F_CODECNV_SJIS2EUC,	F_FILE_REOPEN_EUC,		F_0				},	// "F10"
	{	F_OUTLINE,			F_0,				F_HANKATATOZENKATA,			F_0,				F_0,					F_0,				F_0,					F_0				},	// "F11"
	{	F_TAGJUMP,			F_TAGJUMPBACK,		F_HANKATATOZENHIRA,			F_0,				F_CODECNV_AUTO2SJIS,	F_0,				F_FILE_REOPEN_SJIS,		F_0				},	// "F12"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F13"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F14"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F15"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F16"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F17"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F18"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F19"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F20"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F21"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F22"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F23"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F24"

	/* 特殊キー */
	//	なし,				Shitf+,				Ctrl+,						Shift+Ctrl+,		Alt+,					Shit+Alt+,			Ctrl+Alt+,				Shift+Ctrl+Alt+
	{	F_INDENT_TAB,		F_UNINDENT_TAB,		F_NEXTWINDOW,				F_PREVWINDOW,		F_0,					F_0,				F_0,					F_0				},	// "Tab"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "Enter"
	{	F_CANCEL_MODE,		F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "Esc"
	{	F_DELETE_BACK,		F_0,				F_WordDeleteToStart,		F_0,				F_0,					F_0,				F_0,					F_0				},	// "BkSp"
	{	F_CHGMOD_INS,		F_PASTE,			F_COPY,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "Ins"
	{	F_DELETE,			F_CUT,				F_WordDeleteToEnd,			F_0,				F_0,					F_0,				F_0,					F_0				},	// "Del"
	{	F_GOLINETOP,		F_GOLINETOP_SEL,	F_GOFILETOP,				F_GOFILETOP_SEL,	F_GOLINETOP_BOX,		F_0,				F_GOFILETOP_BOX,		F_0				},	// "Home"
	{	F_GOLINEEND,		F_GOLINEEND_SEL,	F_GOFILEEND,				F_GOFILEEND_SEL,	F_GOLINEEND_BOX,		F_0,				F_GOFILEEND_BOX,		F_0				},	// "End(Help)"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "Pause"
	{	F_LEFT,				F_LEFT_SEL,			F_WORDLEFT,					F_WORDLEFT_SEL,		F_LEFT_BOX,				F_0,				F_WORDLEFT_BOX,			F_0				},	// "←"
	{	F_UP,				F_UP_SEL,			F_WndScrollDown,			F_UP2_SEL,			F_UP_BOX,				F_0,				F_UP2_BOX,				F_MAXIMIZE_V	},	// "↑"
	{	F_RIGHT,			F_RIGHT_SEL,		F_WORDRIGHT,				F_WORDRIGHT_SEL,	F_RIGHT_BOX,			F_0,				F_WORDRIGHT_BOX,		F_MAXIMIZE_H	},	// "→"
	{	F_DOWN,				F_DOWN_SEL,			F_WndScrollUp,				F_DOWN2_SEL,		F_DOWN_BOX,				F_0,				F_DOWN2_BOX,			F_MINIMIZE_ALL	},	// "↓"
	{	F_1PageDown,		F_1PageDown_Sel,	F_HalfPageDown,				F_HalfPageDown_Sel,	F_1PageDown_BOX,		F_0,				F_HalfPageDown_BOX,		F_0				},	// "PgDn(RollUp)"
	{	F_1PageUp,			F_1PageUp_Sel,		F_HalfPageUp,				F_HalfPageUp_Sel,	F_1PageUp_BOX,			F_0,				F_HalfPageUp_BOX,		F_0				},	// "PgUp(RollDn)"
	{	F_INDENT_SPACE,		F_UNINDENT_SPACE,	F_HOKAN,					F_0,				F_0,					F_0,				F_0,					F_0				},	// "Space"

	/* 数字 */
	//	なし,				Shitf+,				Ctrl+,						Shift+Ctrl+,		Alt+,					Shit+Alt+,			Ctrl+Alt+,				Shift+Ctrl+Alt+
	{	F_0,				F_0,				F_0,						F_0,				F_CUSTMENU_10,			F_CUSTMENU_20,		F_0,					F_0				},	// "0"
	{	F_0,				F_0,				F_SHOWTOOLBAR,				F_CUSTMENU_21,		F_CUSTMENU_1,			F_CUSTMENU_11,		F_0,					F_0				},	// "1"
	{	F_0,				F_0,				F_SHOWFUNCKEY,				F_CUSTMENU_22,		F_CUSTMENU_2,			F_CUSTMENU_12,		F_0,					F_0				},	// "2"
	{	F_0,				F_0,				F_SHOWSTATUSBAR,			F_CUSTMENU_23,		F_CUSTMENU_3,			F_CUSTMENU_13,		F_0,					F_0				},	// "3"
	{	F_0,				F_0,				F_TYPE_LIST,				F_CUSTMENU_24,		F_CUSTMENU_4,			F_CUSTMENU_14,		F_0,					F_0				},	// "4"
	{	F_0,				F_0,				F_OPTION_TYPE,				F_0,				F_CUSTMENU_5,			F_CUSTMENU_15,		F_0,					F_0				},	// "5"
	{	F_0,				F_0,				F_OPTION,					F_0,				F_CUSTMENU_6,			F_CUSTMENU_16,		F_0,					F_0				},	// "6"
	{	F_0,				F_0,				F_FONT,						F_0,				F_CUSTMENU_7,			F_CUSTMENU_17,		F_0,					F_0				},	// "7"
	{	F_0,				F_0,				F_0,						F_0,				F_CUSTMENU_8,			F_CUSTMENU_18,		F_0,					F_0				},	// "8"
	{	F_0,				F_0,				F_0,						F_0,				F_CUSTMENU_9,			F_CUSTMENU_19,		F_0,					F_0				},	// "9"

	/* アルファベット */
	//	なし,				Shitf+,				Ctrl+,						Shift+Ctrl+,		Alt+,					Shit+Alt+,			Ctrl+Alt+,				Shift+Ctrl+Alt+
	{	F_0,				F_0,				F_SELECTALL,				F_0,				F_SORT_ASC,				F_0,				F_0,					F_0				},	// "A"
	{	F_0,				F_0,				F_BROWSE,					F_0,				F_0,					F_0,				F_0,					F_0				},	// "B"
	{	F_0,				F_0,				F_COPY,						F_OPEN_HfromtoC,	F_0,					F_0,				F_0,					F_0				},	// "C"
	{	F_0,				F_0,				F_WordCut,					F_WordDelete,		F_SORT_DESC,			F_0,				F_0,					F_0				},	// "D"
	{	F_0,				F_0,				F_CUT_LINE,					F_DELETE_LINE,		F_0,					F_0,				F_CASCADE,				F_0				},	// "E"
	{	F_0,				F_0,				F_SEARCH_DIALOG,			F_0,				F_0,					F_0,				F_0,					F_0				},	// "F"
	{	F_0,				F_0,				F_GREP_DIALOG,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "G"
	{	F_0,				F_0,				F_CURLINECENTER,			F_OPEN_HfromtoC,	F_0,					F_0,				F_TILE_V,				F_0				},	// "H"
	{	F_0,				F_0,				F_DUPLICATELINE,			F_0,				F_0,					F_0,				F_0,					F_0				},	// "I"
	{	F_0,				F_0,				F_JUMP_DIALOG,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "J"
	{	F_0,				F_0,				F_LineCutToEnd,				F_LineDeleteToEnd,	F_0,					F_0,				F_0,					F_0				},	// "K"
	{	F_0,				F_0,				F_LOADKEYMACRO,				F_EXECKEYMACRO,		F_LTRIM,				F_0,				F_TOLOWER,				F_TOUPPER		},	// "L"
	{	F_0,				F_0,				F_SAVEKEYMACRO,				F_RECKEYMACRO,		F_MERGE,				F_0,				F_0,					F_0				},	// "M"
	{	F_0,				F_0,				F_FILENEW,					F_0,				F_JUMPHIST_NEXT,		F_0,				F_0,					F_0				},	// "N"
	{	F_0,				F_0,				F_FILEOPEN,					F_0,				F_0,					F_0,				F_0,					F_0				},	// "O"
	{	F_0,				F_0,				F_PRINT,					F_PRINT_PREVIEW,	F_JUMPHIST_PREV,		F_0,				F_PRINT_PAGESETUP,		F_0				},	// "P"
	{	F_0,				F_0,				F_CREATEKEYBINDLIST,		F_0,				F_0,					F_0,				F_0,					F_0				},	// "Q"
	{	F_0,				F_0,				F_REPLACE_DIALOG,			F_0,				F_RTRIM,				F_EXEC_EXPLORER,	F_0,					F_0				},	// "R"
	{	F_0,				F_0,				F_FILESAVE,					F_FILESAVEAS_DIALOG,F_0,					F_0,				F_TMPWRAPSETTING,		F_0				},	// "S"
	{	F_0,				F_0,				F_TAGJUMP,					F_TAGJUMPBACK,		F_0,					F_0,				F_TILE_H,				F_0				},	// "T"
	{	F_0,				F_0,				F_LineCutToStart,			F_LineDeleteToStart,F_0,					F_0,				F_WRAPWINDOWWIDTH,		F_0				},	// "U"
	{	F_0,				F_0,				F_PASTE,					F_0,				F_0,					F_0,				F_0,					F_0				},	// "V"
	{	F_0,				F_0,				F_SELECTWORD,				F_0,				F_0,					F_0,				F_TMPWRAPWINDOW,		F_0				},	// "W"
	{	F_0,				F_0,				F_CUT,						F_0,				F_0,					F_0,				F_TMPWRAPNOWRAP,		F_0				},	// "X"
	{	F_0,				F_0,				F_REDO,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "Y"
	{	F_0,				F_0,				F_UNDO,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "Z"

	/* 記号 */
	//	なし,				Shitf+,				Ctrl+,						Shift+Ctrl+,		Alt+,					Shit+Alt+,			Ctrl+Alt+,				Shift+Ctrl+Alt+
	{	F_0,				F_0,				F_COPYFNAME,				F_SPLIT_V,			F_0,					F_0,				F_0,					F_0				},	// "-"
	{	F_0,				F_0,				F_COPYTAG,					F_0,				F_0,					F_0,				F_0,					F_0				},	// "^(英語')"
	{	F_0,				F_0,				F_COPYPATH,					F_SPLIT_H,			F_0,					F_0,				F_0,					F_0				},	// "\\"
	{	F_0,				F_0,				F_COPYLINES,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "@(英語`)"
	{	F_0,				F_0,				F_BRACKETPAIR,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "["
	{	F_0,				F_0,				F_0,						F_SPLIT_VH,			F_INS_DATE,				F_0,				F_0,					F_0				},	// ";"
	{	F_0,				F_0,				_COPYWITHLINENUM,			F_0,				F_INS_TIME,				F_0,				F_0,					F_0				},	// ":"
	{	F_0,				F_0,				F_BRACKETPAIR,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "]"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// ","
	{	F_0,				F_0,				F_COPYLINESASPASSAGE,		F_0,				F_0,					F_0,				F_0,					F_0				},	// "."
	{	F_0,				F_0,				F_HOKAN,					F_0,				F_0,					F_0,				F_0,					F_0				},	// "/"
	{	F_0,				F_0,				F_UNDO,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "_"
	{	F_0,				F_0,				F_UNDO,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "_(PC-98)"
	{	F_MENU_RBUTTON,		F_MENU_RBUTTON,		F_MENU_RBUTTON,				F_MENU_RBUTTON,		F_MENU_RBUTTON,			F_MENU_RBUTTON,		F_MENU_RBUTTON,			F_MENU_RBUTTON	},	// "アプリキー"
};
static_assert( _countof( SakuraDefaultKeyBindTable ) == _countof( DefaultKeyTable ), "DefaultKeyTable と行数が異なります" );

static const WORD HidemaruDefaultKeyBindTable[][8] = {
	/* マウスボタン */
	//	なし,				Shitf+,				Ctrl+,						Shift+Ctrl+,		Alt+,					Shit+Alt+,			Ctrl+Alt+,				Shift+Ctrl+Alt+
	{	F_SELECTWORD,		F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "ダブルクリック"
	{	F_MENU_RBUTTON,		F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "右クリック"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "中クリック"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "左サイドクリック"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "右サイドクリック"
	{	F_SELECTLINE,		F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "トリプルクリック"
	{	F_SELECTALL,		F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "クアドラプルクリック"

	/* ファンクションキー */
	//	なし,				Shitf+,				Ctrl+,						Shift+Ctrl+,		Alt+,					Shit+Alt+,			Ctrl+Alt+,				Shift+Ctrl+Alt+
	{	F_0,				F_RECKEYMACRO,		F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F1"
	{	F_0,				F_EXECKEYMACRO,		F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F2"
	{	F_SEARCH_NEXT,		F_SEARCH_PREV,		F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F3"
	{ /* 次の結果 */ F_0, 	/* 前の結果 */ F_0,	F_FILECLOSE,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "F4"
	{	F_WordCopy,			F_COPYLINES,		F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F5"
	{ /*分割Win切替*/ F_0,	F_BEGIN_SEL,		F_NEXTWINDOW,				F_PREVWINDOW,		F_0,					F_0,				F_0,					F_0				},	// "F6"
	{	F_CUT,				/* 追加切抜 */ F_0,	F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F7"
	{	F_COPY,				/*追加コピー*/ F_0,	F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F8"
	{	F_PASTE,			F_PASTEBOX,			F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F9"
	{	F_TAGJUMP,			F_MENU_RBUTTON,		F_DIRECT_TAGJUMP,			F_TAGJUMPBACK,		F_0,					F_0,				F_0,					F_0				},	// "F10"
	{	F_OUTLINE,			F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F11"
	{	F_SHOW_LINE_NUMBER,	F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F12"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F13"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F14"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F15"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F16"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F17"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F18"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F19"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F20"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F21"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F22"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F23"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F24"

	/* 特殊キー */
	//	なし,				Shitf+,				Ctrl+,						Shift+Ctrl+,		Alt+,					Shit+Alt+,			Ctrl+Alt+,				Shift+Ctrl+Alt+
	{	F_INDENT_TAB,		F_UNINDENT_TAB,		F_NEXTWINDOW,				F_PREVWINDOW,		F_0,					F_0,				F_0,					F_0				},	// "Tab"
	{	F_0,				/* 空行挿入 */ F_0,	F_DELETE_LINE,				F_0,				F_HOKAN,				F_0,				F_0,					F_0				},	// "Enter"
	{	F_CANCEL_MODE,		F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "Esc"
	{	F_DELETE_BACK,		F_0,				F_DELETE_BACK,				F_0,				F_UNDO,					F_REDO,				F_0,					F_0				},	// "BkSp"
	{	F_CHGMOD_INS,		F_PASTE,			F_COPY,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "Ins"
	{	F_DELETE,			F_CUT,				F_WordDeleteToEnd,			F_0,				F_0,					F_0,				F_0,					F_0				},	// "Del"
	{	F_GOLINETOP,		F_GOLINETOP_SEL,	F_GOFILETOP,				F_GOFILETOP_SEL,	F_0,					F_0,				F_0,					F_0				},	// "Home"
	{	F_GOLINEEND,		F_GOLINEEND_SEL,	F_GOFILEEND,				F_GOFILEEND_SEL,	F_0,					F_0,				F_0,					F_0				},	// "End(Help)"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "Pause"
	{	F_LEFT,				F_LEFT_SEL,			F_WORDLEFT,					F_WORDLEFT_SEL,		/* 折りたたみ */ F_0,	F_0,				F_0,					F_0				},	// "←"
	{	F_UP,				F_UP_SEL,			F_UP2,						F_UP2_SEL,			F_GOPREVPARAGRAPH,		F_0,				F_0,					F_0				},	// "↑"
	{	F_RIGHT,			F_RIGHT_SEL,		F_WORDRIGHT,				F_WORDRIGHT_SEL,	/* 展開 */ F_0,			F_0,				F_0,					F_0				},	// "→"
	{	F_DOWN,				F_DOWN_SEL,			F_DOWN2,					F_DOWN2_SEL,		F_GONEXTPARAGRAPH,		F_0,				F_0,					F_0				},	// "↓"
	{	F_1PageDown,		F_1PageDown_Sel,	F_0,						F_1PageDown_Sel,	F_0,					F_0,				F_0,					F_0				},	// "PgDn(RollUp)"
	{	F_1PageUp,			F_1PageUp_Sel,		F_0,						F_1PageUp_Sel,		F_0,					F_0,				F_0,					F_0				},	// "PgUp(RollDn)"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "Space"

	/* 数字 */
	//	なし,				Shitf+,				Ctrl+,						Shift+Ctrl+,		Alt+,					Shit+Alt+,			Ctrl+Alt+,				Shift+Ctrl+Alt+
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "0"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "1"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "2"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "3"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "4"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "5"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "6"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "7"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "8"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "9"

	/* アルファベット */
	//	なし,				Shitf+,				Ctrl+,						Shift+Ctrl+,		Alt+,					Shit+Alt+,			Ctrl+Alt+,				Shift+Ctrl+Alt+
	{	F_0,				F_0,				F_SELECTALL,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "A"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "B"
	{	F_0,				F_0,				F_COPY,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "C"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "D"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "E"
	{	F_0,				F_0,				F_SEARCH_DIALOG,			F_GREP_DIALOG,		F_0,					F_0,				F_0,					F_0				},	// "F"
	{	F_0,				F_0,				F_JUMP_DIALOG,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "G"
	{	F_0,				F_0,				F_DELETE_BACK,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "H"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "I"
	{	F_0,				F_0,				F_INSERT_NEWLINE,			F_0,				F_0,					F_0,				F_0,					F_0				},	// "J"
	{	F_0,				F_0,				F_BRACKETPAIR,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "K"
	{	F_0,				F_0,				F_JUMP_LASTEDITPOS,			F_0,				F_0,					F_0,				F_0,					F_0				},	// "L"
	{	F_0,				F_0,				F_INSERT_NEWLINE,			F_0,				F_0,					F_0,				F_0,					F_0				},	// "M"
	{	F_0,				F_0,				F_FILENEW,					/*下の強調行*/ F_0,	F_0,					F_0,				F_0,					F_0				},	// "N"
	{	F_0,				F_0,				F_FILEOPEN,					F_0,				F_0,					F_0,				F_0,					F_0				},	// "O"
	{	F_0,				F_0,				F_PRINT,					/*上の強調行*/ F_0,	F_0,					F_0,				F_0,					F_0				},	// "P"
	{	F_0,				F_0,				F_CUSTMENU_6,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "Q"
	{	F_0,				F_0,				F_REPLACE_DIALOG,			F_0,				F_0,					F_EXEC_EXPLORER,	F_0,					F_0				},	// "R"
	{	F_0,				F_0,				F_FILESAVE,					F_0,				F_0,					F_0,				F_0,					F_0				},	// "S"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "T"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "U"
	{	F_0,				F_0,				F_PASTE,					F_0,				F_0,					F_0,				F_0,					F_0				},	// "V"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "W"
	{	F_0,				F_0,				F_CUT,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "X"
	{	F_0,				F_0,				F_REDO,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "Y"
	{	F_0,				F_0,				F_UNDO,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "Z"

	/* 記号 */
	//	なし,				Shitf+,				Ctrl+,						Shift+Ctrl+,		Alt+,					Shit+Alt+,			Ctrl+Alt+,				Shift+Ctrl+Alt+
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "-"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "^(英語')"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "\\"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "@(英語`)"
	{	F_0,				F_0,				F_BRACKETPAIR,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "["
	{ /* + */	F_0,		F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// ";"
	{ /* * */	F_0,		F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// ":"
	{	F_0,				F_0,				F_BRACKETPAIR,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "]"
	{ /* < */	F_0,		F_0,				F_WORDLEFT,					/*単語の先頭*/ F_0,	F_0,					F_0,				F_0,					F_0				},	// ","
	{ /* > */	F_0,		F_0,				F_WORDRIGHT,				/*単語の最後*/ F_0,	F_0,					F_0,				F_0,					F_0				},	// "."
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "/"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "_"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "_(PC-98)"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "アプリキー"
};
static_assert( _countof( HidemaruDefaultKeyBindTable ) == _countof( DefaultKeyTable ), "DefaultKeyTable と行数が異なります" );

// VS Code (Windows 版) の既定のキー割り当て。該当する機能がない主なキーには、VS Code での機能をコメントで記載する
static const WORD VsCodeDefaultKeyBindTable[][8] = {
	/* マウスボタン */
	//	なし,				Shitf+,				Ctrl+,						Shift+Ctrl+,		Alt+,					Shit+Alt+,			Ctrl+Alt+,				Shift+Ctrl+Alt+
	{	F_SEARCH_WORD,		F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "ダブルクリック"
	{	F_MENU_RBUTTON,		F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "右クリック"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "中クリック"
	{	F_JUMPHIST_PREV,	F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "左サイドクリック"
	{	F_JUMPHIST_NEXT,	F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "右サイドクリック"
	{	F_SELECTLINE,		F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "トリプルクリック"
	{	F_SELECTALL,		F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "クアドラプルクリック"

	/* ファンクションキー */
	//	なし,				Shitf+,				Ctrl+,						Shift+Ctrl+,		Alt+,					Shit+Alt+,			Ctrl+Alt+,				Shift+Ctrl+Alt+
	{	F_MENU_ALLFUNC,		F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F1"
	{	/*名前の変更*/ F_0,	F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F2"
	{	F_SEARCH_NEXT,		F_SEARCH_PREV,		F_SEARCH_WORD,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "F3"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F4"
	{	F_EXECKEYMACRO,		F_RECKEYMACRO,		F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F5"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F6"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F7"
	{	/*次の問題*/ F_0,	F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F8"
	{	F_BOOKMARK_SET,		F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F9"
	{	/*ステップ実行*/ F_0,	F_MENU_RBUTTON,	F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F10"
	{	F_MAXIMIZE,			F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F11"
	{	F_TAGJUMP,			F_TAGJUMPBACK,		F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F12"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F13"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F14"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F15"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F16"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F17"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F18"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F19"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F20"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F21"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F22"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F23"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "F24"

	/* 特殊キー */
	//	なし,				Shitf+,				Ctrl+,						Shift+Ctrl+,		Alt+,					Shit+Alt+,			Ctrl+Alt+,				Shift+Ctrl+Alt+
	{	F_INDENT_TAB,		F_UNINDENT_TAB,		F_NEXTWINDOW,				F_PREVWINDOW,		F_0,					F_0,				F_0,					F_0				},	// "Tab"
	{	F_0,				F_0,				/*下に行を挿入*/ F_0,		/*上に行挿入*/ F_0,	F_0,					F_0,				F_0,					F_0				},	// "Enter"
	{	F_CANCEL_MODE,		F_CANCEL_MODE,		F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "Esc"
	{	F_DELETE_BACK,		F_DELETE_BACK,		F_WordDeleteToStart,		F_0,				F_0,					F_0,				F_0,					F_0				},	// "BkSp"
	{	F_CHGMOD_INS,		F_PASTE,			F_COPY,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "Ins"
	{	F_DELETE,			F_CUT,				F_WordDeleteToEnd,			F_0,				F_0,					F_0,				F_0,					F_0				},	// "Del"
	{	F_GOLINETOP,		F_GOLINETOP_SEL,	F_GOFILETOP,				F_GOFILETOP_SEL,	F_0,					F_0,				F_0,					F_0				},	// "Home"
	{	F_GOLINEEND,		F_GOLINEEND_SEL,	F_GOFILEEND,				F_GOFILEEND_SEL,	F_0,					F_0,				F_0,					F_0				},	// "End(Help)"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "Pause"
	{	F_LEFT,				F_LEFT_SEL,			F_WORDLEFT,					F_WORDLEFT_SEL,		F_JUMPHIST_PREV,		F_0,				F_TAB_JOINTPREV,		F_LEFT_BOX		},	// "←"
	{	F_UP,				F_UP_SEL,			F_WndScrollDown,			F_UP_SEL,			/*行を上に移動*/ F_0,	F_DUPLICATELINE,	F_UP_BOX,				F_UP_BOX		},	// "↑"
	{	F_RIGHT,			F_RIGHT_SEL,		F_WORDRIGHT,				F_WORDRIGHT_SEL,	F_JUMPHIST_NEXT,		F_0,				F_TAB_JOINTNEXT,		F_RIGHT_BOX		},	// "→"
	{	F_DOWN,				F_DOWN_SEL,			F_WndScrollUp,				F_DOWN_SEL,			/*行を下に移動*/ F_0,	F_DUPLICATELINE,	F_DOWN_BOX,				F_DOWN_BOX		},	// "↓"
	{	F_1PageDown,		F_1PageDown_Sel,	F_NEXTWINDOW,				F_TAB_MOVERIGHT,	F_0,					F_0,				F_0,					F_1PageDown_BOX	},	// "PgDn(RollUp)"
	{	F_1PageUp,			F_1PageUp_Sel,		F_PREVWINDOW,				F_TAB_MOVELEFT,		F_0,					F_0,				F_0,					F_1PageUp_BOX	},	// "PgUp(RollDn)"
	{	F_0,				F_0,				F_HOKAN,					F_0,				F_0,					F_0,				F_0,					F_0				},	// "Space"

	/* 数字 */
	//	なし,				Shitf+,				Ctrl+,						Shift+Ctrl+,		Alt+,					Shit+Alt+,			Ctrl+Alt+,				Shift+Ctrl+Alt+
	{	F_0,				F_0,				F_FONT_ZOOM_RESET,			F_0,				F_0,					F_0,				F_0,					F_0				},	// "0"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "1"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "2"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "3"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "4"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "5"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "6"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "7"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "8"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "9"

	/* アルファベット */
	//	なし,				Shitf+,				Ctrl+,						Shift+Ctrl+,		Alt+,					Shit+Alt+,			Ctrl+Alt+,				Shift+Ctrl+Alt+
	{	F_0,				F_0,				F_SELECTALL,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "A"
	{	F_0,				F_0,				F_OUTLINE_TOGGLE,			F_0,				F_0,					F_0,				F_0,					F_0				},	// "B"
	{	F_0,				F_0,				F_COPY,						F_EXEC_CMD_PROMPT,	F_0,					F_COPYPATH,			F_0,					F_0				},	// "C"
	{	F_0,				F_0,				F_SELECTWORD,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "D"
	{	F_0,				F_0,				F_WINLIST,					F_0,				F_0,					F_0,				F_0,					F_0				},	// "E"
	{	F_0,				F_0,				F_SEARCH_DIALOG,			F_GREP_DIALOG,		F_0,					F_CLANG_FORMAT,		F_0,					F_0				},	// "F"
	{	F_0,				F_0,				F_JUMP_DIALOG,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "G"
	{	F_0,				F_0,				F_REPLACE_DIALOG,			/*Grep置換*/ F_0,	F_0,					F_0,				F_0,					F_0				},	// "H"
	{	F_0,				F_0,				F_HOKAN,					F_0,				F_0,					F_0,				F_0,					F_0				},	// "I"
	{	F_0,				F_0,				F_WIN_OUTPUT,				F_0,				F_0,					F_0,				F_0,					F_0				},	// "J"
	{	F_0,				F_0,				F_CUSTMENU_7,				F_DELETE_LINE,		F_0,					F_0,				F_0,					F_0				},	// "K"
	{	F_0,				F_0,				F_SELECTLINE,				/*一致を選択*/ F_0,	F_0,					F_0,				F_0,					F_0				},	// "L"
	{	F_0,				F_0,				F_BOOKMARK_VIEW,			F_0,				F_0,					F_0,				F_0,					F_0				},	// "M"
	{	F_0,				F_0,				F_FILENEW,					F_FILENEW_NEWWINDOW,	F_0,				F_0,				F_0,					F_0				},	// "N"
	{	F_0,				F_0,				F_FILEOPEN,					F_OUTLINE,			F_0,					F_0,				F_0,					F_0				},	// "O"
	{	F_0,				F_0,				F_SYMBOL_SEARCH,			F_MENU_ALLFUNC,		F_0,					F_0,				F_0,					F_0				},	// "P"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "Q"
	{	F_0,				F_0,				/*最近使ったファイル*/ F_0,	F_0,				F_0,					F_EXEC_EXPLORER,	F_0,					F_0				},	// "R"
	{	F_0,				F_0,				F_FILESAVE,					F_FILESAVEAS_DIALOG,	F_0,				F_0,				F_0,					F_0				},	// "S"
	{	F_0,				F_0,				F_SYMBOL_SEARCH,			/*閉タブ復元*/ F_0,	F_0,					F_0,				F_0,					F_0				},	// "T"
	{	F_0,				F_0,				/*カーソルを戻す*/ F_0,		F_WIN_OUTPUT,		F_0,					F_0,				F_0,					F_0				},	// "U"
	{	F_0,				F_0,				F_PASTE,					F_0,				F_0,					F_0,				F_0,					F_0				},	// "V"
	{	F_0,				F_0,				F_WINCLOSE,					F_GROUPCLOSE,		F_0,					F_0,				F_0,					F_0				},	// "W"
	{	F_0,				F_0,				F_CUT,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "X"
	{	F_0,				F_0,				F_REDO,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "Y"
	{	F_0,				F_0,				F_UNDO,						F_REDO,				F_WRAPWINDOWWIDTH,		F_0,				F_0,					F_0				},	// "Z"

	/* 記号 */
	//	なし,				Shitf+,				Ctrl+,						Shift+Ctrl+,		Alt+,					Shit+Alt+,			Ctrl+Alt+,				Shift+Ctrl+Alt+
	{	F_0,				F_0,				F_FONT_ZOOM_OUT,			F_FONT_ZOOM_OUT,	F_0,					F_0,				F_0,					F_0				},	// "-"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "^(英語')"
	{	F_0,				F_0,				F_SPLIT_H,					F_BRACKETPAIR,		F_0,					F_0,				F_0,					F_0				},	// "\\"
	{	F_0,				F_0,				F_EXEC_CMD_PROMPT,			F_EXEC_CMD_PROMPT,	F_0,					F_0,				F_0,					F_0				},	// "@(英語`)"
	{	F_0,				F_0,				/*逆インデント*/ F_0,		/*折りたたみ*/ F_0,	F_0,					F_0,				F_0,					F_0				},	// "["
	{	F_0,				F_0,				F_FONT_ZOOM_IN,				F_FONT_ZOOM_IN,		F_0,					F_0,				F_0,					F_0				},	// ";"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// ":"
	{	F_0,				F_0,				/*インデント*/ F_0,			/*展開*/ F_0,		F_0,					F_0,				F_0,					F_0				},	// "]"
	{	F_0,				F_0,				F_OPTION,					F_0,				F_0,					F_0,				F_0,					F_0				},	// ","
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "."
	{	F_0,				F_0,				/*行コメント*/ F_0,			F_0,				F_0,					F_0,				F_0,					F_0				},	// "/"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "_"
	{	F_0,				F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "_(PC-98)"
	{	F_MENU_RBUTTON,		F_0,				F_0,						F_0,				F_0,					F_0,				F_0,					F_0				},	// "アプリキー"
};
static_assert( _countof( VsCodeDefaultKeyBindTable ) == _countof( DefaultKeyTable ), "DefaultKeyTable と行数が異なります" );

bool CKeyBind::InitKeyAssign(DLLSHAREDATA* pShareData)
{
	SetDefaultKeyBind(&pShareData->m_Common.m_sKeyBind, &BenizakuraDefaultKeyBindTable[0]);
	return true;
}


void CKeyBind::SetDefaultKeyBindToBenizakura(struct CommonSetting_KeyBind* pKeyBind)
{
	SetDefaultKeyBind(pKeyBind, &BenizakuraDefaultKeyBindTable[0]);
}


void CKeyBind::SetDefaultKeyBindToSakura(struct CommonSetting_KeyBind* pKeyBind)
{
	SetDefaultKeyBind(pKeyBind, &SakuraDefaultKeyBindTable[0]);
}


void CKeyBind::SetDefaultKeyBindToHidemaru(struct CommonSetting_KeyBind* pKeyBind)
{
	SetDefaultKeyBind(pKeyBind, &HidemaruDefaultKeyBindTable[0]);
}


/*!
 * CKeyBind::SetDefaultKeyBindToVsCode - キー割り当てを VS Code のプリセットに置き換える
 *
 * Visual Studio Code (Windows 版) の既定のキー割り当てのうち, 紅桜に同じ機能または
 * 近い機能があるものを割り当てる. それ以外のキーは, 一部を除いて未割り当てにする.
 * Ctrl+K にはカスタムメニュー 7 を割り当てる. メニューの内容は, 設定の初期値として
 * CShareData::InitPopupMenu() で設定しているため, ここでは変更しない
 */
void CKeyBind::SetDefaultKeyBindToVsCode(
	struct CommonSetting_KeyBind* pKeyBind	//!< [out] キー割り当ての設定
)
{
	SetDefaultKeyBind(pKeyBind, &VsCodeDefaultKeyBindTable[0]);
}


void CKeyBind::SetDefaultKeyBind(struct CommonSetting_KeyBind* pKeyBind, const WORD (*pFunctionCodes)[8])
{
	for( int i = 0; i < _countof( DefaultKeyTable ); i++ ){
		KeyData& rKeyData = pKeyBind->m_pKeyNameArr[i];
		rKeyData.m_nKeyCode = DefaultKeyTable[i].keyCode;
		wcscpy( rKeyData.m_szKeyName, DefaultKeyTable[i].pName );
		for( int j = 0; j < _countof( rKeyData.m_nFuncCodeArr ); j++ ){
			rKeyData.m_nFuncCodeArr[j] = static_cast<EFunctionCode>( pFunctionCodes[i][j] );
		}
	}
	pKeyBind->m_nKeyNameArrNum = _countof( DefaultKeyTable );
}

