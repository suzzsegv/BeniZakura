#include "StdAfx.h"
#include "CGrepAgent.h"
#include "CSearchAgent.h"
#include "dlg/CDlgCancel.h"
#include "_main/CAppMode.h"
#include "COpeBlk.h"
#include "window/CEditWnd.h"
#include "charset/CCodeMediator.h"
#include "charset/CCodeBase.h"
#include "io/CFileLoad.h"
#include "util/window.h"
#include "env/DLLSHAREDATA.h"
#include "env/CAppNodeManager.h"
#include "util/module.h"
#include "util/other_util.h"
#include "util/CVcsIgnore.h"
#include "debug/CRunningTimer.h"
#include "sakura_rc.h"
#include <algorithm>


/*!
 * FormatVcsIgnoreWarning - VCS の除外指定の警告を、Grep 結果に出力する形式の文字列にする
 *
 * ファイルのパスは、検索フォルダの中にあれば検索フォルダからの相対パス、そうでなければフルパスで表示する。
 *
 *	@return "<種類> の警告: <パス>(<行番号>): <内容>" の形式の文字列 (行番号が 0 の場合は "(<行番号>)" を省く)
 */
static std::wstring FormatVcsIgnoreWarning(
	const SVcsIgnoreWarning&	warning,		//!< [in] 警告
	const std::wstring&			strSearchDir	//!< [in] 検索フォルダのフルパス (末尾に '\\' あり)
)
{
	std::wstring strPath = warning.strFilePath;
	if( strSearchDir.size() < strPath.size()
	 && _wcsnicmp( strPath.c_str(), strSearchDir.c_str(), strSearchDir.size() ) == 0 ){
		strPath = strPath.substr( strSearchDir.size() );
	}
	std::wstring strResult = warning.strSource + L" の警告: " + strPath;
	if( 0 < warning.nLine ){
		WCHAR szLine[32];
		auto_sprintf( szLine, L"(%d)", warning.nLine );
		strResult += szLine;
	}
	strResult += L": " + warning.strMessage;
	return strResult;
}

/*!
 * FormatVcsIgnoredDir - VCS の除外指定で除外したフォルダを、Grep 結果に出力する形式の 1 行にする
 *
 * Grep は、除外指定で除外したフォルダの中を検索しない。検索中に除外に気付けるように、
 * 除外が分かった時点でこの行を Grep 結果に出力する。
 *
 *	@return "除外フォルダ: <フルパス> (<除外指定の種類>)" の形式の文字列 (末尾に改行あり)
 */
static std::wstring FormatVcsIgnoredDir(
	const std::wstring&	strDirPath,		//!< [in] 除外したフォルダのフルパス (末尾に '\\' あり)
	const wchar_t*		pszSourceName	//!< [in] 除外した除外指定の種類 (例: ".gitignore")
)
{
	return L"除外フォルダ: " + strDirPath + L" (" + pszSourceName + L")\r\n";
}

/*!
 * IsBackgroundTab - タブまとめ表示で、指定した編集ウィンドウが裏のタブかを返す
 *
 * タブまとめ表示で、指定した編集ウィンドウが、編集ウィンドウの一覧のグループの先頭 (表示中のタブ) ではない場合に、裏のタブと判定する。
 * タブまとめ表示ではない場合と、編集ウィンドウが一覧にない場合は、裏のタブではないと判定する。
 *
 *	@return	true: 裏のタブ / false: 表示中のタブ、またはタブまとめ表示ではない
 */
static bool IsBackgroundTab(
	HWND	hwnd	//!< [in] 調べる編集ウィンドウ
)
{
	const DLLSHAREDATA& shareData = GetDllShareData();
	if( !shareData.m_Common.m_sTabBar.m_bDispTabWnd || shareData.m_Common.m_sTabBar.m_bDispTabWndMultiWin ){
		return false;
	}
	const EditNode* pEditNode = CAppNodeManager::getInstance()->GetEditNode( hwnd );
	if( NULL == pEditNode ){
		return false;
	}
	return !pEditNode->IsTopInGroup();
}


CGrepAgent::CGrepAgent()
: m_bGrepMode( false )			/* Grepモードか */
, m_bGrepRunning( false )		/* Grep処理中 */
{
}

ECallbackResult CGrepAgent::OnBeforeClose()
{
	//GREP処理中は終了できない
	if( m_bGrepRunning ){
		// アクティブにする
		ActivateFrameWindow( CEditWnd::getInstance()->GetHwnd() );	//@@@ 2003.06.25 MIK
		TopInfoMessage(
			CEditWnd::getInstance()->GetHwnd(),
			L"Grepの処理中です。\n"
		);
		return CALLBACK_INTERRUPT;
	}
	return CALLBACK_CONTINUE;
}

void CGrepAgent::OnAfterSave(const SSaveInfo& sSaveInfo)
{
	// 名前を付けて保存から再ロードが除去された分の不足処理を追加（ANSI版との差異）	// 2009.08.12 ryoji
	m_bGrepMode = false;	// grepウィンドウは通常ウィンドウ化
	wcscpy( CAppMode::getInstance()->m_szGrepKey, L"" );
}

void CGrepAgent::CreateFolders( const WCHAR* pszPath, std::vector<std::wstring>& vPaths )
{
	const int nPathLen = auto_strlen( pszPath );
	auto_array_ptr<WCHAR> szPath(new WCHAR[nPathLen + 1]);
	auto_array_ptr<WCHAR> szTmp(new WCHAR[nPathLen + 1]);
	auto_strcpy( &szPath[0], pszPath );
	WCHAR* token;
	int nPathPos = 0;
	while( NULL != (token = my_strtok<WCHAR>( &szPath[0], nPathLen, &nPathPos, L";")) ){
		auto_strcpy( &szTmp[0], token );
		WCHAR* p;
		WCHAR* q;
		p = q = &szTmp[0];
		while( *p ){
			if( *p != L'"' ){
				if( p != q ){
					*q = *p;
				}
				q++;
			}
			p++;
		}
		*q = L'\0';
		// 2011.12.25 仕様変更。最後の\\は取り除く
		int	nFolderLen = q - &szTmp[0];
		if( 0 < nFolderLen ){
			int nCharChars = &szTmp[nFolderLen] - CNativeW::GetCharPrev( &szTmp[0], nFolderLen, &szTmp[nFolderLen] );
			if( 1 == nCharChars && (L'\\' == szTmp[nFolderLen - 1] || L'/' == szTmp[nFolderLen - 1]) ){
				szTmp[nFolderLen - 1] = L'\0';
			}
		}
		vPaths.push_back( &szTmp[0] );
	}
}


