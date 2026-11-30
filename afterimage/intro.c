#include <windows.h>
#include <mmsystem.h>
#include <GL/gl.h>
#include "score.c"
#include "shader.h"
#define PROC(ret,name,params) typedef ret(APIENTRY *T##name)params; T##name name=(T##name)wglGetProcAddress(#name);if(!name)goto bad
static LRESULT CALLBACK events(HWND w,UINT m,WPARAM k,LPARAM l){
 if(m==WM_CLOSE||(m==WM_KEYDOWN&&k==VK_ESCAPE)){PostQuitMessage(0);return 0;}
 return DefWindowProcA(w,m,k,l);
}
static WAVEHDR hdr;
void start(void){
 HINSTANCE instance=GetModuleHandleA(0);WNDCLASSA wc={0};wc.style=CS_OWNDC;wc.lpfnWndProc=events;wc.hInstance=instance;wc.lpszClassName="AFTERIMAGE";RegisterClassA(&wc);
 HWND w=CreateWindowA(wc.lpszClassName,"AFTERIMAGE / 32K",WS_POPUP,0,0,GetSystemMetrics(0),GetSystemMetrics(1),0,0,instance,0);
 HDC dc=GetDC(w);PIXELFORMATDESCRIPTOR pf={sizeof(pf),1,PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER,PFD_TYPE_RGBA,32};
 if(!SetPixelFormat(dc,ChoosePixelFormat(dc,&pf),&pf)||!wglMakeCurrent(dc,wglCreateContext(dc)))goto bad;
 PROC(GLuint,glCreateShader,(GLenum));PROC(void,glShaderSource,(GLuint,int,const char**,const int*));PROC(void,glCompileShader,(GLuint));PROC(GLuint,glCreateProgram,(void));PROC(void,glAttachShader,(GLuint,GLuint));PROC(void,glLinkProgram,(GLuint));PROC(void,glGetProgramiv,(GLuint,GLenum,int*));PROC(void,glUseProgram,(GLuint));PROC(int,glGetUniformLocation,(GLuint,const char*));PROC(void,glUniform1f,(int,float));PROC(void,glUniform2f,(int,float,float));
 GLuint sh=glCreateShader(0x8B30),pg=glCreateProgram();const char *src=shader;glShaderSource(sh,1,&src,0);glCompileShader(sh);glAttachShader(pg,sh);glLinkProgram(pg);int ok=0;glGetProgramiv(pg,0x8B82,&ok);if(!ok)goto bad;glUseProgram(pg);
 int clockLoc=glGetUniformLocation(pg,"beat"),sizeLoc=glGetUniformLocation(pg,"res");
 compose(); WAVEFORMATEX fmt={WAVE_FORMAT_PCM,2,RATE,RATE*4,4,16,0};HWAVEOUT audio;
 if(waveOutOpen(&audio,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL))goto audioerr;
 hdr.lpData=(LPSTR)pcm;hdr.dwBufferLength=sizeof(pcm);if(waveOutPrepareHeader(audio,&hdr,sizeof(hdr)))goto audioerr;
 ShowWindow(w,SW_SHOW);ShowCursor(FALSE);if(waveOutWrite(audio,&hdr,sizeof(hdr)))goto audioerr;
 DWORD begin=timeGetTime();MSG msg;while(!(hdr.dwFlags&WHDR_DONE)){
 while(PeekMessageA(&msg,0,0,0,PM_REMOVE)){if(msg.message==WM_QUIT)goto done;TranslateMessage(&msg);DispatchMessageA(&msg);}
 RECT r;GetClientRect(w,&r);glViewport(0,0,r.right,r.bottom);glUniform2f(sizeLoc,r.right,r.bottom);glUniform1f(clockLoc,(timeGetTime()-begin)*.002f);glRectf(-1,-1,1,1);SwapBuffers(dc);
 }done:waveOutReset(audio);waveOutUnprepareHeader(audio,&hdr,sizeof(hdr));waveOutClose(audio);ExitProcess(0);
 bad:MessageBoxA(0,"An OpenGL 2.1 compatibility driver is required.","Afterimage",MB_OK);ExitProcess(1);
 audioerr:MessageBoxA(0,"Could not start stereo audio playback.","Afterimage",MB_OK);ExitProcess(2);
}
unsigned long _tls_index;
