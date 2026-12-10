/*!
 *	@file
 *	@brief	CViewCommander クラスのコマンド (整形 (clang-format)) 関数群
 *
 * clang-format.exe を直接実行して、選択範囲を整形する。文書全体を clang-format に渡し、
 * --lines で選択範囲の行を指定するため、インデントは周りのコードに合う。整形の結果は行単位で比べ、
 * すべての変更ブロックを反映する (選択範囲の外の変更を含む。変更されていない行は置き換えない。1 回のアンドゥで戻る)。
 * 失敗した場合は文書を変更しない。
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
#include "CViewCommander.h"
#include "CViewCommander_inline.h"
#include "doc/logic/CDocLine.h"
#include "util/ClangFormat.h"
#include "util/LineDiff.h"
#include "util/ExecutableSearch.h"
#include "util/ProcessRunner.h"
#include "util/module.h"
#include "util/MessageBoxF.h"
#include <algorithm>
#include <string>
#include <vector>

//! 標準エラーの内容を表示する最大の文字数
static const size_t MAX_ERROR_MESSAGE_LENGTH = 1000;

//! 一時ファイル (破棄するときに削除する)
class TemporaryFile
{
public:
	/*!
	 * TemporaryFile::TemporaryFile - 一時フォルダに、空の一時ファイルを作る
	 */
	TemporaryFile()
	{
		wchar_t folder[MAX_PATH] = L"";
		wchar_t fileName[MAX_PATH] = L"";
		if( 0 != ::GetTempPathW( _countof( folder ), folder ) && 0 != ::GetTempFileNameW( folder, L"bzf", 0, fileName ) ){
			m_path = fileName;
		}
	}

	/*!
	 * TemporaryFile::~TemporaryFile - 一時ファイルを削除する
	 */
	~TemporaryFile()
	{
		if( !m_path.empty() ){
			::DeleteFileW( m_path.c_str() );
		}
	}

	/*!
	 * TemporaryFile::GetPath - 一時ファイルのパスを返す
	 *
	 *	@return 一時ファイルのパス (作れなかった場合は空)
	 */
	const std::wstring& GetPath() const
	{
		return m_path;
	}

private:
	TemporaryFile( const TemporaryFile& );				// コピー禁止
	TemporaryFile& operator=( const TemporaryFile& );	// コピー禁止

	std::wstring	m_path;		//!< 一時ファイルのパス
};

/*!
 * WriteUtf8File - 文字列を UTF-8 (BOM なし) でファイルに書き出す
 *
 *	@return true: 書き出した / false: 失敗した
 */
static bool WriteUtf8File(
	const std::wstring&	rFilePath,	//!< [in] ファイルのパス
	const std::wstring&	rText		//!< [in] 書き出す文字列
)
{
	std::string utf8;
	if( !rText.empty() ){
		const int length = ::WideCharToMultiByte( CP_UTF8, 0, rText.c_str(), (int)rText.size(), NULL, 0, NULL, NULL );
		utf8.resize( length );
		::WideCharToMultiByte( CP_UTF8, 0, rText.c_str(), (int)rText.size(), &utf8[0], length, NULL, NULL );
	}
	HANDLE file = ::CreateFileW( rFilePath.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL );
	if( INVALID_HANDLE_VALUE == file ){
		return false;
	}
	DWORD written = 0;
	const BOOL isWritten = utf8.empty() || ::WriteFile( file, utf8.data(), (DWORD)utf8.size(), &written, NULL );
	::CloseHandle( file );
	return FALSE != isWritten && written == utf8.size();
}

/*!
 * ReadUtf8File - UTF-8 のファイルを読み込み、文字列にする
 *
 *	@return true: 読み込んだ / false: 失敗した
 */