/*! Grep実行

  @param[in] pcmGrepKey 検索パターン
  @param[in] pcmGrepFile 検索対象ファイルパターン(!で除外指定))
  @param[in] pcmGrepFolder 検索対象フォルダ

  @date 2008.12.07 nasukoji	ファイル名パターンのバッファオーバラン対策
  @date 2008.12.13 genta 検索パターンのバッファオーバラン対策
  @date 2012.10.13 novice 検索オプションをクラスごと代入
*/
DWORD CGrepAgent::DoGrep(
	CEditView*				pcViewDst,
	const CNativeW*			pcmGrepKey,
	const CNativeW*			pcmGrepFile,
	const CNativeW*			pcmGrepFolder,
	BOOL					bGrepSubFolder,
	BOOL					bGrepUseGitIgnore,	// .gitignore の除外指定に従う
	BOOL					bGrepUseHgIgnore,	// .hgignore の除外指定に従う
	const SSearchOption&	sSearchOption,
	ECodeType				nGrepCharSet,	// 2002/09/21 Moca 文字コードセット選択
	BOOL					bGrepOutputLine,
	int						nGrepOutputStyle
)
{
#ifdef _DEBUG
	CRunningTimer cRunningTimer( "CEditView::DoGrep" );
#endif

	// 再入不可
	if( this->m_bGrepRunning ){
		assert_warning( false == this->m_bGrepRunning );
		return 0xffffffff;
	}

	// 検索フォルダが長すぎる場合は実行しない
	// (szPath[_MAX_PATH] へのコピーと '\\' の付加でバッファオーバーフローしないように。
	//  切り詰めると別のフォルダを検索してしまう恐れがあるため、エラーとする)
	if( pcmGrepFolder->GetStringLength() + 2 > _MAX_PATH ){
		ErrorMessage( pcViewDst->GetHwnd(), L"検索するフォルダのパスが長すぎます。\n(%d 文字以内にしてください)", _MAX_PATH - 2 );
		return 0xffffffff;
	}

	this->m_bGrepRunning = true;

	int			nHitCount = 0;
	CDlgCancel	cDlgCancel;
	HWND		hwndCancel;
	//	Jun. 27, 2001 genta	正規表現ライブラリの差し替え
	CBregexp	cRegexp;
	CNativeW	cmemMessage;
	int			nWork;

	/*
	|| バッファサイズの調整
	*/
	cmemMessage.AllocStringBuffer( 4000 );

	pcViewDst->m_bDoing_UndoRedo		= true;


	/* アンドゥバッファの処理 */
	if( NULL != pcViewDst->GetDocument()->m_cDocEditor.m_pcOpeBlk ){	/* 操作ブロック */
//@@@2002.2.2 YAZAKI NULLじゃないと進まないので、とりあえずコメント。＆NULLのときは、new COpeBlkする。
//		while( NULL != m_pcOpeBlk ){}
//		delete m_pcOpeBlk;
//		m_pcOpeBlk = NULL;
	}
	else {
		pcViewDst->GetDocument()->m_cDocEditor.m_pcOpeBlk = new COpeBlk;
	}
	pcViewDst->GetDocument()->m_cDocEditor.m_pcOpeBlk->AddRef();

	pcViewDst->m_bCurSrchKeyMark = true;								/* 検索文字列のマーク */
	pcViewDst->m_strCurSearchKey = pcmGrepKey->GetStringPtr();				/* 検索文字列 */
	pcViewDst->m_sCurSearchOption = sSearchOption;						// 検索オプション
	pcViewDst->m_nCurSearchKeySequence = GetDllShareData().m_Common.m_sSearch.m_nSearchKeySequence;

	/* 正規表現 */

	//	From Here Jun. 27 genta
	/*
		Grepを行うに当たって検索・画面色分け用正規表現バッファも
		初期化する．これはGrep検索結果の色分けを行うため．

		Note: ここで強調するのは最後の検索文字列であって
		Grep対象パターンではないことに注意
	*/
	if( pcViewDst->m_sCurSearchOption.bRegularExp ){
		//	Jun. 27, 2001 genta	正規表現ライブラリの差し替え
		if( !InitRegexp( pcViewDst->GetHwnd(), pcViewDst->m_CurRegexp, true ) ){
			this->m_bGrepRunning = false;
			pcViewDst->m_bDoing_UndoRedo = false;
			pcViewDst->SetUndoBuffer();
			return 0;
		}

		/* 検索パターンのコンパイル */
		int nFlag = 0x00;
		nFlag |= pcViewDst->m_sCurSearchOption.bLoHiCase ? 0x01 : 0x00;
		pcViewDst->m_CurRegexp.Compile( pcViewDst->m_strCurSearchKey.c_str(), nFlag );
	}
	//	To Here Jun. 27 genta

//まだ m_bCurSrchWordOnly = GetDllShareData().m_Common.m_bWordOnly;	/* 検索／置換  1==単語のみ検索 */

//	cDlgCancel.Create( G_AppInstance(), m_hwndParent );
//	hwndCancel = cDlgCancel.Open( MAKEINTRESOURCE(IDD_GREPRUNNING) );
	hwndCancel = cDlgCancel.DoModeless( G_AppInstance(), pcViewDst->m_hwndParent, IDD_GREPRUNNING );

	::SetDlgItemInt( hwndCancel, IDC_STATIC_HITCOUNT, 0, FALSE );
	::DlgItem_SetText( hwndCancel, IDC_STATIC_CURFILE, L" " );	// 2002/09/09 Moca add
	::CheckDlgButton( hwndCancel, IDC_CHECK_REALTIMEVIEW, GetDllShareData().m_Common.m_sSearch.m_bGrepRealTimeView );	// 2003.06.23 Moca

	//	2008.12.13 genta パターンが長すぎる場合は登録しない
	//	(正規表現が途中で途切れると困るので)
	//	2011.12.10 Moca 表示の際に...に切り捨てられるので登録するように
	wcsncpy_s( CAppMode::getInstance()->m_szGrepKey, _countof(CAppMode::getInstance()->m_szGrepKey), pcmGrepKey->GetStringPtr(), _TRUNCATE );
	this->m_bGrepMode = true;

	//	2007.07.22 genta
	//	バージョン番号取得のため，処理を前の方へ移動した
	if( sSearchOption.bRegularExp ){
		if( !InitRegexp( pcViewDst->GetHwnd(), cRegexp, true ) ){
			this->m_bGrepRunning = false;
			pcViewDst->m_bDoing_UndoRedo = false;
			pcViewDst->SetUndoBuffer();
			return 0;
		}
		/* 検索パターンのコンパイル */
		int nFlag = 0x00;
		nFlag |= sSearchOption.bLoHiCase ? 0x01 : 0x00;
		if( !cRegexp.Compile( pcmGrepKey->GetStringPtr(), nFlag ) ){
			this->m_bGrepRunning = false;
			pcViewDst->m_bDoing_UndoRedo = false;
			pcViewDst->SetUndoBuffer();
			return 0;
		}
	}

//2002.02.08 Grepアイコンも大きいアイコンと小さいアイコンを別々にする。
	HICON	hIconBig, hIconSmall;
	//	Dec, 2, 2002 genta アイコン読み込み方法変更
	hIconBig   = GetAppIcon( G_AppInstance(), ICON_DEFAULT_GREP, FN_GREP_ICON, false );
	hIconSmall = GetAppIcon( G_AppInstance(), ICON_DEFAULT_GREP, FN_GREP_ICON, true );

	//	Sep. 10, 2002 genta
	//	CEditWndに新設した関数を使うように
	CEditWnd*	pCEditWnd = CEditWnd::getInstance();	//	Sep. 10, 2002 genta
	pCEditWnd->SetWindowIcon( hIconSmall, ICON_SMALL );
	pCEditWnd->SetWindowIcon( hIconBig, ICON_BIG );

	WCHAR szPath[_MAX_PATH];
	wcscpy_s( szPath, _countof(szPath), pcmGrepFolder->GetStringPtr() );

	/* フォルダの最後が「半角かつ'\\'」でない場合は、付加する */
	AddLastYenFromDirectoryPath( szPath, _countof(szPath) );

	/*
		VCS の除外指定 (.gitignore / .hgignore)
		VCS ごとに、検索フォルダからさかのぼってリポジトリのルートを探し、ルートから検索フォルダまでの
		除外指定を適用する。ルートが見つからない (検索フォルダがリポジトリの外) 場合は、サブフォルダの
		リポジトリに入ってから適用する。どれか 1 つの VCS で除外されれば除外する。
		途中のフォルダ (検索フォルダを含む) が除外されている場合は、中をすべて除外する (検索しない)。
		UNC パスの場合は、ネットワークへのアクセスを避けるためルートを探さない (適用しない)。
	*/
	CVcsIgnore		cVcsIgnore;
	std::wstring	strSearchDirFull = szPath;	// 検索フォルダのフルパス (末尾に '\\' あり。警告の表示用)
	const wchar_t*	pszGitIgnoreNote = NULL;	// .gitignore の適用状況 (NULL: 適用)
	const wchar_t*	pszHgIgnoreNote = NULL;		// .hgignore の適用状況 (NULL: 適用)
	bool			bSearchFolderVcsIgnored = false;	// 検索フォルダが除外されている (検索しない)
	{
		WCHAR szFullPath[_MAX_PATH];
		const DWORD nFullPathLen = ::GetFullPathName( szPath, _countof(szFullPath), szFullPath, NULL );
		const bool bFullPathValid = ( 0 < nFullPathLen && nFullPathLen < _countof(szFullPath) );
		const bool bUncPath = IsUncPath( szPath );
		if( bFullPathValid ){
			strSearchDirFull = szFullPath;
		}

		for( int nVcs = 0; nVcs < 2; ++nVcs ){
			const bool bGit = ( nVcs == 0 );
			if( !( bGit ? bGrepUseGitIgnore : bGrepUseHgIgnore ) ){
				continue;
			}
			const wchar_t*& pszNote = bGit ? pszGitIgnoreNote : pszHgIgnoreNote;
			if( bUncPath ){
				pszNote = L"UNC パスのため適用しない";
				continue;
			}
			std::unique_ptr<CVcsIgnoreScope> pcScope;
			if( bGit ){
				pcScope.reset( new CGitIgnoreScope() );
			}else{
				pcScope.reset( new CHgIgnoreScope() );
			}
			WCHAR szRootDir[_MAX_PATH];
			const bool bRootFound = bFullPathValid
				&& ( bGit ? GetGitRepositoryRootDir( szRootDir, _countof(szRootDir), szFullPath )
				          : GetHgRepositoryRootDir( szRootDir, _countof(szRootDir), szFullPath ) );
			if( !bRootFound ){
				pszNote = bGit ? L"検索フォルダは Git リポジトリ外のため、サブフォルダのリポジトリにのみ適用"
				               : L"検索フォルダは Mercurial リポジトリ外のため、サブフォルダのリポジトリにのみ適用";
				pcScope->StartOutsideRepository();
			}else if( !pcScope->Start( szRootDir, szFullPath ) ){
				pszNote = L"検索フォルダが除外されているため検索しない";
				bSearchFolderVcsIgnored = true;
			}
			cVcsIgnore.AddScope( std::move( pcScope ) );
		}
	}
	// 検索開始時に判定できる警告 (検索フォルダのリポジトリの .hgignore など)
	std::vector<std::wstring>	vecOutputWarnings;		// 出力済みの警告 (同じ警告は 1 回だけ出力する)
	std::vector<std::wstring>	vecStartWarnings;		// 検索条件に出力する警告
	{
		std::vector<SVcsIgnoreWarning> warnings;
		cVcsIgnore.TakeWarnings( &warnings );
		for( size_t i = 0; i < warnings.size(); ++i ){
			const std::wstring strWarning = FormatVcsIgnoreWarning( warnings[i], strSearchDirFull );
			if( std::find( vecOutputWarnings.begin(), vecOutputWarnings.end(), strWarning ) == vecOutputWarnings.end() ){
				vecOutputWarnings.push_back( strWarning );
				vecStartWarnings.push_back( strWarning );
			}
		}
	}

	nWork = pcmGrepFile->GetStringLength(); // 2003.06.10 Moca あらかじめ長さを計算しておく

	/* 最後にテキストを追加 */
	CNativeW	cmemWork;
	cmemMessage.AppendString( L"\r\n□検索条件  " );
	if( 0 < nWork ){
		CNativeW cmemWork2;
		cmemWork2.SetNativeData( *pcmGrepKey );
		if( pcViewDst->m_pcEditDoc->m_cDocType.GetDocumentAttribute().m_nStringType == 0 ){	/* 文字列区切り記号エスケープ方法  0=[\"][\'] 1=[""][''] */
			cmemWork2.Replace( L"\\", L"\\\\" );
			cmemWork2.Replace( L"\'", L"\\\'" );
			cmemWork2.Replace( L"\"", L"\\\"" );
		}else{
			cmemWork2.Replace( L"\'", L"\'\'" );
			cmemWork2.Replace( L"\"", L"\"\"" );
		}
		cmemWork.AppendString( L"\"" );
		cmemWork.AppendNativeData( cmemWork2 );
		cmemWork.AppendString( L"\"\r\n" );
	}else{
		cmemWork.AppendString( L"「ファイル検索」\r\n" );
	}
	cmemMessage += cmemWork;



	cmemMessage.AppendString( L"検索対象   " );
	if( pcViewDst->m_pcEditDoc->m_cDocType.GetDocumentAttribute().m_nStringType == 0 ){	/* 文字列区切り記号エスケープ方法  0=[\"][\'] 1=[""][''] */
	}else{
	}
	cmemWork.SetString( pcmGrepFile->GetStringPtr() );
	cmemMessage += cmemWork;




	cmemMessage.AppendString( L"\r\n" );
	cmemMessage.AppendString( L"フォルダ   " );
	cmemWork.SetString( szPath );
	if( pcViewDst->m_pcEditDoc->m_cDocType.GetDocumentAttribute().m_nStringType == 0 ){	/* 文字列区切り記号エスケープ方法  0=[\"][\'] 1=[""][''] */
	}else{
	}
	cmemMessage += cmemWork;
	cmemMessage.AppendString( L"\r\n" );

	const wchar_t*	pszWork;
	if( bGrepSubFolder ){
		pszWork = L"    (サブフォルダも検索)\r\n";
	}else{
		pszWork = L"    (サブフォルダを検索しない)\r\n";
	}
	cmemMessage.AppendString( pszWork );

	// VCS の除外指定の適用状況と、検索開始時に判定できる警告
	for( int nVcs = 0; nVcs < 2; ++nVcs ){
		const bool bGit = ( nVcs == 0 );
		if( !( bGit ? bGrepUseGitIgnore : bGrepUseHgIgnore ) ){
			continue;
		}
		const wchar_t* pszNote = bGit ? pszGitIgnoreNote : pszHgIgnoreNote;
		cmemMessage.AppendString( bGit ? L"    (.gitignore の除外指定に従う" : L"    (.hgignore の除外指定に従う" );
		if( pszNote != NULL ){
			cmemMessage.AppendString( L": " );
			cmemMessage.AppendString( pszNote );
		}
		cmemMessage.AppendString( L")\r\n" );
	}
	for( size_t i = 0; i < vecStartWarnings.size(); ++i ){
		cmemMessage.AppendString( L"    (" );
		cmemMessage.AppendString( vecStartWarnings[i].c_str() );
		cmemMessage.AppendString( L")\r\n" );
	}

	if( 0 < nWork ){ // 2003.06.10 Moca ファイル検索の場合は表示しない // 2004.09.26 条件誤り修正
		if( sSearchOption.bWordOnly ){
		/* 単語単位で探す */
			cmemMessage.AppendString( L"    (単語単位で探す)\r\n" );
		}

		if( sSearchOption.bLoHiCase ){
			pszWork = L"    (英大文字小文字を区別する)\r\n";
		}else{
			pszWork = L"    (英大文字小文字を区別しない)\r\n";
		}
		cmemMessage.AppendString( pszWork );

		if( sSearchOption.bRegularExp ){
			//	2007.07.22 genta : 正規表現ライブラリのバージョンも出力する
			cmemMessage.AppendString( L"    (正規表現:" );
			cmemMessage.AppendString( cRegexp.GetVersionW() );
			cmemMessage.AppendString( L")\r\n" );
		}
	}

	if( CODE_AUTODETECT == nGrepCharSet ){
		cmemMessage.AppendString( L"    (文字コードセットの自動判別)\r\n" );
	}else if(IsValidCodeType(nGrepCharSet)){
		cmemMessage.AppendString( L"    (文字コードセット：" );
		cmemMessage.AppendString( CCodeTypeName(nGrepCharSet).Normal() );
		cmemMessage.AppendString( L")\r\n" );
	}

	if( 0 < nWork ){ // 2003.06.10 Moca ファイル検索の場合は表示しない // 2004.09.26 条件誤り修正
		if( bGrepOutputLine ){
		/* 該当行 */
			pszWork = L"    (一致した行を出力)\r\n";
		}else{
			pszWork = L"    (一致した箇所のみ出力)\r\n";
		}
		cmemMessage.AppendString( pszWork );
	}


	cmemMessage.AppendString( L"\r\n\r\n" );
	pszWork = cmemMessage.GetStringPtr( &nWork );
//@@@ 2002.01.03 YAZAKI Grep直後はカーソルをGrep直前の位置に動かす
	CLayoutInt tmp_PosY_Layout = pcViewDst->m_pcEditDoc->m_cLayoutMgr.GetLineCount();
	if( 0 < nWork ){
		pcViewDst->GetCommander().Command_ADDTAIL( pszWork, nWork );
	}
	cmemMessage.Clear(); // もういらない
	pszWork = NULL;
	
	//	2007.07.22 genta バージョンを取得するために，
	//	正規表現の初期化を上へ移動


	/* 表示処理ON/OFF */
	// 2003.06.23 Moca 共通設定で変更できるように
	// 2008.06.08 ryoji 全ビューの表示ON/OFFを同期させる
//	SetDrawSwitch(false);
	if( !CEditWnd::getInstance()->UpdateTextWrap() )	// 折り返し方法関連の更新
		CEditWnd::getInstance()->RedrawAllViews( pcViewDst );	//	他のペインの表示を更新
	pcViewDst->SetDrawSwitch(0 != GetDllShareData().m_Common.m_sSearch.m_bGrepRealTimeView);


	int nGrepTreeResult = 0;
	if( !bSearchFolderVcsIgnored ){
		nGrepTreeResult = DoGrepTree(
			pcViewDst,
			&cDlgCancel,
			hwndCancel,
			pcmGrepKey->GetStringPtr(),
			pcmGrepFile->GetStringPtr(),
			szPath,
			bGrepSubFolder,
			sSearchOption,
			nGrepCharSet,
			bGrepOutputLine,
			nGrepOutputStyle,
			&cRegexp,
			cVcsIgnore.IsEmpty() ? NULL : &cVcsIgnore,
			0,
			&nHitCount
		);
	}
	if( -1 == nGrepTreeResult ){
		const wchar_t* p = L"中断しました。\r\n";
		pcViewDst->GetCommander().Command_ADDTAIL( p, -1 );
	}
	// 検索を開始してからでないと判定できない警告 (入れ子のリポジトリの .hgignore など) を、結果の末尾に出力する
	{
		std::vector<SVcsIgnoreWarning> warnings;
		cVcsIgnore.TakeWarnings( &warnings );
		for( size_t i = 0; i < warnings.size(); ++i ){
			const std::wstring strWarning = FormatVcsIgnoreWarning( warnings[i], strSearchDirFull );
			if( std::find( vecOutputWarnings.begin(), vecOutputWarnings.end(), strWarning ) == vecOutputWarnings.end() ){
				vecOutputWarnings.push_back( strWarning );
				pcViewDst->GetCommander().Command_ADDTAIL( ( strWarning + L"\r\n" ).c_str(), -1 );
			}
		}
	}
	{
		WCHAR szBuffer[128];
		auto_sprintf( szBuffer, L"%d 個が検索されました。\r\n", nHitCount );
		pcViewDst->GetCommander().Command_ADDTAIL( szBuffer, -1 );
#ifdef _DEBUG
		auto_sprintf( szBuffer, L"処理時間: %dミリ秒\r\n", cRunningTimer.Read() );
		pcViewDst->GetCommander().Command_ADDTAIL( szBuffer, -1 );
#endif
	}
	pcViewDst->GetCaret().MoveCursor( CLayoutPoint(CLayoutInt(0), tmp_PosY_Layout), true );	//	カーソルをGrep直前の位置に戻す。

	cDlgCancel.CloseDialog( 0 );

	/* アクティブにする */
	// Grep の実行中に、利用者が同じグループのほかのタブに切り替えた場合は、前面にしない (表示中のタブを Grep の結果に戻さないため)
	// タブのクリックはこのプロセスが処理するため、このプロセスは前面になれることがあり、ActivateFrameWindow() の判定では防げない
	if( !IsBackgroundTab( CEditWnd::getInstance()->GetHwnd() ) ){
		ActivateFrameWindow( CEditWnd::getInstance()->GetHwnd() );
	}


	/* アンドゥバッファの処理 */
	pcViewDst->SetUndoBuffer();

	//	Apr. 13, 2001 genta
	//	Grep実行後はファイルを変更無しの状態にする．
	pcViewDst->m_pcEditDoc->m_cDocEditor.SetModified(false,false);

	this->m_bGrepRunning = false;
	pcViewDst->m_bDoing_UndoRedo = false;

	/* 表示処理ON/OFF */
	pCEditWnd->SetDrawSwitchOfAllViews( true );

	/* 再描画 */
	if( !pCEditWnd->UpdateTextWrap() )	// 折り返し方法関連の更新	// 2008.06.10 ryoji
		pCEditWnd->RedrawAllViews( NULL );

	// 現行フォルダを検索したフォルダに変更
	::SetCurrentDirectory( pcmGrepFolder->GetStringPtr() );

	return nHitCount;
}



