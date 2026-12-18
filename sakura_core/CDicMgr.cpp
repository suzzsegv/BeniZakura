/*!	@file
	@brief CDicMgrクラス

	@author Norio Nakatani
	@date	1998/11/05 作成
*/
/*
	Copyright (C) 1998-2001, Norio Nakatani
	Copyright (C) 2002, aroka, Moca
	Copyright (C) 2003, Moca
	Copyright (C) 2006, fon
	Copyright (C) 2007, ryoji

	This source code is designed for sakura editor.
	Please contact the copyright holder to use this code for other purpose.
*/

#include "StdAfx.h"
#include <stdio.h>
#include "CDicMgr.h"
#include "mem/CMemory.h" // 2002/2/10 aroka ヘッダ整理
#include "debug/CRunningTimer.h"
#include "io/CTextStream.h"
using namespace std;

CDicMgr::CDicMgr()
{
	return;
}




CDicMgr::~CDicMgr()
{
	return;
}




/*
||  入力補完キーワードの検索
||
||  ・指定された候補の最大数を超えると処理を中断する
||  ・見つかった数を返す
||
*/
int CDicMgr::HokanSearch(
	const wchar_t*	pszKey,
	bool			bHokanLoHiCase,	//!< 英大文字小文字を同一視する
	vector_ex<std::wstring>&		vKouho,	//!< [out] 候補リスト
	int				nMaxKouho,		//!< Max候補数(0==無制限)
	const WCHAR*	pszKeyWordFile
)
{
	int		nKeyLen;
	int		nKouhoNum;
	int		nRet;
	if( pszKeyWordFile[0] == L'\0' ){
		return 0;
	}

	CTextInputStream_AbsIni in(pszKeyWordFile);
	if(!in){
		return 0;
	}
	nKouhoNum = 0;
	nKeyLen = wcslen( pszKey );
	wstring szLine;
	while( in ){
		szLine = in.ReadLineW();
		if( nKeyLen > (int)szLine.length() ){
			continue;
		}

		//コメント無視
		if( szLine[0] == L';' )continue;

		//空行無視
		if( szLine.length() == 0 )continue;

		if( bHokanLoHiCase ){	/* 英大文字小文字を同一視する */
			nRet = auto_memicmp( pszKey, szLine.c_str(), nKeyLen );
		}else{
			nRet = auto_memcmp( pszKey, szLine.c_str(), nKeyLen );
		}
		if( 0 == nRet ){
			vKouho.push_back( szLine );
			if( 0 != nMaxKouho && nMaxKouho <= (int)vKouho.size() ){
				break;
			}
		}
	}
	in.Close();
	return (int)vKouho.size();
}