static bool ReadUtf8File(
	const std::wstring&	rFilePath,	//!< [in] ファイルのパス
	std::wstring*		pText		//!< [out] 読み込んだ文字列
)
{
	pText->clear();
	HANDLE file = ::CreateFileW( rFilePath.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL );
	if( INVALID_HANDLE_VALUE == file ){
		return false;
	}
	std::string utf8;
	char buffer[4096];
	DWORD readSize = 0;
	while( ::ReadFile( file, buffer, sizeof( buffer ), &readSize, NULL ) && 0 < readSize ){
		utf8.append( buffer, readSize );
	}
	::CloseHandle( file );
	if( !utf8.empty() ){
		const int length = ::MultiByteToWideChar( CP_UTF8, 0, utf8.data(), (int)utf8.size(), NULL, 0 );
		pText->resize( length );
		::MultiByteToWideChar( CP_UTF8, 0, utf8.data(), (int)utf8.size(), &(*pText)[0], length );
	}
	return true;
}

/*!
 * OffsetToLogicPoint - 文書全体の文字列の中の位置を、論理位置 (行と行の中の位置) に変換する
 *
 *	@return 論理位置
 */
static CLogicPoint OffsetToLogicPoint(
	const std::vector<size_t>&	rLineStarts,	//!< [in] 各行の先頭の、文書全体の文字列の中の位置
	const std::wstring&			rText,			//!< [in] 文書全体の文字列
	size_t						offset			//!< [in] 文書全体の文字列の中の位置
)
{
	if( rLineStarts.empty() ){
		return CLogicPoint( CLogicInt(0), CLogicInt(0) );
	}
	// 文書の末尾が改行の場合、末尾は最終行の次の行 (EOF の行) の先頭
	if( rText.size() <= offset && ( L'\n' == rText[rText.size() - 1] || L'\r' == rText[rText.size() - 1] ) ){
		return CLogicPoint( CLogicInt(0), CLogicInt( (int)rLineStarts.size() ) );
	}
	const size_t line = ( std::upper_bound( rLineStarts.begin(), rLineStarts.end(), offset ) - rLineStarts.begin() ) - 1;
	return CLogicPoint( CLogicInt( (int)( offset - rLineStarts[line] ) ), CLogicInt( (int)line ) );
}

/*!
 * GetEolLength - 行の末尾の改行の文字数を返す
 *
 *	@return 改行の文字数 (CR+LF は 2、LF・CR は 1、改行がない場合は 0)
 */
static size_t GetEolLength(
	const std::wstring&	rLine		//!< [in] 改行を含む行
)
{
	const size_t length = rLine.size();
	if( 2 <= length && L'\r' == rLine[length - 2] && L'\n' == rLine[length - 1] ){
		return 2;
	}
	if( 1 <= length && ( L'\n' == rLine[length - 1] || L'\r' == rLine[length - 1] ) ){
		return 1;
	}
	return 0;
}

/*!
 * GetBlockReplacement - 変更ブロックを置き換える範囲 (文書全体の文字列の中の位置) と、挿入する文字列を求める
 *
 * 変更されていない行に変更行の表示を付けないように、変更ブロックの種類ごとに範囲を決める。
 * 行の置き換えは、最初の行の先頭から最後の行の改行の手前までを、最後の改行を除いた変更後の行で置き換える。
 * 改行コードが異なる場合・文書の最後の行で改行がない場合・行の挿入だけ・削除だけの場合は、
 * 最初の行の先頭から次の行の先頭 (文書の最後の行の場合は文書の末尾) までを、変更後の行で置き換える。
 */
