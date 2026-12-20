#include "GIAN.h"
#include <direct.h>
#include "Neo.h"

static constexpr wchar_t APP_CLASS[] = L"NEOGIAN";
static constexpr wchar_t APP_NAME[] = L"Neo Gian";


// プロトタイプ宣言 //
void XMain(void);
BOOL XInit(void);
void XCleanup(void);

long FAR PASCAL WndProc(HWND hWnd,UINT message,WPARAM wParam,LPARAM lParam);
static BOOL AppInit(HINSTANCE hInstance,int nCmdShow);
static void AppCleanup(void);

//void SaveSnapshot(HWND hWnd);


// グローバル変数 //
HWND	hWndMain;
BOOL	bIsActive;
BOOL	bMouseVisible;
DWORD	WaitTime;


int PASCAL WinMain(HINSTANCE hInstance,HINSTANCE hPrevInstance,LPSTR lpCmdLine,int nShowCmd)
{
	MSG			msg;
	HWND		old_gian;
	DWORD		tempdw;

	// 他のところで起動していたらそいつをRestoreする //
	if(old_gian=FindWindowW(APP_CLASS,NULL)){
		SetForegroundWindow(old_gian);
		SendMessageW(old_gian,WM_SYSCOMMAND,SC_RESTORE,0);
		return FALSE;
	}

	// Use the assets beside the binary, including from VS and relative launches.
    wchar_t path[MAX_PATH];
    DWORD length=GetModuleFileNameW(NULL,path,MAX_PATH);
    if(!length || length>=MAX_PATH) return FALSE;
    wchar_t* slash=wcsrchr(path,L'\\');
    if(!slash) return FALSE;
    slash[1]=0;
    if(!SetCurrentDirectoryW(path)) return FALSE;

    if(!AppInit(hInstance,nShowCmd)){
		return FALSE;
	}

	while(1){
		if(PeekMessageW(&msg,NULL,0,0,PM_NOREMOVE)){
			if(!GetMessageW(&msg,NULL,0,0)){
				return msg.wParam;
			}
			TranslateMessage(&msg);
			DispatchMessageW(&msg);
		}
		else if(bIsActive){
			// １フレーム進める //
			tempdw = timeGetTime();
			if(tempdw-WaitTime>=16 || ConfigDat.DrawMode==0){
				GameMain();
				WaitTime = tempdw;
			}
			//else Sleep(1);
		}
		else{
			WaitMessage();
		}
	}
}


long FAR PASCAL WndProc(HWND hWnd,UINT message,WPARAM wParam,LPARAM lParam)
{
	PAINTSTRUCT		ps;
	HDC				hdc;
	static	BOOL	ExitFlag = FALSE;

	switch(message){
		case WM_ACTIVATEAPP:
			bIsActive = (BOOL)wParam;
			if(bIsActive){
				bMouseVisible = FALSE;
				if(NeoVisible()) NeoAudioFocus(true); else Mid_Play();
			}
			else{
				bMouseVisible = TRUE;
				if(NeoVisible()) NeoAudioFocus(false); else Mid_Stop();
			}
		break;

		case WM_ERASEBKGND:
		return 1;

		case WM_PAINT:
			hdc = BeginPaint(hWnd,&ps);
			EndPaint(hWnd,&ps);
			if(DxObj.Back && !IsIconic(hWnd)) GrpFlip();
		return 1;

		// IME 関連のメッセージは無視 //
		case WM_IME_CHAR:		case WM_IME_COMPOSITION:		case WM_IME_COMPOSITIONFULL:
		case WM_IME_CONTROL:	case WM_IME_ENDCOMPOSITION:		case WM_IME_KEYDOWN:
		case WM_IME_KEYUP:		case WM_IME_NOTIFY:				case WM_IME_SELECT:
		case WM_IME_SETCONTEXT:	case WM_IME_STARTCOMPOSITION:

		#if(WINVER >= 0x0500)
			case WM_IME_REQUEST:
		#endif

		return 1;

		case WM_DESTROY:
			PostQuitMessage(0);
		break;

		case WM_SYSCOMMAND:
			if((wParam & 0xFFF0) == SC_CLOSE){
				ExitFlag = TRUE;
				AppCleanup();
				MoveWindow(hWndMain,0,0,0,0,TRUE);
				ShowWindow(hWndMain,SW_HIDE);
				DestroyWindow(hWndMain);
				return 0;
			}
			// Let Windows handle title-bar dragging, minimize and restore.
        break;

        case WM_SYSKEYDOWN:
			if(ExitFlag) return 0;
		break;

		case WM_KEYDOWN:
		/*	switch(wParam){
				case(VK_ESCAPE):
					DestroyWindow(hWnd);
				break;
			}*/
		return 0;

		default:
		break;
	}

	return DefWindowProcW(hWnd,message,wParam,lParam);
}

