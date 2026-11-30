#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include "score.c"
#include "render.c"

static WAVEHDR song;
static LRESULT CALLBACK events(HWND window, UINT message, WPARAM key, LPARAM data){
    if(message==WM_CLOSE || (message==WM_KEYDOWN && key==VK_ESCAPE)){
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window,message,key,data);
}

void start(void){
    HINSTANCE app=GetModuleHandleW(NULL);
    WNDCLASSW cls={0};
    cls.lpfnWndProc=events;
    cls.hInstance=app;
    cls.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);
    cls.lpszClassName=L"Afterimage32";
    SetProcessDPIAware();
    if(!RegisterClassW(&cls))ExitProcess(1);
    HWND window=CreateWindowExW(0,cls.lpszClassName,L"Afterimage",WS_POPUP,
        0,0,GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN),
        NULL,NULL,app,NULL);
    if(!window)ExitProcess(1);
    HDC dc=GetDC(window);
    BITMAPINFO dib={0};
    dib.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    dib.bmiHeader.biWidth=W;
    dib.bmiHeader.biHeight=-H;
    dib.bmiHeader.biPlanes=1;
    dib.bmiHeader.biBitCount=32;
    dib.bmiHeader.biCompression=BI_RGB;
    SetStretchBltMode(dc,COLORONCOLOR);

    init_render();
    compose();
    HWAVEOUT audio=NULL;
    WAVEFORMATEX fmt={WAVE_FORMAT_PCM,2,RATE,RATE*4,4,16,0};
    if(waveOutOpen(&audio,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR)
        goto audio_failure;
    song.lpData=(LPSTR)pcm;
    song.dwBufferLength=sizeof(pcm);
    if(waveOutPrepareHeader(audio,&song,sizeof(song))!=MMSYSERR_NOERROR)goto audio_failure;
    ShowWindow(window,SW_SHOW);
    ShowCursor(FALSE);
    if(waveOutWrite(audio,&song,sizeof(song))!=MMSYSERR_NOERROR)goto audio_failure;
    DWORD started=timeGetTime();
    while(!(song.dwFlags&WHDR_DONE)){
        MSG message;
        while(PeekMessageW(&message,NULL,0,0,PM_REMOVE)){
            if(message.message==WM_QUIT)goto finished;
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        MMTIME pos={0};
        pos.wType=TIME_SAMPLES;
        double seconds=(timeGetTime()-started)*.001;
        if(waveOutGetPosition(audio,&pos,sizeof(pos))==MMSYSERR_NOERROR){
            if(pos.wType==TIME_SAMPLES)seconds=pos.u.sample/(double)RATE;
            else if(pos.wType==TIME_BYTES)seconds=pos.u.cb/(double)(4*RATE);
            else if(pos.wType==TIME_MS)seconds=pos.u.ms*.001;
        }
        render(seconds);
        RECT bounds;
        GetClientRect(window,&bounds);
        int width=bounds.right,height=width*H/W;
        if(height>bounds.bottom){height=bounds.bottom;width=height*W/H;}
        StretchDIBits(dc,(bounds.right-width)/2,(bounds.bottom-height)/2,width,height,
            0,0,W,H,pixels,&dib,DIB_RGB_COLORS,SRCCOPY);
        Sleep(1);
    }
finished:
    waveOutReset(audio);
    waveOutUnprepareHeader(audio,&song,sizeof(song));
    waveOutClose(audio);
    ReleaseDC(window,dc);
    ExitProcess(0);
audio_failure:
    MessageBoxW(window,L"Could not start stereo audio playback.",L"Afterimage",MB_OK);
    ExitProcess(2);
}
unsigned long _tls_index;