static void GetBlockReplacement(
	const ChangedLineBlock&				rBlock,			//!< [in] 変更ブロック
	const std::vector<std::wstring>&	rBeforeLines,	//!< [in] 変更前の行 (改行を含む)
	const std::vector<std::wstring>&	rAfterLines,	//!< [in] 変更後の行 (改行を含む)
	const std::vector<size_t>&			rLineStarts,	//!< [in] 変更前の各行の先頭の、文書全体の文字列の中の位置
	size_t								textLength,		//!< [in] 変更前の文書全体の文字数
	size_t*								pStartOffset,	//!< [out] 置き換える範囲の先頭
	size_t*								pEndOffset,		//!< [out] 置き換える範囲の末尾
	std::wstring*						pInsertText		//!< [out] 挿入する文字列
)
{
	pInsertText->clear();
	for( size_t line = rBlock.afterStart; line < rBlock.afterStart + rBlock.afterCount; line++ ){
		*pInsertText += rAfterLines[line];
	}
	*pStartOffset = ( rBlock.beforeStart < rLineStarts.size() ) ? rLineStarts[rBlock.beforeStart] : textLength;
	const size_t endLine = rBlock.beforeStart + rBlock.beforeCount;
	*pEndOffset = ( endLine < rLineStarts.size() ) ? rLineStarts[endLine] : textLength;

	if( 0 < rBlock.beforeCount && 0 < rBlock.afterCount ){
		// 行の置き換え: 最後の行の改行が同じなら、改行の手前までを置き換え、次の行に触れないようにする
		const std::wstring& rLastBeforeLine = rBeforeLines[endLine - 1];
		const std::wstring& rLastAfterLine = rAfterLines[rBlock.afterStart + rBlock.afterCount - 1];
		const size_t beforeEolLength = GetEolLength( rLastBeforeLine );
		const size_t afterEolLength = GetEolLength( rLastAfterLine );
		if( 0 < beforeEolLength && beforeEolLength == afterEolLength
		 && 0 == rLastBeforeLine.compare( rLastBeforeLine.size() - beforeEolLength, beforeEolLength,
			rLastAfterLine, rLastAfterLine.size() - afterEolLength, afterEolLength ) ){
			*pEndOffset = rLineStarts[endLine - 1] + rLastBeforeLine.size() - beforeEolLength;
			pInsertText->resize( pInsertText->size() - afterEolLength );
		}
	}
}

/*!
 * CViewCommander::Command_ClangFormat - clang-format でソースコードの選択範囲を整形する
 *
 * 文書全体を clang-format に渡し、--lines で選択範囲の行を指定して整形する (インデントが周りのコードに合う)。
 * 整形の結果は、行単位の差分の変更ブロックをすべて反映する (選択範囲の外の変更を含む。変更されていない行は置き換えない。
 * 1 回のアンドゥで戻る)。失敗した場合はエラーを表示し、文書を変更しない。選択がない場合は、ビープを鳴らして何もしない。
 */