static BOOL AppInit(HINSTANCE hInstance,int nCmdShow)
{
	SetProcessDPIAware();
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hIcon = LoadIconW(hInstance, MAKEINTRESOURCEW(101));
    wc.hIconSm = (HICON)LoadImageW(hInstance, MAKEINTRESOURCEW(101), IMAGE_ICON,
        GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_SHARED);
    wc.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512));
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszClassName = APP_CLASS;
    if(!RegisterClassExW(&wc)) return FALSE;

    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT bounds = {0, 0, 640, 480};
    if(!AdjustWindowRect(&bounds, style, FALSE)) return FALSE;
    hWndMain = CreateWindowExW(0, APP_CLASS, APP_NAME, style | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT, bounds.right - bounds.left,
        bounds.bottom - bounds.top, NULL, NULL, hInstance, NULL);
    if(!hWndMain) return FALSE;
    SendMessageW(hWndMain, WM_SETICON, ICON_BIG, (LPARAM)wc.hIcon);
    SendMessageW(hWndMain, WM_SETICON, ICON_SMALL,
        (LPARAM)(wc.hIconSm ? wc.hIconSm : wc.hIcon));
    ShowWindow(hWndMain, SW_SHOWNORMAL);
    UpdateWindow(hWndMain);

    DebugSetup("ErrLOG2.txt");
	ErrSetup();

	// キーボード(JoyPad)入力を受け付ける //
	Key_Start(hInstance,hWndMain);

	try{
		if(!GrpEnum(hWndMain))	throw(FALSE);
		if(!XInit())			throw(FALSE);		// コンフィグ依存の初期化処理
	}
	catch(BOOL flag){
		DestroyWindow(hWndMain);
		return flag;
	}

	return TRUE;
}

static void AppCleanup(void)
{
	XCleanup();

	GrpCleanup();
	SndCleanup();
	if(NeoVisible()) NeoPlayTrack(-1);
	Mid_Stop();
	Mid_End();
	Key_End();

	
	ErrCleanup();
}

BOOL XInit(void)
{
	XDDRAWENUM		*pXDD;

	// コンフィグをロードする //
	ConfigLoad();
	ConfigDat.BitDepth = 8;

	Key_PadConfig2(ConfigDat.PadTama,   KEY_TAMA);
	Key_PadConfig2(ConfigDat.PadBomb,   KEY_BOMB);
	Key_PadConfig2(ConfigDat.PadShift,  KEY_SHIFT);
	Key_PadConfig2(ConfigDat.PadCancel, KEY_ESC);

	// グラフィックの初期化 //
	pXDD = &DxEnum[ConfigDat.DeviceID];
	if(!GrpInit(pXDD->lpDDGuid,pXDD->D3D,ConfigDat.BitDepth)) return FALSE;
	InitSurface();
	InitFonts();
	GrpSetRestoreHook(SEffectRestore);

	// サウンドの初期化 //
	if(ConfigDat.SoundFlags&SNDF_WAVE_ENABLE){
		// 何らかの理由で使用できなければ、Disable とする //
		if(!SndInit(hWndMain)) ConfigDat.SoundFlags &= (~SNDF_WAVE_ENABLE);
		else if(!LoadSound()){
			ConfigDat.SoundFlags &= (~SNDF_WAVE_ENABLE);
			SndCleanup();
		}
	}

	// ＭＩＤＩの初期化 //
	// MIDFN_MIDLOOP を使用すべきか //
	if(ConfigDat.SoundFlags&SNDF_MIDI_ENABLE){
		if(!Mid_Start(MIDFN_CALLBACK,MIDPL_NORM))
			ConfigDat.SoundFlags &= (~SNDF_MIDI_ENABLE);
	}

	if(!GameInit()) return FALSE;		// 各種初期化
	//if(!GameExit()) return FALSE;		// タイトルへ
	//if(!EndingInit()) return FALSE;
	if(strstr(GetCommandLineA(), "--classic")) {
        if(!SProjectInit()) return FALSE;
    } else NeoTitle();

	GrpSetCaptureFilename("秋霜");

	return TRUE;
}

void XCleanup(void)
{
	CleanupFont();
	CleanupLens();
	ConfigSave();
}
