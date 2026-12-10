/*!
 *	@file
 *	@brief	標準入出力をファイルにした外部プロセスの実行
 *
 * 標準入力・標準出力・標準エラーをファイルにして外部プロセスを起動し、終了を待つ。
 * 出力をファイルにするため、パイプが詰まって処理が止まることがない。
 * 待つ間はメッセージを処理し、時間がかかる場合は中断ダイアログを表示して中断できるようにする。
 *
 *	@author	Claude Opus 5.5
 *	@date	2026/12/09 新規作成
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
#include "util/ProcessRunner.h"
#include "util/window.h"
#include "dlg/CDlgCancel.h"
#include "sakura_rc.h"
#include <vector>

//! 中断ダイアログを表示するまでの時間 (ミリ秒)
static const DWORD CANCEL_DIALOG_DELAY = 1000;

/*!
 * OpenInheritableFile - 子プロセスに継承させるファイルを開く
 *
 *	@return ファイルのハンドル / 開けなかった場合は INVALID_HANDLE_VALUE
 */
static HANDLE OpenInheritableFile(
	const std::wstring&	rFilePath,		//!< [in] ファイルのパス
	bool				isWrite			//!< [in] true: 書き込み用に作成する / false: 読み込み用に開く
)
{
	SECURITY_ATTRIBUTES attributes;
	attributes.nLength = sizeof( attributes );
	attributes.lpSecurityDescriptor = NULL;
	attributes.bInheritHandle = TRUE;
	return ::CreateFileW(
		rFilePath.c_str(),
		isWrite ? GENERIC_WRITE : GENERIC_READ,
		FILE_SHARE_READ,
		&attributes,
		isWrite ? CREATE_ALWAYS : OPEN_EXISTING,
		FILE_ATTRIBUTE_NORMAL,
		NULL
	);
}

/*!
 * RunProcessWithFiles - 外部プロセスを、標準入出力をファイルにして実行し、終了を待つ
 *
 * 標準入力・標準出力・標準エラーを、指定したファイルにして CreateProcess() で起動する (ウィンドウは表示しない)。
 * 終了を待つ間はメッセージを処理し、1 秒以上かかる場合は中断ダイアログを表示する。中断した場合はプロセスを終了させる。
 * 待つ間は親ウィンドウを無効にし、実行中に文書が編集されないようにする。
 *
 *	@return 実行結果
 */
ProcessRunResult RunProcessWithFiles(
	const std::wstring&	rCommandLine,		//!< [in] コマンドライン
	const std::wstring&	rStdinFilePath,		//!< [in] 標準入力にするファイル
	const std::wstring&	rStdoutFilePath,	//!< [in] 標準出力を書き出すファイル
	const std::wstring&	rStderrFilePath,	//!< [in] 標準エラーを書き出すファイル
	HWND				parentWindow,		//!< [in] 中断ダイアログの親ウィンドウ
	DWORD*				pExitCode			//!< [out] 終了コード (COMPLETED のとき)
)
{
	HANDLE stdinFile = OpenInheritableFile( rStdinFilePath, false );
	HANDLE stdoutFile = OpenInheritableFile( rStdoutFilePath, true );
	HANDLE stderrFile = OpenInheritableFile( rStderrFilePath, true );
	if( INVALID_HANDLE_VALUE == stdinFile || INVALID_HANDLE_VALUE == stdoutFile || INVALID_HANDLE_VALUE == stderrFile ){
		if( INVALID_HANDLE_VALUE != stdinFile ) ::CloseHandle( stdinFile );
		if( INVALID_HANDLE_VALUE != stdoutFile ) ::CloseHandle( stdoutFile );
		if( INVALID_HANDLE_VALUE != stderrFile ) ::CloseHandle( stderrFile );
		return PROCESS_RUN_RESULT__START_FAILED;
	}

	STARTUPINFOW startupInfo = { sizeof( startupInfo ) };
	startupInfo.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
	startupInfo.wShowWindow = SW_HIDE;
	startupInfo.hStdInput = stdinFile;
	startupInfo.hStdOutput = stdoutFile;
	startupInfo.hStdError = stderrFile;

	std::vector<wchar_t> commandLine( rCommandLine.begin(), rCommandLine.end() );	// CreateProcess() は書き換え可能なバッファが必要
	commandLine.push_back( L'\0' );

	PROCESS_INFORMATION processInfo = {};
	const BOOL isStarted = ::CreateProcessW( NULL, &commandLine[0], NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &startupInfo, &processInfo );

	// 子プロセスに継承させたので、親プロセスでは不要
	::CloseHandle( stdinFile );
	::CloseHandle( stdoutFile );
	::CloseHandle( stderrFile );
	if( !isStarted ){
		return PROCESS_RUN_RESULT__START_FAILED;
	}
	::CloseHandle( processInfo.hThread );

	// 終了を待つ (実行中に文書が編集されないように、親ウィンドウを無効にする)
	const BOOL wasParentEnabled = ( NULL != parentWindow ) ? !::EnableWindow( parentWindow, FALSE ) : FALSE;
	CDlgCancel cancelDialog;
	bool isDialogShown = false;
	const DWORD startTime = ::GetTickCount();
	ProcessRunResult result = PROCESS_RUN_RESULT__COMPLETED;
	for( ;; ){
		const DWORD waitResult = ::MsgWaitForMultipleObjects( 1, &processInfo.hProcess, FALSE, 100, QS_ALLINPUT );
		if( WAIT_OBJECT_0 == waitResult ){
			break;
		}
		if( !::BlockingHook( isDialogShown ? cancelDialog.GetHwnd() : NULL ) ){
			// WM_QUIT を受け取った場合は、中断して WM_QUIT を出し直す
			::TerminateProcess( processInfo.hProcess, 1 );
			::PostQuitMessage( 0 );
			result = PROCESS_RUN_RESULT__CANCELED;
			break;
		}
		if( !isDialogShown && CANCEL_DIALOG_DELAY <= ::GetTickCount() - startTime ){
			cancelDialog.DoModeless( G_AppInstance(), parentWindow, IDD_EXECRUNNING );
			::DlgItem_SetText( cancelDialog.GetHwnd(), IDC_STATIC_CMD, rCommandLine.c_str() );
			isDialogShown = true;
		}
		if( isDialogShown && cancelDialog.IsCanceled() ){
			::TerminateProcess( processInfo.hProcess, 1 );
			result = PROCESS_RUN_RESULT__CANCELED;
			break;
		}
	}
	if( PROCESS_RUN_RESULT__CANCELED == result ){
		::WaitForSingleObject( processInfo.hProcess, 5000 );	// 出力ファイルを削除できるように、終了を待つ
	}else{
		::GetExitCodeProcess( processInfo.hProcess, pExitCode );
	}
	::CloseHandle( processInfo.hProcess );

	if( isDialogShown ){
		cancelDialog.CloseDialog( 0 );
	}
	if( NULL != parentWindow && wasParentEnabled ){
		::EnableWindow( parentWindow, TRUE );
		::SetForegroundWindow( parentWindow );
	}
	return result;
}