void CViewCommander::Command_ClangFormat(void)
{
	CEditDoc* pDoc = GetDocument();
	if( !pDoc->IsEditable() ){
		ErrorBeep();
		return;
	}

	// 整形する行の範囲 (改行で区切った行。0 から数える)
	CViewSelect& rSelection = m_pCommanderView->GetSelectionInfo();
	if( !rSelection.IsTextSelected() ){
		ErrorBeep();
		return;
	}
	const int lineCount = (Int)pDoc->m_cDocLineMgr.GetLineCount();
	if( 0 == lineCount ){
		ErrorBeep();
		return;
	}
	int firstLine;
	int lastLine;
	if( rSelection.IsBoxSelecting() ){
		// 矩形選択: 矩形の上端の行から下端の行まで
		const CLayoutInt top = t_min( rSelection.m_sSelect.GetFrom().GetY2(), rSelection.m_sSelect.GetTo().GetY2() );
		const CLayoutInt bottom = t_max( rSelection.m_sSelect.GetFrom().GetY2(), rSelection.m_sSelect.GetTo().GetY2() );
		CLogicPoint topPosition;
		CLogicPoint bottomPosition;
		pDoc->m_cLayoutMgr.LayoutToLogic( CLayoutPoint( CLayoutInt(0), top ), &topPosition );
		pDoc->m_cLayoutMgr.LayoutToLogic( CLayoutPoint( CLayoutInt(0), bottom ), &bottomPosition );
		firstLine = (Int)topPosition.y;
		lastLine = (Int)bottomPosition.y;
	}else{
		// 選択範囲を含む行。選択の終了が行頭の場合、その行は含めない
		CLogicRange selectionRange;
		pDoc->m_cLayoutMgr.LayoutToLogic( rSelection.m_sSelect, &selectionRange );
		firstLine = (Int)selectionRange.GetFrom().y;
		lastLine = (Int)selectionRange.GetTo().y;
		if( 0 == selectionRange.GetTo().x && firstLine < lastLine ){
			lastLine--;
		}
	}
	if( lineCount <= lastLine ){
		lastLine = lineCount - 1;
	}
	if( lastLine < firstLine ){
		ErrorBeep();
		return;
	}

	// clang-format.exe を探す (紅桜のフォルダ → PATH の絶対パスのフォルダ)
	std::wstring executablePath;
	{
		wchar_t exeFolderPath[_MAX_PATH];
		GetExedir( exeFolderPath, L"clang-format.exe" );
		const DWORD attributes = ::GetFileAttributesW( exeFolderPath );
		if( INVALID_FILE_ATTRIBUTES != attributes && 0 == ( attributes & FILE_ATTRIBUTE_DIRECTORY ) ){
			executablePath = exeFolderPath;
		}else if( !FindExecutableInAbsolutePath( L"clang-format.exe", &executablePath ) ){
			ErrorMessage( m_pCommanderView->GetHwnd(), L"clang-format.exe が見つかりません。" );
			return;
		}
	}

	// 文書全体の文字列と、各行 (改行を含む) と、各行の先頭の位置
	std::wstring beforeText;
	std::vector<std::wstring> beforeLines;
	std::vector<size_t> lineStarts;
	for( const CDocLine* pLine = pDoc->m_cDocLineMgr.GetDocLineTop(); NULL != pLine; pLine = pLine->GetNextLine() ){
		lineStarts.push_back( beforeText.size() );
		beforeLines.push_back( std::wstring( pLine->GetPtr(), pLine->GetLengthWithEOL() ) );
		beforeText += beforeLines.back();
	}

	// clang-format を実行する
	TemporaryFile inputFile;
	TemporaryFile outputFile;
	TemporaryFile errorFile;
	if( inputFile.GetPath().empty() || outputFile.GetPath().empty() || errorFile.GetPath().empty()
	 || !WriteUtf8File( inputFile.GetPath(), beforeText ) ){
		ErrorMessage( m_pCommanderView->GetHwnd(), L"一時ファイルを作成できませんでした。" );
		return;
	}
	ClangFormatOptions options;
	options.assumeFilePath = pDoc->m_cDocFile.GetFilePath();
	options.useStyleFile = !options.assumeFilePath.empty() && FindClangFormatStyleFile( options.assumeFilePath );
	options.firstLine = firstLine + 1;
	options.lastLine = lastLine + 1;
	const std::wstring commandLine = BuildClangFormatArguments( executablePath, options );

	DWORD exitCode = 0;
	const ProcessRunResult runResult = RunProcessWithFiles(
		commandLine, inputFile.GetPath(), outputFile.GetPath(), errorFile.GetPath(), GetMainWindow(), &exitCode );
	if( PROCESS_RUN_RESULT__CANCELED == runResult ){
		return;
	}
	if( PROCESS_RUN_RESULT__START_FAILED == runResult ){
		ErrorMessage( m_pCommanderView->GetHwnd(), L"clang-format.exe を起動できませんでした。\n\n%ls", executablePath.c_str() );
		return;
	}
	if( 0 != exitCode ){
		std::wstring errorText;
		ReadUtf8File( errorFile.GetPath(), &errorText );
		if( MAX_ERROR_MESSAGE_LENGTH < errorText.size() ){
			errorText.resize( MAX_ERROR_MESSAGE_LENGTH );
			errorText += L"...";
		}
		ErrorMessage( m_pCommanderView->GetHwnd(), L"clang-format でエラーが発生しました (終了コード %u)。\n\n%ls", (unsigned int)exitCode, errorText.c_str() );
		return;
	}

	// 整形の後の文書を行単位で比べ、変更ブロックを求める
	std::wstring afterText;
	if( !ReadUtf8File( outputFile.GetPath(), &afterText ) ){
		ErrorMessage( m_pCommanderView->GetHwnd(), L"clang-format の出力を読み込めませんでした。" );
		return;
	}
	const std::vector<std::wstring> afterLines = SplitLines( afterText );
	const std::vector<ChangedLineBlock> blocks = FindChangedLineBlocks( beforeLines, afterLines );
	if( blocks.empty() ){
		m_pCommanderView->SendStatusMessage( L"変更はありません。" );
		return;
	}

	// すべての変更ブロックを、下から順に置き換える (上の行の位置がずれないようにするため)
	for( size_t i = blocks.size(); 0 < i; i-- ){
		size_t startOffset = 0;
		size_t endOffset = 0;
		std::wstring insertText;
		GetBlockReplacement( blocks[i - 1], beforeLines, afterLines, lineStarts, beforeText.size(), &startOffset, &endOffset, &insertText );
		CLogicRange replaceRange;
		replaceRange.SetFrom( OffsetToLogicPoint( lineStarts, beforeText, startOffset ) );
		replaceRange.SetTo( OffsetToLogicPoint( lineStarts, beforeText, endOffset ) );
		m_pCommanderView->ReplaceData_CEditView2(
			replaceRange,
			NULL,
			insertText.c_str(),
			CLogicInt( (int)insertText.size() ),
			true,
			m_pCommanderView->m_bDoing_UndoRedo ? NULL : GetOpeBlk()
		);
	}

	// 選択範囲の行の中に収まる変更ブロックを数え、カーソルを置く変更ブロックを決める
	// (選択範囲の行の中に収まるもののうち最も下のもの。ない場合は、すべての変更ブロックのうち最も下のもの)
	size_t outsideCount = 0;
	const ChangedLineBlock* pCaretBlock = &blocks.back();
	bool hasInsideBlock = false;
	for( size_t i = 0; i < blocks.size(); i++ ){
		if( IsChangedLineBlockInRange( blocks[i], (size_t)firstLine, (size_t)lastLine ) ){
			pCaretBlock = &blocks[i];
			hasInsideBlock = true;
		}else{
			outsideCount++;
		}
	}
	if( !hasInsideBlock ){
		pCaretBlock = &blocks.back();
	}

	// カーソルを、その変更ブロックの次の行の先頭に移動する (選択は置換で解除されている)
	// すべての変更ブロックを反映したので、文書は整形の後の文書と同じ。行の位置は変更後の行で数える
	{
		const int caretLine = (int)( pCaretBlock->afterStart + pCaretBlock->afterCount );
		CLogicPoint caretPosition( CLogicInt(0), CLogicInt(caretLine) );
		const int newLineCount = (Int)pDoc->m_cDocLineMgr.GetLineCount();
		if( newLineCount <= caretLine && 0 < newLineCount ){
			// 文書の末尾: 最後の行に改行があれば EOF の行の先頭、なければ最後の行の末尾
			const CDocLine* pLastLine = pDoc->m_cDocLineMgr.GetLine( CLogicInt( newLineCount - 1 ) );
			if( pLastLine->GetEol() != EOL_NONE ){
				caretPosition.Set( CLogicInt(0), CLogicInt( newLineCount ) );
			}else{
				caretPosition.Set( pLastLine->GetLengthWithoutEOL(), CLogicInt( newLineCount - 1 ) );
			}
		}
		CLayoutPoint caretLayoutPosition;
		pDoc->m_cLayoutMgr.LogicToLayout( caretPosition, &caretLayoutPosition );
		GetCaret().MoveCursor( caretLayoutPosition, true );
		GetCaret().m_nCaretPosX_Prev = GetCaret().GetCaretLayoutPos().GetX2();
	}

	if( 0 < outsideCount ){
		WCHAR message[100];
		auto_sprintf_s( message, _countof( message ), L"選択範囲の外の行も変更しました (%d か所)。", (int)outsideCount );
		m_pCommanderView->SendStatusMessage( message );
	}
}