/*
 * SORTED_LIST_BSEARCH
 *   リストの探索にbsearchを使います。
 *   指定しない場合は、線形探索になります。
 * SORTED_LIST
 *   リストをqsortします。
 *
 * メモ：
 *   線形探索でもqsortを使い、文字列比較の大小関係が逆転したところで探索を
 *   打ち切れば少しは速いかもしれません。
 */
//#define SORTED_LIST
//#define SORTED_LIST_BSEARCH

#ifdef SORTED_LIST_BSEARCH
#define SORTED_LIST
#endif

#ifdef SORTED_LIST
typedef int (* COMP)(const void *, const void *);

/*!
	qsort用比較関数
	引数a,bは文字列へのポインタのポインタであることに注意。
	
	@param a [in] 比較文字列へのポインタのポインタ(list)
	@param b [in] 比較文字列へのポインタのポインタ(list)
	@return 比較結果
*/
int grep_compare_pp(const void* a, const void* b)
{
	return wcscmp( *((const WCHAR**)a), *((const WCHAR**)b) );
}

/*!
	bsearch用比較関数
	引数bは文字列へのポインタのポインタであることに注意。
	
	@param a [in] 比較文字列へのポインタ(key)
	@param b [in] 比較文字列へのポインタのポインタ(list)
	@return 比較結果
*/
int grep_compare_sp(const void* a, const void* b)
{
	return wcscmp( (const WCHAR*)a, *((const WCHAR**)b) );
}
#endif

