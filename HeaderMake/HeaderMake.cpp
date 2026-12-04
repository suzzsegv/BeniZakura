/*!	@file

	@author Project Sakura-Editor
	@date 2007.09.30 kobake 作成
	@date 2009.07.06 rastiv #pragma once を除去して #ifndef-#endif 文に変更
*/
/*
	Copyright (C) 2007-2008, kobake
	Copyright (C) 2009, rastiv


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

/*
	++ 概要 ++

	enum と define の2種類の定数定義ヘッダを生成するためのモノ

	enum定数はソースコードから参照し、(デバッグがしやすくなる)
	define定数はリソースから参照する  (リソース内ではenum定数を利用できない)


	++ 依存 ++

	Visual Studio の cl.exe に依存。
	cl.exe のプリプロセッサ機能を利用しています。


	++ 使用方法 ++

	usage() を参照
*/

#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <string>
#include <vector>
#include <time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <stdio.h>
#include <errno.h>
using namespace std;

#define PREPROCESSOR "cl.exe /EP /utf-8 %s"

enum EMode{
	MODE_INVALID,

	MODE_ENUM,
	MODE_DEFINE,
};

/*!
 * ConvertCodePage - 文字列の文字コードを変換する
 *
 * 変換元の文字コードからいったん UTF-16 に変換し、変換先の文字コードに変換する。
 *
 *	@return	変換後の文字列 (変換できない場合は、変換前の文字列)
 */
static string ConvertCodePage(
	const char*	pszText,		//!< [in] 変換する文字列
	UINT		nFromCodePage,	//!< [in] 変換元の文字コード
	UINT		nToCodePage		//!< [in] 変換先の文字コード
)
{
	if( nFromCodePage == nToCodePage ){
		return pszText;
	}
	int nWideLen = ::MultiByteToWideChar( nFromCodePage, 0, pszText, -1, NULL, 0 );
	if( nWideLen <= 0 ){
		return pszText;
	}
	vector<wchar_t> wide( nWideLen );
	::MultiByteToWideChar( nFromCodePage, 0, pszText, -1, &wide[0], nWideLen );
	int nLen = ::WideCharToMultiByte( nToCodePage, 0, &wide[0], -1, NULL, 0, NULL, NULL );
	if( nLen <= 0 ){
		return pszText;
	}
	vector<char> text( nLen );
	::WideCharToMultiByte( nToCodePage, 0, &wide[0], -1, &text[0], nLen, NULL, NULL );
	return &text[0];
}

/*!
 * AcpToUtf8 - ANSI コードページの文字列 (コマンドライン引数など) を UTF-8 に変換する
 *
 *	@return	UTF-8 の文字列
 */
static string AcpToUtf8(
	const char*	pszText		//!< [in] ANSI コードページの文字列
)
{
	return ConvertCodePage( pszText, CP_ACP, CP_UTF8 );
}

/*!
 * PrintMessage - UTF-8 のメッセージを、コンソールの文字コードに変換して標準出力に出力する
 *
 * ソースコードは UTF-8 (/utf-8 でコンパイル) のため、文字列リテラルは UTF-8 になる。
 * そのまま出力すると、Shift-JIS のコンソールや Visual Studio のビルドの出力で文字化けするため、
 * コンソールの文字コード (コンソールがない場合は ANSI コードページ) に変換して出力する。
 */
static void PrintMessage(
	const char*	pszFormat,	//!< [in] 書式 (UTF-8。%s に渡す文字列も UTF-8 にする)
	...						//!< [in] 書式に渡す値
)
{
	char szMessage[1024];
	va_list args;
	va_start( args, pszFormat );
	vsnprintf_s( szMessage, _countof(szMessage), _TRUNCATE, pszFormat, args );
	va_end( args );

	UINT nCodePage = ::GetConsoleOutputCP();
	if( 0 == nCodePage ){
		nCodePage = ::GetACP();
	}
	fputs( ConvertCodePage( szMessage, CP_UTF8, nCodePage ).c_str(), stdout );
}

int usage()
{
	PrintMessage("HeaderMake -in=<入力ファイル> -out=<出力ファイル> -mode=<モード> [-enum=<enum名>]\n");
	PrintMessage("モード\n");
	PrintMessage("  define  … #define による定数定義ヘッダを生成\n");
	PrintMessage("  enum    … enum による定数定義ヘッダを生成。<enum名>を指定すればそれが列挙型の名前になる\n");
	return 1;
}

inline bool is_token(char c)
{
	return __iscsym(c) || c=='-';
}

//! 後ろから検索し、c1 か c2 、先に見つかったほうのアドレスを返す
const char* strrchr2(const char* str, char c1, char c2)
{
	const char* p=strchr(str,'\0');
	//※whileを先行すると、c1,c2が'\0'のときにNULLを返してしまうので、do～whileとした。
	do{
		if(*p==c1 || *p==c2)return p;
	}while(--p>=str);
	return NULL;
}

const char* GetFileTitlePointer(const char* fpath)
{
	const char* p=strrchr2(fpath,'\\','/');
	if(p){
		return p+1;
	}
	else{
		return fpath;
	}
}

