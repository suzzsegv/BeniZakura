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

#ifndef SAKURA_PROCESSRUNNER_H_
#define SAKURA_PROCESSRUNNER_H_

#include <Windows.h>
#include <string>

//! 外部プロセスの実行結果
enum ProcessRunResult {
	PROCESS_RUN_RESULT__COMPLETED,		//!< 終了した (終了コードは pExitCode)
	PROCESS_RUN_RESULT__START_FAILED,	//!< 起動できなかった
	PROCESS_RUN_RESULT__CANCELED,		//!< 利用者が中断した
};

ProcessRunResult RunProcessWithFiles( const std::wstring& rCommandLine, const std::wstring& rStdinFilePath, const std::wstring& rStdoutFilePath, const std::wstring& rStderrFilePath, HWND parentWindow, DWORD* pExitCode );	// 外部プロセスを、標準入出力をファイルにして実行し、終了を待つ

#endif /* SAKURA_PROCESSRUNNER_H_ */