/*! @brief Grep実行

	@date 2001.06.27 genta	正規表現ライブラリの差し替え
	@date 2003.06.23 Moca   サブフォルダ→ファイルだったのをファイル→サブフォルダの順に変更
	@date 2003.06.23 Moca   ファイル名から""を取り除くように
	@date 2003.03.27 みく   除外ファイル指定の導入と重複検索防止の追加．
		大部分が変更されたため，個別の変更点記入は無し．
*/
int CGrepAgent::DoGrepTree(
	CEditView*				pcViewDst,
	CDlgCancel*				pcDlgCancel,		//!< [in] Cancelダイアログへのポインタ
	HWND					hwndCancel,			//!< [in] Cancelダイアログのウィンドウハンドル
	const wchar_t*			pszKey,				//!< [in] 検索キー
	const WCHAR*			pszFile,			//!< [in] 検索対象ファイルパターン(!で除外指定)
	const WCHAR*			pszPath,			//!< [in] 検索対象パス
	BOOL					bGrepSubFolder,		//!< [in] TRUE: サブフォルダを再帰的に探索する / FALSE: しない
	const SSearchOption&	sSearchOption,		//!< [in] 検索オプション
	ECodeType				nGrepCharSet,		//!< [in] 文字コードセット (0:自動認識)～
	BOOL					bGrepOutputLine,	//!< [in] TRUE: ヒット行を出力 / FALSE: ヒット部分を出力
	int						nGrepOutputStyle,	//!< [in] 出力形式 1: Normal, 2: WZ風(ファイル単位)
	CBregexp*				pRegexp,			//!< [in] 正規表現コンパイルデータ。既にコンパイルされている必要がある
	CVcsIgnore*				pcVcsIgnore,		//!< [i/o] 適用中の VCS の除外指定 (pszPath のフォルダの状態。適用しない場合は NULL)
	int						nNest,				//!< [in] ネストレベル
	int*					pnHitCount			//!< [i/o] ヒット数の合計
)
{
	::DlgItem_SetText( hwndCancel, IDC_STATIC_CURPATH, pszPath );

	const WCHAR EXCEPT_CHAR = L'!';	//除外識別子
	const WCHAR* WILDCARD_DELIMITER = L" ;,";	//リストの区切り
	const WCHAR* WILDCARD_ANY = L"*.*";	//サブフォルダ探索用

	int		nWildCardLen;
	int		nPos;
	BOOL	result;
	int		i;
	WIN32_FIND_DATA w32fd;
	CNativeW		cmemMessage;
	int				nHitCountOld;
	int				nWork = 0;
	nHitCountOld = -100;

	//解放の対象
	HANDLE handle      = INVALID_HANDLE_VALUE;


	/*
	 * リストの初期化(文字列へのポインタをリスト管理する)
	 */
	int checked_list_size = 256;	//確保済みサイズ
	int checked_list_count = 0;	//登録個数
	WCHAR** checked_list = (WCHAR**)malloc( sizeof( WCHAR* ) * checked_list_size );
	if( ! checked_list ) return FALSE;	//メモリ確保失敗


	/*
	 * 除外ファイルを登録する。
	 */
	nPos = 0;
	WCHAR* pWildCard = _wcsdup( pszFile );	//ワイルドカードリスト作業用
	if( ! pWildCard ) goto error_return;	//メモリ確保失敗
	nWildCardLen = wcslen( pWildCard );
	WCHAR*	token;
	while( NULL != (token = my_strtok<WCHAR>( pWildCard, nWildCardLen, &nPos, WILDCARD_DELIMITER )) )	//トークン毎に繰り返す。
	{
		//除外ファイル指定でないか？
		if( EXCEPT_CHAR != token[0] ) continue;

		//ダブルコーテーションを除き、絶対パス名を作成する。
		WCHAR* p;
		WCHAR* q;
		p = q = ++token;
		while( *p )
		{
			if( *p != L'"' ) *q++ = *p;
			p++;
		}
		*q = L'\0';
		{
			std::wstring currentPath = pszPath;	//現在探索中のパス
			currentPath += token;
			//ファイルの羅列を開始する。
			handle = FindFirstFile( currentPath.c_str(), &w32fd );
		}
		result = (INVALID_HANDLE_VALUE != handle) ? TRUE : FALSE;
		while( result )
		{
			if( ! (w32fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) )	//フォルダでない場合
			{
				//チェック済みリストに登録する。
				if( checked_list_count >= checked_list_size )
				{
					checked_list_size += 256;
					WCHAR** p = (WCHAR**)realloc( checked_list, sizeof( WCHAR* ) * checked_list_size );
					if( ! p ) goto error_return;	//メモリ確保失敗
					checked_list = p;
				}
				checked_list[ checked_list_count ] = _wcsdup( w32fd.cFileName );
				checked_list_count++;
			}

			//次のファイルを羅列する。
			result = FindNextFile( handle, &w32fd );
		}
		//ハンドルを閉じる。
		if( INVALID_HANDLE_VALUE != handle )
		{
			FindClose( handle );
			handle = INVALID_HANDLE_VALUE;
		}
	}
	free( pWildCard );
	pWildCard = NULL;

	/*
	 * カレントフォルダのファイルを探索する。
	 */
	nPos = 0;
	pWildCard = _wcsdup( pszFile );
	if( ! pWildCard ) goto error_return;	//メモリ確保失敗
	nWildCardLen = wcslen( pWildCard );
	while( NULL != (token = my_strtok<WCHAR>( pWildCard, nWildCardLen, &nPos, WILDCARD_DELIMITER )) )	//トークン毎に繰り返す。
	{
		//除外ファイル指定か？
		if( EXCEPT_CHAR == token[0] ) continue;

		//ダブルコーテーションを除き、絶対パス名を作成する。
		WCHAR* p;
		WCHAR* q;
		p = q = token;
		while( *p )
		{
			if( *p != L'"' ) *q++ = *p;
			p++;
		}
		*q = L'\0';
		{
			std::wstring currentPath = pszPath;	//現在探索中のパス
			currentPath += token;
			//ファイルの羅列を開始する。
			handle = FindFirstFile( currentPath.c_str(), &w32fd );
		}
		result = (INVALID_HANDLE_VALUE != handle) ? TRUE : FALSE;
#ifdef SORTED_LIST
		//ソート
		qsort( checked_list, checked_list_count, sizeof( WCHAR* ), (COMP)grep_compare_pp_w );
#endif
		int current_checked_list_count = checked_list_count;	//前回までのリストの数
		while( result )
		{
			/* 処理中のユーザー操作を可能にする */
			if( !::BlockingHook( pcDlgCancel->GetHwnd() ) ){
				goto cancel_return;
			}
			/* 中断ボタン押下チェック */
			if( pcDlgCancel->IsCanceled() ){
				goto cancel_return;
			}

			/* 表示設定をチェック */
			CEditWnd::getInstance()->SetDrawSwitchOfAllViews(
				0 != ::IsDlgButtonChecked( pcDlgCancel->GetHwnd(), IDC_CHECK_REALTIMEVIEW )
			);

			if( ! (w32fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)	//フォルダでない場合
			 && ! ( pcVcsIgnore != NULL && pcVcsIgnore->IsIgnored( w32fd.cFileName, false ) ) )	// VCS の除外指定で除外されていない場合
			{
				/*
				 * リストにあるか調べる。
				 * 今回探索中のファイル同士が重複することはないので、
				 * 前回までのリスト(current_checked_list_count)から検索すればよい。
				 */
#ifdef SORTED_LIST_BSEARCH
				if( ! bsearch( w32fd.cFileName, checked_list, current_checked_list_count, sizeof( WCHAR* ), (COMP)grep_compare_sp ) )
#else
				bool found = false;
				WCHAR** ptr = checked_list;
				for( i = 0; i < current_checked_list_count; i++, ptr++ )
				{
#ifdef SORTED_LIST
					int n = wcscmp( *ptr, w32fd.cFileName );
					if( 0 == n )
					{
						found = true; 
						break;
					}
					else if( n > 0 )	//探索打ち切り
					{
						break;
					}
#else
					if( 0 == wcscmp( *ptr, w32fd.cFileName ) )
					{
						found = true; 
						break;
					}
#endif
				}
				if( ! found )
#endif
				{
					//チェック済みリストに登録する。
					if( checked_list_count >= checked_list_size )
					{
						checked_list_size += 256;
						WCHAR** p = (WCHAR**)realloc( checked_list, sizeof( WCHAR* ) * checked_list_size );
						if( ! p ) goto error_return;	//メモリ確保失敗
						checked_list = p;
					}
					checked_list[ checked_list_count ] = _wcsdup( w32fd.cFileName );
					checked_list_count++;


					//GREP実行！
					::DlgItem_SetText( hwndCancel, IDC_STATIC_CURFILE, w32fd.cFileName );

					WCHAR* currentFile = new WCHAR[ wcslen( pszPath ) + wcslen( w32fd.cFileName ) + 1 ];
					if( ! currentFile ) goto error_return;	//メモリ確保失敗
					wcscpy( currentFile, pszPath );
					wcscat( currentFile, w32fd.cFileName );

					int nRet = 0;
					if( IsBinaryFile( currentFile ) == true ){
						// バイナリファイルの場合には、ファイル内検索をスキップ
					}else{
						/* ファイル内の検索 */
						nRet = DoGrepFile(
							pcViewDst,
							pcDlgCancel,
							hwndCancel,
							pszKey,
							w32fd.cFileName,
							sSearchOption,
							nGrepCharSet,
							bGrepOutputLine,
							nGrepOutputStyle,
							pRegexp,
							pnHitCount,
							currentFile,
							cmemMessage
						);
					}
					delete [] currentFile;
					currentFile = NULL;

					// 2003.06.23 Moca リアルタイム表示のときは早めに表示
					if( pcViewDst->GetDrawSwitch() ){
						if( LTEXT('\0') != pszKey[0] ){
							// データ検索のときファイルの合計が最大10MBを超えたら表示
							nWork += ( w32fd.nFileSizeLow + 1023 ) / 1024;
						}
						if( *pnHitCount - nHitCountOld && 
							( *pnHitCount < 20 || 10000 < nWork ) ){
							nHitCountOld = -100; // 即表示
						}
					}
					if( *pnHitCount - nHitCountOld  >= 10 ){
						/* 結果出力 */
						if( 0 < cmemMessage.GetStringLength() ){
							pcViewDst->GetCommander().Command_ADDTAIL( cmemMessage.GetStringPtr(), cmemMessage.GetStringLength() );
							pcViewDst->GetCommander().Command_GOFILEEND( false );
							if( !CEditWnd::getInstance()->UpdateTextWrap() )	// 折り返し方法関連の更新	// 2008.06.10 ryoji
								CEditWnd::getInstance()->RedrawAllViews( pcViewDst );	//	他のペインの表示を更新
							cmemMessage.Clear();
						}
						nWork = 0;
						nHitCountOld = *pnHitCount;
					}
					if( -1 == nRet ){
						goto cancel_return;
					}
				}
			}

			//次のファイルを羅列する。
			result = FindNextFile( handle, &w32fd );
		}
		//ハンドルを閉じる。
		if( INVALID_HANDLE_VALUE != handle )
		{
			FindClose( handle );
			handle = INVALID_HANDLE_VALUE;
		}
	}
	free( pWildCard );
	pWildCard = NULL;

	for( i = 0; i < checked_list_count; i++ )
	{
		free( checked_list[ i ] );
	}
	free( checked_list );
	checked_list = NULL;
	checked_list_count = 0;
	checked_list_size = 0;

	// 2010.08.25 フォルダ移動前に残りを先に出力
	if( 0 < cmemMessage.GetStringLength() ){
		pcViewDst->GetCommander().Command_ADDTAIL( cmemMessage.GetStringPtr(), cmemMessage.GetStringLength() );
		pcViewDst->GetCommander().Command_GOFILEEND( false );
		if( !CEditWnd::getInstance()->UpdateTextWrap() )	// 折り返し方法関連の更新
			CEditWnd::getInstance()->RedrawAllViews( pcViewDst );	//	他のペインの表示を更新
		cmemMessage.Clear();
	}

	/*
	 * サブフォルダを検索する。
	 */
	if( bGrepSubFolder ){
		// 2010.08.01 キャンセルでのメモリーリーク修正
		{
			std::wstring subPath = pszPath;
			subPath += WILDCARD_ANY;
			handle = FindFirstFile( subPath.c_str(), &w32fd );
		}
		result = (INVALID_HANDLE_VALUE != handle) ? TRUE : FALSE;
		while( result )
		{
			//サブフォルダの探索を再帰呼び出し。
			/* 処理中のユーザー操作を可能にする */
			if( !::BlockingHook( pcDlgCancel->GetHwnd() ) ){
				goto cancel_return;
			}
			/* 中断ボタン押下チェック */
			if( pcDlgCancel->IsCanceled() ){
				goto cancel_return;
			}
			/* 表示設定をチェック */
			CEditWnd::getInstance()->SetDrawSwitchOfAllViews(
				0 != ::IsDlgButtonChecked( pcDlgCancel->GetHwnd(), IDC_CHECK_REALTIMEVIEW )
			);

			const bool bSubFolder =
				(w32fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)	//フォルダの場合
			 && 0 != wcscmp( w32fd.cFileName, L".bzr")
			 && 0 != wcscmp( w32fd.cFileName, L".git")
			 && 0 != wcscmp( w32fd.cFileName, L".hg")
			 && 0 != wcscmp( w32fd.cFileName, L".svn")
			 && 0 != wcscmp( w32fd.cFileName, L".")
			 && 0 != wcscmp( w32fd.cFileName, L"..");
			// VCS の除外指定で除外されている場合は、除外した除外指定の種類 (除外されていない場合は NULL)
			const wchar_t* pszIgnoringSource =
				( bSubFolder && pcVcsIgnore != NULL ) ? pcVcsIgnore->GetIgnoringSourceName( w32fd.cFileName, true ) : NULL;

			if( pszIgnoringSource != NULL ){
				// 除外したフォルダには入らず、除外したことを Grep 結果に出力する
				std::wstring strIgnoredDir = pszPath;
				strIgnoredDir += w32fd.cFileName;
				strIgnoredDir += L"\\";
				const std::wstring strLine = FormatVcsIgnoredDir( strIgnoredDir, pszIgnoringSource );
				pcViewDst->GetCommander().Command_ADDTAIL( strLine.c_str(), (int)strLine.length() );
				pcViewDst->GetCommander().Command_GOFILEEND( false );
				if( !CEditWnd::getInstance()->UpdateTextWrap() )	// 折り返し方法関連の更新
					CEditWnd::getInstance()->RedrawAllViews( pcViewDst );	//	他のペインの表示を更新
			}
			else if( bSubFolder )
			{
				//フォルダ名を作成する。
				// 2010.08.01 キャンセルでメモリーリークしてました
				std::wstring currentPath  = pszPath;
				currentPath += w32fd.cFileName;
				currentPath += L"\\";

				// VCS の除外指定: サブフォルダに入る (入れ子のリポジトリの切り替え、そのフォルダの除外指定の読み込み)
				if( pcVcsIgnore != NULL ){
					pcVcsIgnore->EnterDirectory( currentPath, w32fd.cFileName );
				}

				int nGrepTreeResult = DoGrepTree(
					pcViewDst,
					pcDlgCancel,
					hwndCancel,
					pszKey,
					pszFile,
					currentPath.c_str(),
					bGrepSubFolder,
					sSearchOption,
					nGrepCharSet,
					bGrepOutputLine,
					nGrepOutputStyle,
					pRegexp,
					pcVcsIgnore,
					nNest + 1,
					pnHitCount
				);
				if( pcVcsIgnore != NULL ){
					pcVcsIgnore->LeaveDirectory();
				}
				if( -1 == nGrepTreeResult ){
					goto cancel_return;
				}
				::DlgItem_SetText( hwndCancel, IDC_STATIC_CURPATH, pszPath );	//@@@ 2002.01.10 add サブフォルダから戻ってきたら...

			}

			//次のファイルを羅列する。
			result = FindNextFile( handle, &w32fd );
		}
		//ハンドルを閉じる。
		if( INVALID_HANDLE_VALUE != handle )
		{
			FindClose( handle );
			handle = INVALID_HANDLE_VALUE;
		}
	}

	::DlgItem_SetText( hwndCancel, IDC_STATIC_CURFILE, LTEXT(" ") );	// 2002/09/09 Moca add

	return 0;


cancel_return:;
error_return:;
	/*
	 * エラー時はすべての確保済みリソースを解放する。
	 */
	if( INVALID_HANDLE_VALUE != handle ) FindClose( handle );

	if( pWildCard ) free( pWildCard );

	if( checked_list )
	{
		for( i = 0; i < checked_list_count; i++ )
		{
			free( checked_list[ i ] );
		}
		free( checked_list );
	}

	/* 結果出力 */
	if( 0 < cmemMessage.GetStringLength() ){
		pcViewDst->GetCommander().Command_ADDTAIL( cmemMessage.GetStringPtr(), cmemMessage.GetStringLength() );
		pcViewDst->GetCommander().Command_GOFILEEND( false );
		if( !CEditWnd::getInstance()->UpdateTextWrap() )	// 折り返し方法関連の更新
			CEditWnd::getInstance()->RedrawAllViews( pcViewDst );	//	他のペインの表示を更新
		cmemMessage.Clear();
	}

	return -1;
}