int main(int argc,char* argv[])
{
	//引数解釈
	const char* in_file  =NULL;
	const char* out_file =NULL;
	const char* mode_name=NULL;
	const char* enum_name="";
	for(int i=1;i<argc;i++){
		char* p=argv[i];
		if(*p=='/')*p='-';
		if(strncmp(p,"-in",3)==0){
			p+=3;
			if(*p!='\0'){ if(*p=='=')p++; in_file=p; }
			else in_file=argv[++i];
		}
		else if(strncmp(p,"-out",4)==0){
			p+=4;
			if(*p!='\0'){ if(*p=='=')p++; out_file=p; }
			else out_file=argv[++i];
		}
		else if(strncmp(p,"-mode",5)==0){
			p+=5;
			if(*p!='\0'){ if(*p=='=')p++; mode_name=p; }
			else mode_name=argv[++i];
		}
		else if(strncmp(p,"-enum",5)==0){
			p+=5;
			if(*p!='\0'){ if(*p=='=')p++; enum_name=p; }
			else enum_name=argv[++i];
		}
		else{
			PrintMessage("Error: 不明な引数[%s]\n",AcpToUtf8(p).c_str());
			return 1;
		}
	}
	if(!in_file)  { PrintMessage("Error: 入力ファイルを指定してください\n\n"); return usage(); }
	if(!out_file) { PrintMessage("Error: 出力ファイルを指定してください\n\n"); return usage(); }
	if(!mode_name){ PrintMessage("Error: モードを指定してください\n\n");       return usage(); }


	//モード解釈
	EMode mode=MODE_INVALID;
	if(_stricmp(mode_name,"DEFINE")==0)mode=MODE_DEFINE;
	else if(_stricmp(mode_name,"ENUM")==0)mode=MODE_ENUM;
	else{
		PrintMessage("Error: 不明なモード[%s]です\n",AcpToUtf8(mode_name).c_str());
		return 2;
	}


	//ファイル更新時刻比較 (なんか、VSのカスタムビルドがうまくいかないので、ここで判定(汗) )
	struct _stat in_stat;
	struct _stat out_stat;
	if(-1==_stat(in_file, &in_stat ))goto next;
	if(-1==_stat(out_file,&out_stat))goto next;
	//入力ファイルが新しければ処理を続行する
	if(in_stat.st_mtime>out_stat.st_mtime)goto next;
	else{ PrintMessage("出力ファイルは最新です\n"); return 0; }


next:
	//ファイルオープン
	char in_file2[_MAX_PATH];
	sprintf_s(in_file2,_countof(in_file2),PREPROCESSOR,in_file);
	FILE* in=_popen(in_file2,"rt");               if(!in ){ PrintMessage("Error: 入力ファイルを開けません\n"); return 1; } //※プリプロセス済みストリーム
	FILE* out=NULL; fopen_s(&out,out_file,"wt");  if(!out){ PrintMessage("Error: 出力ファイルを開けません\n"); return 1; }



	//処理

	if(mode==MODE_DEFINE){
		fprintf(out,
			"#ifndef SAKURA_HEADERMAKE_98B26AB2_D5C9_4884_8D15_D1F3A2936253_H_\n"
			"#define SAKURA_HEADERMAKE_98B26AB2_D5C9_4884_8D15_D1F3A2936253_H_\n"
			"\n"
		);	// インクルードガードを挿入（define 用）
	}else if(mode==MODE_ENUM){
		fprintf(out,
			"#ifndef SAKURA_HEADERMAKE_2034D8F5_AE65_408D_9F53_D3DEA240C67BI_H_\n"
			"#define SAKURA_HEADERMAKE_2034D8F5_AE65_408D_9F53_D3DEA240C67BI_H_\n"
			"\n"
		);	// インクルードガードを挿入（enum 用）
	}else{
		; // 何も出力しない
	}

	char line[1024];
	fprintf(out,
		"//このファイルは HeaderMake により %s から生成されたファイルです。\n"
		"//直接編集しないでください。\n\n",
		GetFileTitlePointer(in_file)
	);
	if(mode==MODE_ENUM)fprintf(out,"enum %s{\n",enum_name); //enum開始
	while(NULL!=fgets(line,_countof(line),in))
	{
		// #無視(for MinGW)
		if('#' == line[0]){
			continue;
		}

		//改行除去
		{
			char* p=strrchr(line,'\n');
			if(p && *(p+1)=='\0')*p='\0';
		}

		//トークン抽出開始
		const char* p=line;
		const char* q;

		//ID文字列 -> id
		char id[256];
		while(*p && !is_token(*p))p++;
		q=p;
		while(*q && is_token(*q))q++;
		strncpy_s(id,_countof(id),p,q-p);
		id[q-p]='\0';
		p=q;

		//値 -> value
		char value[256];
		while(*p && !is_token(*p))p++;
		q=p;
		while(*q && is_token(*q))q++;
		strncpy_s(value,_countof(value),p,q-p);
		value[q-p]='\0';
		p=q;

		//出力
		if(*id && *value){
			if(mode==MODE_ENUM){
				fprintf(out,"\t%s = %s,\n",id,value);
			}
			else if(mode==MODE_DEFINE){
				fprintf(out,"#define %s %s\n",id,value);
			}else{
				; // mode が不正の場合は何も出力しない
			}
		}
	}

	if(mode==MODE_DEFINE){
		fprintf(out,
			"\n"
			"#endif /* SAKURA_HEADERMAKE_98B26AB2_D5C9_4884_8D15_D1F3A2936253_H_ */\n"
			"/*[EOF]*/\n"
		);	// インクルードガード終了（define 用）
	}else if(mode==MODE_ENUM){
		fprintf(out,
			"};\n"
			"\n"
			"#endif /* SAKURA_HEADERMAKE_2034D8F5_AE65_408D_9F53_D3DEA240C67BI_H_ */\n"
			"/*[EOF]*/\n"
		);	// インクルードガード終了（enum 用）
	}else{
		; // 何も出力しない
	}


	//後始末
	fclose(out);
	fclose(in);
	return 0;
}

