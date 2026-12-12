/*!
 *	@file
 *	@brief	タブまとめ表示のウィンドウ切り替えを調べるためのトレース
 *
 * タブまとめ表示で、ウィンドウが 2 個表示される不具合を調べるためのトレース。
 * BZ_TRACE_ENABLED を 1 にしてビルドすると、%TEMP%\benizakura-trace.log に、
 * 時刻・PID 付きで 1 行ずつ追記する (複数のプロセスから同じファイルに追記する)。
 * BZ_TRACE_ENABLED が 0 の場合は、BzTrace() と BzTraceNodes() の呼び出しは引数ごと消える。
 *
 *	@author	Claude Opus 5.5
 *	@date	2026/12/13 新規作成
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

#ifndef SAKURA_WINDOWSWITCHTRACE_H_
#define SAKURA_WINDOWSWITCHTRACE_H_

//! トレースを出力するか (1: 出力する / 0: 出力しない)
#define BZ_TRACE_ENABLED	0

#if BZ_TRACE_ENABLED

#include <Windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <string>
#include "env/DLLSHAREDATA.h"
#include "env/CAppNodeManager.h"

/*!
 * BzTraceName - ウィンドウのハンドルと、タイトルのファイル名部分を文字列にする
 *
 * タイトルは、メッセージを送らずに取得する (相手のスレッドが応答しなくても止まらないようにするため)。
 *
 *	@return	"0x(ハンドル)(ファイル名)" の形式の文字列
 */
inline std::wstring BzTraceName(
	HWND	hwnd	//!< [in] 対象のウィンドウ
)
{
	if( NULL == hwnd ){
		return L"(null)";
	}
	wchar_t title[512] = L"";
	::InternalGetWindowText( hwnd, title, _countof(title) );
	std::wstring name = title;
	const size_t suffix = name.find( L" - 紅桜" );
	if( std::wstring::npos != suffix ){
		name.erase( suffix );
	}
	const size_t separator = name.find_last_of( L"\\/" );
	if( std::wstring::npos != separator ){
		name.erase( 0, separator + 1 );
	}
	wchar_t text[600];
	swprintf_s( text, L"0x%IX(%ls)", (ULONG_PTR)hwnd, name.c_str() );
	return text;
}

/*!
 * BzTrace - トレースを 1 行書き出す
 *
 * 行の先頭に時刻と PID を付けて、%TEMP%\benizakura-trace.log に UTF-8 で追記する。
 */
inline void BzTrace(
	const wchar_t* pFormat,	//!< [in] 書式 (swprintf と同じ)
	...						//!< [in] 書式に対応する値
)
{
	wchar_t body[4096];
	va_list args;
	va_start( args, pFormat );
	_vsnwprintf_s( body, _countof(body), _TRUNCATE, pFormat, args );
	va_end( args );

	SYSTEMTIME now;
	::GetLocalTime( &now );
	wchar_t line[4300];
	swprintf_s( line, L"[%02d:%02d:%02d.%03d] pid=%-6u %ls\r\n",
		now.wHour, now.wMinute, now.wSecond, now.wMilliseconds, ::GetCurrentProcessId(), body );

	char utf8[13000];
	const int length = ::WideCharToMultiByte( CP_UTF8, 0, line, -1, utf8, sizeof(utf8), NULL, NULL );
	if( length <= 1 ){
		return;
	}
	wchar_t path[MAX_PATH];
	::GetTempPathW( _countof(path), path );
	wcscat_s( path, L"benizakura-trace.log" );
	HANDLE file = ::CreateFileW( path, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
		NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL );
	if( INVALID_HANDLE_VALUE == file ){
		return;
	}
	DWORD written;
	::WriteFile( file, utf8, length - 1, &written, NULL );
	::CloseHandle( file );
}

/*!
 * BzTraceNodes - 編集ウィンドウの一覧を書き出す
 *
 * 共有メモリの編集ウィンドウの一覧 (先頭ほど最近アクティブ) を、グループ・表示状態とともに書き出す。
 * 行の最後に、切り替え中のフラグと、前面のウィンドウを書き出す。
 */
inline void BzTraceNodes(
	const wchar_t* pLabel	//!< [in] 行の先頭に書き出す説明
)
{
	DLLSHAREDATA& shareData = GetDllShareData();
	std::wstring text = pLabel;
	text += L" nodes:";
	for( int i = 0; i < shareData.m_sNodes.m_nEditArrNum; i++ ){
		const EditNode& node = shareData.m_sNodes.m_pEditArr[i];
		wchar_t item[700];
		swprintf_s( item, L" [%d]%ls grp=%d %ls", i, BzTraceName( node.m_hWnd ).c_str(), node.m_nGroup,
			::IsWindowVisible( node.m_hWnd ) ? L"VIS" : L"hid" );
		text += item;
	}
	wchar_t tail[100];
	swprintf_s( tail, L" | changing=%d fg=", shareData.m_sFlags.m_bEditWndChanging );
	text += tail;
	text += BzTraceName( ::GetForegroundWindow() );
	BzTrace( L"%ls", text.c_str() );
}

#else	/* BZ_TRACE_ENABLED */

// トレースを出力しない場合は、呼び出しを引数ごと消す (引数の文字列を作る処理も行わないようにするため)
#define BzTrace( ... )		((void)0)
#define BzTraceNodes( ... )	((void)0)

#endif	/* BZ_TRACE_ENABLED */

#endif /* SAKURA_WINDOWSWITCHTRACE_H_ */