/*!	@brief Grep結果を構築する

	@param pWork [out] Grep出力文字列．充分なメモリ領域を予め確保しておくこと．
		最長で 本文2000 byte＋ファイル名 _MAX_PATH byte＋行・桁位置表示の長さが必要．
		ファイル単位出力の場合は本文2500 byte + _MAX_PATH + 行・桁位置表示の長さが必要．
		

	pWorkは充分なメモリ領域を持っているコト
	@date 2002/08/29 Moca バイナリーデータに対応 pnWorkLen 追加
*/
void CGrepAgent::SetGrepResult(
	/* データ格納先 */
	wchar_t*	pWork,
	int*		pnWorkLen,			/*!< [out] Grep出力文字列の長さ */
	/* マッチしたファイルの情報 */
	const WCHAR*		pszFullPath,	/*!< [in] フルパス */
	const WCHAR*		pszCodeName,	/*!< [in] 文字コード情報．" [SJIS]"とか */
	/* マッチした行の情報 */
	int			nLine,				/*!< [in] マッチした行番号(1～) */
	int			nColumn,			/*!< [in] マッチした桁番号(1～) */
	const wchar_t*	pCompareData,	/*!< [in] 行の文字列 */
	int			nLineLen,			/*!< [in] 行の文字列の長さ */
	int			nEolCodeLen,		/*!< [in] EOLの長さ */
	/* マッチした文字列の情報 */
	const wchar_t*	pMatchData,		/*!< [in] マッチした文字列 */
	int			nMatchLen,			/*!< [in] マッチした文字列の長さ */
	/* オプション */
	BOOL		bGrepOutputLine,	/*!< [in] 0: 該当部分のみ, !0: 該当行 */
	int			nGrepOutputStyle	/*!< [in] 1: Normal, 2: WZ風(ファイル単位) */
)
{

	int nWorkLen = 0;
	const wchar_t * pDispData;
	int k;
	bool bEOL = true;
	int nMaxOutStr = 0;

	/* ノーマル */
	if( 1 == nGrepOutputStyle ){
		nWorkLen = ::auto_sprintf( pWork, L"%ts(%d,%d): ", pszFullPath, nLine, nColumn );
		nMaxOutStr = 2000; // 2003.06.10 Moca 最大長変更
	}
	/* WZ風 */
	else if( 2 == nGrepOutputStyle ){
		nWorkLen = ::auto_sprintf( pWork, L"・(%6d,%-5d): ", nLine, nColumn );
		nMaxOutStr = 2500; // 2003.06.10 Moca 最大長変更
	}

	/* 該当行 */
	if( bGrepOutputLine ){
		pDispData = pCompareData;
		k = nLineLen - nEolCodeLen;
		if( nMaxOutStr < k ){
			k = nMaxOutStr; // 2003.06.10 Moca 最大長変更
		}
	}
	/* 該当部分 */
	else{
		pDispData = pMatchData;
		k = nMatchLen;
		if( nMaxOutStr < k ){
			k = nMaxOutStr; // 2003.06.10 Moca 最大長変更
		}
		// 該当部分に改行を含む場合はその改行コードをそのまま利用する(次の行に空行を作らない)
		// 2003.06.10 Moca k==0のときにバッファアンダーランしないように
		if( 0 < k && (pMatchData[ k - 1 ] == L'\r' || pMatchData[ k - 1 ] == L'\n') ){
			bEOL = false;
		}
	}

	auto_memcpy( &pWork[nWorkLen], pDispData, k );
	nWorkLen += k;
	if( bEOL ){
		auto_memcpy( &pWork[nWorkLen], L"\r\n", 2 );
		nWorkLen = nWorkLen + 2;
	}
	*pnWorkLen = nWorkLen;
}

/*!
	Grep実行 (CFileLoadを使ったテスト版)

	@retval -1 GREPのキャンセル
	@retval それ以外 ヒット数(ファイル検索時はファイル数)

	@date 2001/06/27 genta	正規表現ライブラリの差し替え
	@date 2002/08/30 Moca CFileLoadを使ったテスト版
	@date 2004/03/28 genta 不要な引数nNest, bGrepSubFolder, pszPathを削除
*/
int CGrepAgent::DoGrepFile(
	CEditView*				pcViewDst,			//!< 
	CDlgCancel*				pcDlgCancel,		//!< [in] Cancelダイアログへのポインタ
	HWND					hwndCancel,			//!< [in] Cancelダイアログのウィンドウハンドル
	const wchar_t*			pszKey,				//!< [in] 検索パターン
	const WCHAR*			pszFile,			//!< [in] 処理対象ファイル名(表示用)
	const SSearchOption&	sSearchOption,		//!< [in] 検索オプション
	ECodeType				nGrepCharSet,		//!< [in] 文字コードセット (0:自動認識)～
	BOOL					bGrepOutputLine,	//!< [in] TRUE: ヒット行を出力 / FALSE: ヒット部分を出力
	int						nGrepOutputStyle,	//!< [in] 出力形式 1: Normal, 2: WZ風(ファイル単位)
	CBregexp*				pRegexp,			//!< [in] 正規表現コンパイルデータ。既にコンパイルされている必要がある
	int*					pnHitCount,			//!< [i/o] ヒット数の合計．元々の値に見つかった数を加算して返す．
	const WCHAR*			pszFullPath,		//!< [in] 処理対象ファイルパス
	CNativeW&				cmemMessage			//!< 
)
{
	int		nHitCount;
//	char	szLine[16000];
	wchar_t	szWork[3000]; // ここは SetGrepResult() が返す文字列を格納できるサイズが必要
	wchar_t	szWork0[_MAX_PATH + 100];
	int		nLine;
	int		nWorkLen;
	const wchar_t*	pszRes; // 2002/08/29 const付加
	ECodeType	nCharCode;
	const wchar_t*	pCompareData; // 2002/08/29 const付加
	int		nColumn;
	BOOL	bOutFileName;
	bOutFileName = FALSE;
	CEol	cEol;
	int		nEolCodeLen;
	CFileLoad	cfl( CDocTypeManager().GetDocumentTypeOfPath( pszFile ).GetTypeConfig()->m_encoding );	// 2012/12/18 Uchi 検査するファイルのデフォルトの文字コードを取得する様に
//	CFileLoad	cfl( pcViewDst->GetDocument()->m_cDocType.GetDocumentAttribute().m_encoding );
	int		nOldPercent = 0;

	int	nKeyLen = wcslen( pszKey );

	//	ここでは正規表現コンパイルデータの初期化は不要

	const WCHAR*	pszCodeName; // 2002/08/29 const付加
	pszCodeName = L"";
	nHitCount = 0;
	nLine = 0;

	/* 検索条件が長さゼロの場合はファイル名だけ返す */
	// 2002/08/29 行ループの前からここに移動
	if( 0 == nKeyLen ){
		if( CODE_AUTODETECT == nGrepCharSet ){
			// 2003.06.10 Moca コード判別処理をここに移動．
			// 判別エラーでもファイル数にカウントするため
			// ファイルの日本語コードセット判別
			CCodeMediator cmediator( pcViewDst->GetDocument()->m_cDocType.GetDocumentAttribute().m_encoding );
			nCharCode = cmediator.CheckKanjiCodeOfFile( pszFullPath );
			if( !IsValidCodeType(nCharCode) ){
				pszCodeName = L"  [(DetectError)]";
			}else{
				pszCodeName = CCodeTypeName(nCharCode).Bracket();
			}
		}
		if( 1 == nGrepOutputStyle ){
		/* ノーマル */
			auto_sprintf( szWork0, L"%ts%ts\r\n", pszFullPath, pszCodeName );
		}else{
		/* WZ風 */
			auto_sprintf( szWork0, L"■\"%ts\"%ts\r\n", pszFullPath, pszCodeName );
		}
		cmemMessage.AppendString( szWork0 );
		++(*pnHitCount);
		::SetDlgItemInt( hwndCancel, IDC_STATIC_HITCOUNT, *pnHitCount, FALSE );
		return 1;
	}


	try{
	// ファイルを開く
	// FileCloseで明示的に閉じるが、閉じていないときはデストラクタで閉じる
	// 2003.06.10 Moca 文字コード判定処理もFileOpenで行う
	nCharCode = cfl.FileOpen( pszFullPath, nGrepCharSet, GetDllShareData().m_Common.m_sFile.GetAutoMIMEdecode() );
	if( CODE_AUTODETECT == nGrepCharSet ){
		pszCodeName = CCodeTypeName(nCharCode).Bracket();
	}
	auto_sprintf( szWork0, L"■\"%ts\"%ts\r\n", pszFullPath, pszCodeName );
//	/* 処理中のユーザー操作を可能にする */
	if( !::BlockingHook( pcDlgCancel->GetHwnd() ) ){
		return -1;
	}
	/* 中断ボタン押下チェック */
	if( pcDlgCancel->IsCanceled() ){
		return -1;
	}

	/* 検索条件が長さゼロの場合はファイル名だけ返す */
	// 2002/08/29 ファイルオープンの手前へ移動
	
	std::vector<std::pair<const wchar_t*, CLogicInt> > searchWords;
	if( sSearchOption.bWordOnly ){
		CSearchAgent::CreateWordList( searchWords, pszKey, nKeyLen );
	}

	// 注意 : cfl.ReadLine が throw する可能性がある
	CNativeW cUnicodeBuffer;
	while( RESULT_FAILURE != cfl.ReadLine( &cUnicodeBuffer, &cEol ) )
	{
		const wchar_t*	pLine = cUnicodeBuffer.GetStringPtr();
		int		nLineLen = cUnicodeBuffer.GetStringLength();

		nEolCodeLen = cEol.GetLen();
		++nLine;
		pCompareData = pLine;

		/* 処理中のユーザー操作を可能にする */
		// 2010.08.31 間隔を1/32にする
		if( ((0 == nLine % 32)|| 10000 < nLineLen ) && !::BlockingHook( pcDlgCancel->GetHwnd() ) ){
			return -1;
		}
		if( 0 == nLine % 64 ){
			/* 中断ボタン押下チェック */
			if( pcDlgCancel->IsCanceled() ){
				return -1;
			}
			//	2003.06.23 Moca 表示設定をチェック
			CEditWnd::getInstance()->SetDrawSwitchOfAllViews(
				0 != ::IsDlgButtonChecked( pcDlgCancel->GetHwnd(), IDC_CHECK_REALTIMEVIEW )
			);
			// 2002/08/30 Moca 進行状態を表示する(5MB以上)
			if( 5000000 < cfl.GetFileSize() ){
				int nPercent = cfl.GetPercent();
				if( 5 <= nPercent - nOldPercent ){
					nOldPercent = nPercent;
					::auto_sprintf( szWork, L"%ts (%3d%%)", pszFile, nPercent );
					::DlgItem_SetText( hwndCancel, IDC_STATIC_CURFILE, szWork );
				}
			}
		}

		/* 正規表現検索 */
		if( sSearchOption.bRegularExp ){
			int nIndex = 0;
#ifdef _DEBUG
			int nIndexPrev = -1;
#endif

			//	Jun. 21, 2003 genta ループ条件見直し
			//	マッチ箇所を1行から複数検出するケースを標準に，
			//	マッチ箇所を1行から1つだけ検出する場合を例外ケースととらえ，
			//	ループ継続・打ち切り条件(bGrepOutputLine)を逆にした．
			//	Jun. 27, 2001 genta	正規表現ライブラリの差し替え
			// From Here 2005.03.19 かろと もはやBREGEXP構造体に直接アクセスしない
			// 2010.08.25 行頭以外で^にマッチする不具合の修正
			while( nIndex <= nLineLen && pRegexp->Match( pLine, nLineLen, nIndex ) ){

					//	パターン発見
					nIndex = pRegexp->GetIndex();
					int matchlen = pRegexp->GetMatchLen();
#ifdef _DEBUG
					if( nIndex <= nIndexPrev ){
						MYTRACE( L"ERROR: CEditView::DoGrepFile() nIndex <= nIndexPrev break \n" );
						break;
					}
					nIndexPrev = nIndex;
#endif

					/* Grep結果を、szWorkに格納する */
					SetGrepResult(
						szWork,
						&nWorkLen,
						pszFullPath,
						pszCodeName,
						nLine,
						nIndex + 1,
						pLine,
						nLineLen,
						nEolCodeLen,
						pLine + nIndex,
						matchlen,
						bGrepOutputLine,
						nGrepOutputStyle
					);
					// To Here 2005.03.19 かろと もはやBREGEXP構造体に直接アクセスしない
					if( 2 == nGrepOutputStyle ){
					/* WZ風 */
						if( !bOutFileName ){
							cmemMessage.AppendString( szWork0 );
							bOutFileName = TRUE;
						}
					}
					cmemMessage.AppendString( szWork, nWorkLen );
					++nHitCount;
					++(*pnHitCount);
					if( 0 == ( (*pnHitCount) % 16 ) || *pnHitCount < 16 ){
						::SetDlgItemInt( hwndCancel, IDC_STATIC_HITCOUNT, *pnHitCount, FALSE );
					}
					//	Jun. 21, 2003 genta 行単位で出力する場合は1つ見つかれば十分
					if ( bGrepOutputLine ) {
						break;
					}
					//	探し始める位置を補正
					//	2003.06.10 Moca マッチした文字列の後ろから次の検索を開始する
					if( matchlen <= 0 ){
						matchlen = CNativeW::GetSizeOfChar( pLine, nLineLen, nIndex );
						if( matchlen <= 0 ){
							matchlen = 1;
						}
					}
					nIndex += matchlen;
			}
		}
		/* 単語のみ検索 */
		else if( sSearchOption.bWordOnly ){
			/*
				2002/02/23 Norio Nakatani
				単語単位のGrepを試験的に実装。単語はWhereCurrentWord()で判別してますので、
				英単語やC/C++識別子などの検索条件ならヒットします。

				2002/03/06 YAZAKI
				Grepにも試験導入。
				WhereCurrentWordで単語を抽出して、その単語が検索語とあっているか比較する。
			*/
			int nMatchLen;
			int nIdx = 0;
			// Jun. 26, 2003 genta 無駄なwhileは削除
			while( ( pszRes = CSearchAgent::SearchStringWord(pLine, nLineLen, nIdx, searchWords, sSearchOption.bLoHiCase, &nMatchLen) ) != NULL ){
				nIdx = pszRes - pLine + nMatchLen;
				/* Grep結果を、szWorkに格納する */
				SetGrepResult(
					szWork, &nWorkLen,
					pszFullPath, pszCodeName,
					//	Jun. 25, 2002 genta
					//	桁位置は1始まりなので1を足す必要がある
					nLine, pszRes - pLine + 1, pLine, nLineLen, nEolCodeLen,
					pszRes, nMatchLen,
					bGrepOutputLine, nGrepOutputStyle
				);
				if( 2 == nGrepOutputStyle ){
				/* WZ風 */
					if( !bOutFileName ){
						cmemMessage.AppendString( szWork0 );
						bOutFileName = TRUE;
					}
				}

				cmemMessage.AppendString( szWork, nWorkLen );
				++nHitCount;
				++(*pnHitCount);
				//	May 22, 2000 genta
				if( 0 == ( (*pnHitCount) % 16 ) || *pnHitCount < 16 ){
					::SetDlgItemInt( hwndCancel, IDC_STATIC_HITCOUNT, *pnHitCount, FALSE );
				}

				// 2010.10.31 ryoji 行単位で出力する場合は1つ見つかれば十分
				if ( bGrepOutputLine ) {
					break;
				}
			}
		}
		else {
			const CSearchStringPattern pattern(pszKey, nKeyLen, sSearchOption.bLoHiCase);
			/* 文字列検索 */
			int nColumnPrev = 0;
			//	Jun. 21, 2003 genta ループ条件見直し
			//	マッチ箇所を1行から複数検出するケースを標準に，
			//	マッチ箇所を1行から1つだけ検出する場合を例外ケースととらえ，
			//	ループ継続・打ち切り条件(bGrepOutputLine)を逆にした．
			for (;;) {
				pszRes = CSearchAgent::SearchString(
					pCompareData,
					nLineLen,
					0,
					pattern
				);
				if(!pszRes)break;

				nColumn = pszRes - pCompareData + 1;

				/* Grep結果を、szWorkに格納する */
				SetGrepResult(
					szWork, &nWorkLen,
					pszFullPath, pszCodeName,
					nLine, nColumn + nColumnPrev, pCompareData, nLineLen, nEolCodeLen,
					pszRes, nKeyLen,
					bGrepOutputLine, nGrepOutputStyle
				);
				if( 2 == nGrepOutputStyle ){
				/* WZ風 */
					if( !bOutFileName ){
						cmemMessage.AppendString( szWork0 );
						bOutFileName = TRUE;
					}
				}

				cmemMessage.AppendString( szWork, nWorkLen );
				++nHitCount;
				++(*pnHitCount);
				//	May 22, 2000 genta
				if( 0 == ( (*pnHitCount) % 16 ) || *pnHitCount < 16 ){
					::SetDlgItemInt( hwndCancel, IDC_STATIC_HITCOUNT, *pnHitCount, FALSE );
				}
				
				//	Jun. 21, 2003 genta 行単位で出力する場合は1つ見つかれば十分
				if ( bGrepOutputLine ) {
					break;
				}
				//	探し始める位置を補正
				//	2003.06.10 Moca マッチした文字列の後ろから次の検索を開始する
				//	nClom : マッチ位置
				//	matchlen : マッチした文字列の長さ
				int nPosDiff = nColumn += nKeyLen - 1;
				pCompareData += nPosDiff;
				nLineLen -= nPosDiff;
				nColumnPrev += nPosDiff;
			}
		}
	}

	// ファイルを明示的に閉じるが、ここで閉じないときはデストラクタで閉じている
	cfl.FileClose();
	} // try
	catch( CError_FileOpen ){
		auto_sprintf( szWork, L"file open error [%ts]\r\n", pszFullPath );
		pcViewDst->GetCommander().Command_ADDTAIL( szWork, wcslen( szWork ) );
		return 0;
	}
	catch( CError_FileRead ){
		auto_sprintf( szWork, L"CEditView::DoGrepFile() ファイルの読み込み中にエラーが発生しました。\r\n");
		pcViewDst->GetCommander().Command_ADDTAIL( szWork, wcslen( szWork ) );
	} // 例外処理終わり

	return nHitCount;
}


