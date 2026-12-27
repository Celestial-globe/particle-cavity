// 粒子の空洞 - 軽量デスクトップ壁紙ランタイム (Win32 + Direct3D 11 のみ)
#define UNICODE
#define _UNICODE
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <shellapi.h>
#include <d3d11_1.h>
#include <dxgi1_4.h>
#include <dcomp.h>
#include <stdarg.h>
#include <psapi.h>
#include <wtsapi32.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <initializer_list>
#include <algorithm>
using std::min;using std::max;
#include "bytecode.h"
#ifndef WS_EX_NOREDIRECTIONBITMAP
#define WS_EX_NOREDIRECTIONBITMAP 0x00200000L
#endif
#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 2
#endif
#define REL(p) do{if(p){(p)->Release();(p)=0;}}while(0)

struct Cfg{float count,speed,expo,keep,warp,hole,zoom,gravity,shape,fps,height,monitor,covered,battery,method,lowmem,compact,scene,palette,cycle,lang,audio;} S;
#include "strings_en.h"
static bool english(){return S.lang==2||(S.lang==0&&PRIMARYLANGID(GetUserDefaultUILanguage())!=LANG_JAPANESE);}
static const wchar_t*tr(const wchar_t*j){if(english())for(auto&e:EN)if(!wcscmp(e[0],j))return e[1];return j;}
static void add(HMENU m,UINT f,UINT_PTR id,const wchar_t*t){AppendMenuW(m,f,id,t?tr(t):0);}
struct Key{const wchar_t*k;float Cfg::*m;float def,lo,hi;const wchar_t*note;};
static const Key K[]={
 {L"particles",&Cfg::count,200,10,2000,L"粒子数 (万)"},{L"fps",&Cfg::fps,30,5,240,L"1秒あたりの描画回数"},
 {L"height",&Cfg::height,1440,240,4320,L"描画する短辺の画素数の上限。下げるとVRAMとGPU負荷が減る"},
 {L"speed",&Cfg::speed,1,0,4,L"速さ"},{L"brightness",&Cfg::expo,1,.2f,4,L"明るさ"},{L"trails",&Cfg::keep,60,0,97,L"残像 (%)"},
 {L"distortion",&Cfg::warp,1,0,2.5f,L"ゆがみ"},{L"cavity",&Cfg::hole,1,.6f,1.25f,L"空洞の大きさ"},{L"zoom",&Cfg::zoom,1,.5f,8,L"拡大"},
 {L"gravity",&Cfg::gravity,.7f,0,1.2f,L"マウスの重力"},{L"shape",&Cfg::shape,4,1,9999,L"形の番号"},
 {L"monitor",&Cfg::monitor,0,0,15,L"表示するモニター (0=メイン, 1から順番)"},
 {L"pause_covered",&Cfg::covered,1,0,1,L"全画面や最大化のウィンドウで隠れたら止める (1=はい)"},{L"pause_battery",&Cfg::battery,0,0,1,L"バッテリー駆動中は止める (1=はい)"},
 {L"method",&Cfg::method,0,0,4,L"表示方式 (0=自動, 1=DirectComposition, 2=レイヤーウィンドウ, 3=WorkerWの子, 4=従来方式)"},
 {L"lowmem",&Cfg::lowmem,1,0,1,L"ドライバーの補助スレッドを止めてRAMを減らす (1=はい)"},
 {L"compact",&Cfg::compact,0,0,1,L"積算用の画像を半分の容量にする (1=はい)。粒子が多いと色や明るさが少し変わる"},
 {L"scene",&Cfg::scene,0,0,8,L"プロファイル (0=空洞共振 1=事象の地平線 2=網の回廊 3=年輪の繊維 4=黒い太陽 5=火の輪 6=天球儀 7=フラクタルの炎 8=奇妙なアトラクター)"},
 {L"palette",&Cfg::palette,0,0,8,L"配色 (0=プロファイルの標準 1=金と紫 2=氷 3=火 4=白黒 5=翡翠 6=桜 7=深海 8=ネオン)"},
 {L"cycle",&Cfg::cycle,0,0,1440,L"この分数ごとにプロファイルと形を自動で変える (0=変えない)"},
 {L"language",&Cfg::lang,0,0,2,L"言語 (0=自動 1=日本語 2=English)"},
 {L"audio",&Cfg::audio,0,0,2,L"PCで鳴っている音への反応の強さ (0=反応しない, 1=標準, 2=強い)"}};
static const int NK=sizeof K/sizeof*K;
static wchar_t gExe[MAX_PATH],gIni[MAX_PATH];
static FILETIME gStamp;

static void saveCfg(){
  FILE*f=_wfopen(gIni,L"wb");if(!f)return;const wchar_t bom=0xFEFF;fwrite(&bom,2,1,f);wchar_t b[512];
  int n=swprintf(b,512,L"%ls",tr(L"; 粒子の空洞 設定。保存すると動作中でもすぐ反映されます\r\n[settings]\r\n"));fwrite(b,2,n,f);
  for(int i=0;i<NK;i++){n=swprintf(b,512,L"; %ls\r\n%ls=%g\r\n",tr(K[i].note),K[i].k,(double)(S.*K[i].m));fwrite(b,2,n,f);}
  fclose(f);
}
// 診断ログ。起動ごとに書き直す
static wchar_t gLog[MAX_PATH];
static void logf(const wchar_t*f,...){wchar_t w[1024];va_list a;va_start(a,f);int n=_vsnwprintf(w,1022,tr(f),a);va_end(a);if(n<0)n=1022;w[n]=0;wcscat(w,L"\n");
  char u[3072];n=WideCharToMultiByte(CP_UTF8,0,w,-1,u,sizeof u,0,0);FILE*o=_wfopen(gLog,L"ab");if(o){fwrite(u,1,n>0?n-1:0,o);fclose(o);}}
static bool iniChanged(){WIN32_FILE_ATTRIBUTE_DATA a;if(!GetFileAttributesExW(gIni,GetFileExInfoStandard,&a))return false;
  if(!CompareFileTime(&a.ftLastWriteTime,&gStamp))return false;gStamp=a.ftLastWriteTime;return true;}
static void loadCfg(){
  for(int i=0;i<NK;i++){wchar_t b[64]=L"";GetPrivateProfileStringW(L"settings",K[i].k,L"",b,64,gIni);wchar_t*e;double v=wcstod(b,&e);
    if(e==b||!(v==v))v=K[i].def;S.*K[i].m=(float)fmin(fmax(v,K[i].lo),K[i].hi);}
}

// ---- プロファイルと配色 ----
static const wchar_t*const Scenes[]={L"空洞共振",L"事象の地平線",L"網の回廊",L"年輪の繊維",L"黒い太陽",L"火の輪",L"天球儀",L"フラクタルの炎",L"奇妙なアトラクター"};
static const wchar_t*const Pals[]={L"プロファイルの標準",L"金と紫",L"氷",L"火",L"白黒",L"翡翠",L"桜",L"深海",L"ネオン"};
static const struct{const BYTE*p;SIZE_T n;}VS[]={{scene0_,sizeof scene0_},{scene1_,sizeof scene1_},{scene2_,sizeof scene2_},{scene3_,sizeof scene3_},{scene4_,sizeof scene4_},{scene5_,sizeof scene5_},{scene6_,sizeof scene6_},{scene7_,sizeof scene7_},{scene8_,sizeof scene8_}};
static const int NS=9;static int gScene=-1;
// 0番はプロファイル別の標準。各配色は 主役 / 明部 / 脇役 の3色
static const float PalDef[NS][3][3]={{{1,.50f,.36f},{.96f,.98f,1},{.16f,.70f,.78f}},{{1,.62f,.28f},{1,.96f,.90f},{.62f,.74f,1}},{{1,.80f,.50f},{.90f,.97f,1},{.32f,.62f,.86f}},{{1,.42f,.14f},{.86f,.95f,.42f},{.16f,.80f,.72f}},
 {{.85f,.85f,.88f},{1,1,1},{.62f,.66f,.74f}},{{1,.52f,.13f},{1,.93f,.78f},{.72f,.30f,.12f}},{{.95f,.70f,.36f},{1,.93f,.82f},{.70f,.62f,.54f}},{{1,.60f,.22f},{1,.92f,.78f},{.40f,.52f,.72f}},{{1,.56f,.36f},{1,.95f,.92f},{.36f,.50f,1}}};
static const float Pal[8][3][3]={{{1,.64f,.19f},{1,.97f,.93f},{.53f,.47f,1}},{{.55f,.86f,1},{.95f,.99f,1},{.25f,.45f,.95f}},{{1,.38f,.07f},{1,.88f,.60f},{.80f,.12f,.08f}},{{.80f,.80f,.80f},{1,1,1},{.55f,.55f,.55f}},
 {{.95f,.85f,.45f},{.90f,1,.94f},{.12f,.72f,.50f}},{{1,.52f,.66f},{1,.95f,.96f},{.62f,.45f,.80f}},{{.10f,.70f,.72f},{.80f,.97f,1},{.10f,.25f,.75f}},{{1,.20f,.62f},{.98f,.96f,1},{.10f,.85f,1}}};
#include "audio.h"
// ---- 描画 ----
struct CB{float res[2],ptr[2],time,zoom,warp,hole,seed,pull,gain,add,aud[4],aux[4],col[3][4],hist[32];};
static HWND gWnd,gCtl;static int gW,gH;
static int gMethod;static UINT gBuffers=1;static ID3D11Device*dev;static IDCompositionDevice*dcDev;static IDCompositionTarget*dcTgt;static IDCompositionVisual*dcVis;static ID3D11DeviceContext*cx;static IDXGISwapChain*sc;static IDXGIAdapter3*ad3;
static ID3D11RenderTargetView*rtBack,*rtAcc;static ID3D11ShaderResourceView*srAcc;
static ID3D11VertexShader*vsP,*vsF;static ID3D11PixelShader*psP,*psZ,*psS;
static ID3D11Buffer*cb;static ID3D11BlendState*blAdd,*blFade;static ID3D11RasterizerState*rs;

static void die(const wchar_t*m,HRESULT h){wchar_t b[512];swprintf(b,512,L"%ls (0x%08lX)",tr(m),(unsigned long)h);fwprintf(stderr,L"%ls\n",b);logf(L"エラー: %ls",b);
  if(!wcsstr(GetCommandLineW(),L"--shot"))MessageBoxW(0,b,tr(L"粒子の空洞"),MB_ICONERROR);ExitProcess(1);}
#define CK(e,m) do{HRESULT h_=(e);if(FAILED(h_))die(m,h_);}while(0)

static void memory(double&ram,double&vram){PROCESS_MEMORY_COUNTERS_EX p={sizeof p};GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&p,sizeof p);ram=p.PrivateUsage/1048576.;
  DXGI_QUERY_VIDEO_MEMORY_INFO v={};if(ad3)ad3->QueryVideoMemoryInfo(0,DXGI_MEMORY_SEGMENT_GROUP_LOCAL,&v);vram=v.CurrentUsage/1048576.;}
static void logMem(const wchar_t*at){double r=0,v=0;memory(r,v);logf(L"メモリ [%ls] RAM %.1fMB / VRAM %.1fMB",tr(at),r,v);}
// 方式1: DWMが直接合成する。描画面を持たない新しいProgmanの下でも表示される
static bool composition(IDXGIDevice*xd,IDXGIFactory*f){
  typedef HRESULT(WINAPI*Fn)(IDXGIDevice*,REFIID,void**);HMODULE m=LoadLibraryExW(L"dcomp.dll",0,LOAD_LIBRARY_SEARCH_SYSTEM32);Fn fn=m?(Fn)(void*)GetProcAddress(m,"DCompositionCreateDevice"):0;
  IDXGIFactory2*f2=0;IDXGISwapChain1*s1=0;IDXGISwapChain2*s2=0;HRESULT h=fn?S_OK:E_NOTIMPL;const wchar_t*at=L"dcomp.dll";
  DXGI_SWAP_CHAIN_DESC1 d={};d.Width=gW;d.Height=gH;d.Format=DXGI_FORMAT_R8G8B8A8_UNORM;d.SampleDesc.Count=1;d.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;d.BufferCount=2;
  d.Scaling=DXGI_SCALING_STRETCH;d.SwapEffect=DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;d.AlphaMode=DXGI_ALPHA_MODE_IGNORE;
#define TRY(e) if(SUCCEEDED(h)){at=L ## #e;h=e;}
  TRY(f->QueryInterface(__uuidof(IDXGIFactory2),(void**)&f2))
  TRY(f2->CreateSwapChainForComposition(dev,&d,0,&s1))
  TRY(fn(xd,__uuidof(IDCompositionDevice),(void**)&dcDev))
  TRY(dcDev->CreateTargetForHwnd(gWnd,TRUE,&dcTgt))
  TRY(dcDev->CreateVisual(&dcVis))
  TRY(dcVis->SetContent(s1))
  TRY(dcTgt->SetRoot(dcVis))
  TRY(dcDev->Commit())
#undef TRY
  logf(L"DirectComposition: 0x%08lX (%ls)",(unsigned long)h,at);
  if(SUCCEEDED(h)){sc=s1;gBuffers=2;if(SUCCEEDED(s1->QueryInterface(__uuidof(IDXGISwapChain2),(void**)&s2)))s2->Release();}
  else{REL(dcVis);REL(dcTgt);REL(dcDev);REL(s1);}
  REL(f2);return SUCCEEDED(h);
}
static bool initGpu(){
  D3D_FEATURE_LEVEL fl[]={D3D_FEATURE_LEVEL_11_0,D3D_FEATURE_LEVEL_10_1,D3D_FEATURE_LEVEL_10_0};
  logMem(L"開始前");const UINT FL=D3D11_CREATE_DEVICE_SINGLETHREADED|(S.lowmem?D3D11_CREATE_DEVICE_PREVENT_INTERNAL_THREADING_OPTIMIZATIONS:0);
  HRESULT h=D3D11CreateDevice(0,D3D_DRIVER_TYPE_HARDWARE,0,FL|D3D11_CREATE_DEVICE_BGRA_SUPPORT,fl,3,D3D11_SDK_VERSION,&dev,0,&cx);
  if(FAILED(h))h=D3D11CreateDevice(0,D3D_DRIVER_TYPE_HARDWARE,0,FL,fl,3,D3D11_SDK_VERSION,&dev,0,&cx);
  CK(h,L"Direct3D 11を開始できません");
  IDXGIDevice*xd=0;IDXGIAdapter*a=0;IDXGIFactory*f=0;CK(dev->QueryInterface(__uuidof(IDXGIDevice),(void**)&xd),L"DXGI");CK(xd->GetAdapter(&a),L"DXGI");CK(a->GetParent(__uuidof(IDXGIFactory),(void**)&f),L"DXGI");
  a->QueryInterface(__uuidof(IDXGIAdapter3),(void**)&ad3);DXGI_ADAPTER_DESC ad;if(SUCCEEDED(a->GetDesc(&ad)))logf(L"GPU: %ls",ad.Description);logMem(L"D3D11の初期化後");
  if(gMethod==1&&!composition(xd,f)){logf(L"DirectCompositionを使えないので方式2に切り替えます");gMethod=2;return false;}
  if(gMethod!=1){DXGI_SWAP_CHAIN_DESC d={};d.BufferDesc.Width=gW;d.BufferDesc.Height=gH;d.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;d.SampleDesc.Count=1;
    d.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;d.BufferCount=1;d.OutputWindow=gWnd;d.Windowed=TRUE;d.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
    CK(f->CreateSwapChain(dev,&d,&sc),L"スワップチェーン");f->MakeWindowAssociation(gWnd,DXGI_MWA_NO_ALT_ENTER|DXGI_MWA_NO_WINDOW_CHANGES);}
  REL(f);REL(a);REL(xd);
  // シェーダーは変換済みのバイトコードを使うので、実行時にコンパイラーを読み込まない
  CK(dev->CreateVertexShader(vsFull_,sizeof vsFull_,0,&vsF),L"頂点シェーダー");
  CK(dev->CreatePixelShader(psPoint_,sizeof psPoint_,0,&psP),L"画素シェーダー");CK(dev->CreatePixelShader(psZero_,sizeof psZero_,0,&psZ),L"画素シェーダー");CK(dev->CreatePixelShader(psShow_,sizeof psShow_,0,&psS),L"画素シェーダー");
  D3D11_BUFFER_DESC bd={sizeof(CB),D3D11_USAGE_DEFAULT,D3D11_BIND_CONSTANT_BUFFER};CK(dev->CreateBuffer(&bd,0,&cb),L"定数バッファー");
  D3D11_BLEND_DESC b={};auto&r=b.RenderTarget[0];r.BlendEnable=TRUE;r.BlendOp=r.BlendOpAlpha=D3D11_BLEND_OP_ADD;r.RenderTargetWriteMask=15;
  r.SrcBlend=r.DestBlend=r.SrcBlendAlpha=r.DestBlendAlpha=D3D11_BLEND_ONE;CK(dev->CreateBlendState(&b,&blAdd),L"合成設定");
  r.SrcBlend=r.SrcBlendAlpha=D3D11_BLEND_ZERO;r.DestBlend=r.DestBlendAlpha=D3D11_BLEND_BLEND_FACTOR;CK(dev->CreateBlendState(&b,&blFade),L"合成設定");
  D3D11_RASTERIZER_DESC rd={D3D11_FILL_SOLID,D3D11_CULL_NONE};rd.DepthClipEnable=TRUE;dev->CreateRasterizerState(&rd,&rs);logMem(L"シェーダー作成後");return true;
}
static void initTargets(){
  cx->OMSetRenderTargets(0,0,0);REL(rtBack);REL(rtAcc);REL(srAcc);cx->Flush();
  CK(sc->ResizeBuffers(gBuffers,gW,gH,DXGI_FORMAT_R8G8B8A8_UNORM,0),L"画面バッファー");
  if(gBuffers==2){IDXGISwapChain2*s2=0;RECT r;GetClientRect(gWnd,&r);if(SUCCEEDED(sc->QueryInterface(__uuidof(IDXGISwapChain2),(void**)&s2))){ // 縮小して描いたときは引き伸ばす
    DXGI_MATRIX_3X2_F m={(float)r.right/gW,0,0,(float)r.bottom/gH,0,0};HRESULT h=s2->SetMatrixTransform(&m);logf(L"拡大率 %.3f x %.3f: 0x%08lX",m._11,m._22,(unsigned long)h);s2->Release();}}
  ID3D11Texture2D*t=0;CK(sc->GetBuffer(0,__uuidof(ID3D11Texture2D),(void**)&t),L"画面バッファー");CK(dev->CreateRenderTargetView(t,0,&rtBack),L"画面バッファー");t->Release();
  D3D11_TEXTURE2D_DESC d={};d.Width=gW;d.Height=gH;d.MipLevels=d.ArraySize=1;d.Format=S.compact?DXGI_FORMAT_R11G11B10_FLOAT:DXGI_FORMAT_R16G16B16A16_FLOAT;d.SampleDesc.Count=1;d.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
  CK(dev->CreateTexture2D(&d,0,&t),L"積算テクスチャ");CK(dev->CreateRenderTargetView(t,0,&rtAcc),L"積算テクスチャ");CK(dev->CreateShaderResourceView(t,0,&srAcc),L"積算テクスチャ");t->Release();
  const float z[4]={};cx->ClearRenderTargetView(rtAcc,z);
  D3D11_VIEWPORT v={0,0,(float)gW,(float)gH,0,1};cx->RSSetViewports(1,&v);cx->RSSetState(rs);
  cx->VSSetConstantBuffers(0,1,&cb);cx->PSSetConstantBuffers(0,1,&cb);cx->IASetInputLayout(0);
}
static void useScene(){ // 使うシェーダーだけを持つ
  int n=(int)S.scene;if(n==gScene)return;REL(vsP);CK(dev->CreateVertexShader(VS[n].p,VS[n].n,0,&vsP),L"頂点シェーダー");gScene=n;const float z[4]={};if(rtAcc)cx->ClearRenderTargetView(rtAcc,z);
}
static HRESULT draw(double t,UINT N,float px,float py,float pull,bool present=true){
  CB c={};c.res[0]=(float)gW;c.res[1]=(float)gH;c.ptr[0]=px;c.ptr[1]=py;c.time=(float)t;c.zoom=S.zoom;c.warp=S.warp;c.hole=S.hole;c.seed=floorf(S.shape);c.pull=pull;
  float m=(float)min(gW,gH),keep=S.keep/100;c.gain=S.expo*1.25f*m*m/(N*S.zoom*S.zoom);c.add=1-keep;useScene();
  if(S.audio>0){for(int i=0;i<4;i++)c.aud[i]=gAudio.band[i]*S.audio;c.aux[0]=gAudio.beat*S.audio;c.aux[3]=(float)((gAudio.last-gAudio.push)/.05);for(int i=0;i<32;i++)c.hist[i]=gAudio.hist[i]*S.audio;}
  for(int i=0;i<3;i++)for(int k=0;k<3;k++)c.col[i][k]=S.palette?Pal[(int)S.palette-1][i][k]:PalDef[gScene][i][k];
  cx->UpdateSubresource(cb,0,0,&c,0,0);
  ID3D11ShaderResourceView*no=0;cx->PSSetShaderResources(0,1,&no);cx->OMSetRenderTargets(1,&rtAcc,0);
  const float k[4]={keep,keep,keep,keep};                                   // 1枚のテクスチャを減衰させてから足す
  cx->OMSetBlendState(blFade,k,~0u);cx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);cx->VSSetShader(vsF,0,0);cx->PSSetShader(psZ,0,0);cx->Draw(3,0);
  cx->OMSetBlendState(blAdd,0,~0u);cx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);cx->VSSetShader(vsP,0,0);cx->PSSetShader(psP,0,0);
  for(UINT i=0;i<N;i+=1000000)cx->Draw(min(N-i,1000000u),i);
  cx->OMSetRenderTargets(1,&rtBack,0);cx->PSSetShaderResources(0,1,&srAcc);cx->OMSetBlendState(0,0,~0u);
  cx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);cx->VSSetShader(vsF,0,0);cx->PSSetShader(psS,0,0);cx->Draw(3,0);
  return present?sc->Present(0,0):S_OK;
}

// ---- デスクトップへの貼り付け ----
static RECT gMon;
static BOOL CALLBACK monCb(HMONITOR m,HDC,LPRECT r,LPARAM p){int*n=(int*)p;if(++n[0]==n[1])gMon=*r;return TRUE;}
static void findMonitor(){gMon={0,0,GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN)};int n[2]={0,(int)S.monitor};if(n[1])EnumDisplayMonitors(0,0,monCb,(LPARAM)n);}
struct Desk{HWND pm,def,host,worker;bool raised;};
static bool big(HWND h){RECT r;return GetWindowRect(h,&r)&&r.right-r.left>=640&&r.bottom-r.top>=400;} // エクスプローラーの小さな補助窓を除く
static BOOL CALLBACK hostCb(HWND h,LPARAM p){if(!FindWindowExW(h,0,L"SHELLDLL_DefView",0))return TRUE;*(HWND*)p=h;return FALSE;}
static Desk probe(){
  Desk d={};d.pm=FindWindowW(L"Progman",0);if(!d.pm)return d;d.raised=GetWindowLongPtrW(d.pm,GWL_EXSTYLE)&WS_EX_NOREDIRECTIONBITMAP;
  EnumWindows(hostCb,(LPARAM)&d.host);if(d.host)d.def=FindWindowExW(d.host,0,L"SHELLDLL_DefView",0);
  HWND w=0;while((w=FindWindowExW(d.pm,w,L"WorkerW",0)))if(big(w)){d.worker=w;break;}
  if(d.worker&&d.host==d.pm)d.raised=true;                      // 24H2以降: 壁紙のWorkerWがProgmanの子
  if(!d.worker&&!d.raised&&d.host){w=d.host;while((w=FindWindowExW(0,w,L"WorkerW",0)))if(big(w)&&IsWindowVisible(w)){d.worker=w;break;}}
  return d;
}
static BOOL CALLBACK treeCb(HWND h,LPARAM p){wchar_t c[64]=L"";GetClassNameW(h,c,64);if(!p&&wcscmp(c,L"Progman")&&wcscmp(c,L"WorkerW"))return TRUE;RECT r;GetWindowRect(h,&r);
  if(p&&GetAncestor(h,GA_PARENT)!=(HWND)p)return TRUE;
  logf(L"%ls%ls %p style=%08lX ex=%08lX (%ld,%ld)-(%ld,%ld)%ls",p?L"    ":L"  ",c,h,(long)GetWindowLongPtrW(h,GWL_STYLE),(long)GetWindowLongPtrW(h,GWL_EXSTYLE),r.left,r.top,r.right,r.bottom,h==gWnd?tr(L"  <- 粒子の空洞"):L"");
  if(!p)EnumChildWindows(h,treeCb,(LPARAM)h);return TRUE;}
static Desk gDesk;
static void prepare(){ // 層を作らせ、できあがるまで待ってから表示方式を決める
  Desk d={};for(int i=0;i<120&&!(d=probe()).def;i++)Sleep(500);if(!d.def)die(L"デスクトップが見つかりません",0);
  logf(L"起動時のデスクトップ:");EnumWindows(treeCb,0);
  if(!d.worker){DWORD_PTR r=0;LRESULT ok=SendMessageTimeoutW(d.pm,0x052C,0xD,1,SMTO_NORMAL,1000,&r);
    int i=0;for(;i<30;i++){d=probe();if(d.worker&&d.def)break;Sleep(100);}logf(L"層の作成を依頼: 応答=%d, 待ち=%dms, WorkerW=%p",(int)ok,i*100,d.worker);}
  gDesk=d;gMethod=(int)S.method;if(!gMethod)gMethod=d.raised?1:4;logf(L"構造=%ls, 設定=%d, 方式=%d",tr(d.raised?L"新 (24H2以降)":L"従来"),(int)S.method,gMethod);
}
static bool fixOrder(){ // 上から アイコン > 粒子の空洞 > 静止画の壁紙 の順を保つ
  if(GetAncestor(gWnd,GA_PARENT)!=gDesk.pm||GetAncestor(gDesk.def,GA_PARENT)!=gDesk.pm)return true;bool ok=true;const UINT F=SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE;
  bool seen=false;for(HWND h=GetWindow(gDesk.pm,GW_CHILD);h;h=GetWindow(h,GW_HWNDNEXT)){if(h==gWnd)break;if(h==gDesk.def)seen=true;else if(big(h))ok=false;}
  if(!seen||!ok){ok=false;SetWindowPos(gWnd,gDesk.def,0,0,0,0,F);HWND w=0,n=FindWindowExW(gDesk.pm,0,L"WorkerW",0);while((w=n)){n=FindWindowExW(gDesk.pm,w,L"WorkerW",0);if(big(w)){SetWindowPos(w,HWND_BOTTOM,0,0,0,0,F);break;}}}
  return ok;
}
static void attach(){
  bool below=gMethod<=2;HWND parent=below?gDesk.pm:gDesk.worker;if(!parent)parent=gDesk.pm;bool lay=gMethod==2||(gMethod==3&&gDesk.raised);
  SetWindowLongPtrW(gWnd,GWL_EXSTYLE,(GetWindowLongPtrW(gWnd,GWL_EXSTYLE)&~(LONG_PTR)WS_EX_LAYERED)|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_TRANSPARENT|(lay?WS_EX_LAYERED:0));
  if(lay){BOOL ok=SetLayeredWindowAttributes(gWnd,0,255,LWA_ALPHA);logf(L"レイヤー設定: %d (%lu)",ok,GetLastError());}
  SetWindowLongPtrW(gWnd,GWL_STYLE,WS_CHILD|WS_CLIPSIBLINGS);
  SetLastError(0);HWND o=SetParent(gWnd,parent);DWORD e=GetLastError();logf(L"貼り付け先 %p: 結果=%p (%lu)",parent,o,e);if(!o)die(L"デスクトップに貼り付けられません",e);
  POINT p={gMon.left,gMon.top};ScreenToClient(parent,&p);
  BOOL ok=SetWindowPos(gWnd,parent==gDesk.pm&&gDesk.host==gDesk.pm?gDesk.def:HWND_TOP,p.x,p.y,gMon.right-gMon.left,gMon.bottom-gMon.top,SWP_NOACTIVATE|SWP_SHOWWINDOW|SWP_FRAMECHANGED);
  if(!ok)logf(L"配置に失敗 (%lu)",GetLastError());fixOrder();
}
static bool covered(){
  if(!S.covered)return false;HWND f=GetForegroundWindow();if(!f||f==gCtl||f==gWnd)return false;wchar_t c[64]=L"";GetClassNameW(f,c,64);
  for(const wchar_t*x:{L"Progman",L"WorkerW",L"Shell_TrayWnd",L"Shell_SecondaryTrayWnd",L"XamlExplorerHostIslandWindow",L"ForegroundStaging"})if(!wcscmp(c,x))return false;
  if(IsIconic(f)||!IsWindowVisible(f))return false;
  if(IsZoomed(f)){MONITORINFO mi={sizeof mi};GetMonitorInfoW(MonitorFromWindow(f,MONITOR_DEFAULTTONEAREST),&mi);return EqualRect(&mi.rcMonitor,&gMon);}
  RECT r;GetWindowRect(f,&r);return r.left<=gMon.left&&r.top<=gMon.top&&r.right>=gMon.right&&r.bottom>=gMon.bottom;
}

// ---- 通知領域 ----
enum{WM_TRAY=WM_APP+1,ID_PAUSE=1,ID_NEXT,ID_CFG,ID_AUTO,ID_QUIT,ID_LOG,ID_M=20,ID_S=40,ID_P=60,ID_C=8000,ID_L=80,ID_A=90,ID_H=3000,ID_N=100,ID_F=200};
static const int Cs[]={0,5,15,60},Hs[]={720,1080,1440,2160},Ns[]={50,100,200,400},Fs[]={15,30,60};
static bool gPause,gLock,gRestart;static UINT gTaskbar;static NOTIFYICONDATAW nid;static HANDLE gMutex;
static const wchar_t RUN[]=L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",NAME[]=L"ParticleCavity";
static bool autoOn(){return RegGetValueW(HKEY_CURRENT_USER,RUN,NAME,RRF_RT_REG_SZ,0,0,0)==0;}
static int newShape(){return 1+(int)((GetTickCount()*2654435769u>>8)%9999);}
static void menu(){
  HMENU m=CreatePopupMenu(),n=CreatePopupMenu(),f=CreatePopupMenu();wchar_t b[64];
  for(int v:Ns){if(english())swprintf(b,64,L"%g million",v/100.);else swprintf(b,64,L"%d万",v);add(n,v==(int)S.count?MF_CHECKED:0,ID_N+v,b);}
  for(int v:Fs){swprintf(b,64,L"%d fps",v);add(f,v==(int)S.fps?MF_CHECKED:0,ID_F*10+v,b);}
  HMENU hm=CreatePopupMenu();for(int v:Hs){swprintf(b,64,L"%d",v);add(hm,v==(int)S.height?MF_CHECKED:0,ID_H+v,b);}
  add(m,MF_GRAYED,0,nid.szTip);add(m,MF_SEPARATOR,0,0);
  HMENU sm=CreatePopupMenu(),pm=CreatePopupMenu(),cm=CreatePopupMenu();
  for(int i=0;i<NS;i++)add(sm,i==(int)S.scene?MF_CHECKED:0,ID_S+i,Scenes[i]);for(int i=0;i<9;i++)add(pm,i==(int)S.palette?MF_CHECKED:0,ID_P+i,Pals[i]);
  for(int v:Cs){if(v)swprintf(b,64,tr(L"%d分ごと"),v);else wcscpy(b,L"変えない");add(cm,v==(int)S.cycle?MF_CHECKED:0,ID_C+v,b);}
  add(m,MF_POPUP,(UINT_PTR)sm,L"プロファイル");add(m,MF_POPUP,(UINT_PTR)pm,L"配色");add(m,MF_POPUP,(UINT_PTR)cm,L"自動で切り替え");
  HMENU am=CreatePopupMenu();static const wchar_t*const As[]={L"反応しない",L"標準",L"強い"};for(int i=0;i<3;i++)add(am,i==(int)S.audio?MF_CHECKED:0,ID_A+i,As[i]);add(m,MF_POPUP,(UINT_PTR)am,L"音に反応");
  add(m,gPause?MF_CHECKED:0,ID_PAUSE,L"一時停止");add(m,0,ID_NEXT,L"別の形");
  add(m,MF_POPUP,(UINT_PTR)n,L"粒子数");add(m,MF_POPUP,(UINT_PTR)f,L"フレームレート");add(m,MF_POPUP,(UINT_PTR)hm,L"解像度 (短辺)");
  HMENU me=CreatePopupMenu();static const wchar_t*const Ms[]={L"自動",L"1: DirectComposition",L"2: レイヤーウィンドウ",L"3: WorkerWの子",L"4: 従来方式"};
  for(int i=0;i<5;i++){swprintf(b,64,i?L"%ls":tr(L"%ls (現在は方式%d)"),tr(Ms[i]),gMethod);add(me,i==(int)S.method?MF_CHECKED:0,ID_M+i,b);}
  add(m,MF_POPUP,(UINT_PTR)me,L"表示方式 (壁紙が見えないとき)");add(m,0,ID_LOG,L"診断ログを開く");add(m,0,ID_CFG,L"設定ファイルを開く");add(m,autoOn()?MF_CHECKED:0,ID_AUTO,L"Windowsの起動時に開始");
  HMENU lm=CreatePopupMenu();static const wchar_t*const Ls[]={L"自動",L"日本語",L"English"};for(int i=0;i<3;i++)add(lm,i==(int)S.lang?MF_CHECKED:0,ID_L+i,Ls[i]);add(m,MF_POPUP,(UINT_PTR)lm,L"言語 / Language");
  add(m,MF_SEPARATOR,0,0);add(m,0,ID_QUIT,L"終了");
  POINT p;GetCursorPos(&p);SetForegroundWindow(gCtl);int id=TrackPopupMenu(m,TPM_RETURNCMD|TPM_RIGHTBUTTON,p.x,p.y,0,gCtl,0);DestroyMenu(m);
  bool save=false;
  if(id==ID_PAUSE)gPause=!gPause;
  else if(id==ID_NEXT){S.shape=(float)newShape();save=true;}
  else if(id==ID_CFG)ShellExecuteW(0,L"open",L"notepad.exe",gIni,0,SW_SHOW);
  else if(id==ID_LOG)ShellExecuteW(0,L"open",L"notepad.exe",gLog,0,SW_SHOW);
  else if(id>=ID_S&&id<ID_S+NS){S.scene=(float)(id-ID_S);save=true;}
  else if(id>=ID_A&&id<ID_A+3){S.audio=(float)(id-ID_A);save=true;}
  else if(id>=ID_L&&id<ID_L+3){S.lang=(float)(id-ID_L);save=true;}
  else if(id>=ID_P&&id<ID_P+9){S.palette=(float)(id-ID_P);save=true;}
  else if(id>=ID_C){S.cycle=(float)(id-ID_C);save=true;}
  else if(id>=ID_M&&id<ID_M+5){S.method=(float)(id-ID_M);save=gRestart=true;}
  else if(id==ID_AUTO){if(autoOn())RegDeleteKeyValueW(HKEY_CURRENT_USER,RUN,NAME);else{wchar_t q[MAX_PATH+4];swprintf(q,MAX_PATH+4,L"\"%ls\"",gExe);
    RegSetKeyValueW(HKEY_CURRENT_USER,RUN,NAME,REG_SZ,q,(DWORD)(wcslen(q)+1)*2);}}
  else if(id==ID_QUIT)PostQuitMessage(0);
  else if(id>ID_H){S.height=(float)(id-ID_H);save=true;}
  else if(id>ID_F*10){S.fps=(float)(id-ID_F*10);save=true;}
  else if(id>ID_N){S.count=(float)(id-ID_N);save=true;}
  if(save)saveCfg();
}
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
  if(h==gCtl){
    if(m==WM_TRAY&&(LOWORD(l)==WM_RBUTTONUP||LOWORD(l)==WM_LBUTTONUP))menu();
    else if(m==WM_WTSSESSION_CHANGE){if(w==WTS_SESSION_LOCK)gLock=true;else if(w==WTS_SESSION_UNLOCK)gLock=false;}
    else if(m==gTaskbar&&gTaskbar){gRestart=true;PostQuitMessage(0);} // エクスプローラーが再起動した
    else if(m==WM_CLOSE||m==WM_ENDSESSION)PostQuitMessage(0);
  }else if(m==WM_ERASEBKGND)return 1;else if(m==WM_PAINT){ValidateRect(h,0);return 0;}else if(m==WM_NCHITTEST)return HTTRANSPARENT;
  return DefWindowProcW(h,m,w,l);
}
static double now(){static LARGE_INTEGER f;if(!f.QuadPart)QueryPerformanceFrequency(&f);LARGE_INTEGER t;QueryPerformanceCounter(&t);return(double)t.QuadPart/f.QuadPart;}
static void sizeFor(int w,int h){double k=fmin(1,S.height/(double)min(w,h));gW=max(16,(int)(w*k));gH=max(16,(int)(h*k));}

static int shot(const wchar_t*path,int w,int h0,double at,float loud){ // 検証用: 数コマ描いてBMPに保存
  sizeFor(w,h0);gWnd=CreateWindowExW(0,L"PCav",L"",WS_POPUP,0,0,gW,gH,0,0,0,0);gMethod=2;initGpu();initTargets();if(loud>0){S.audio=1;gAudio.last=gAudio.push=0;for(int i=0;i<4;i++)gAudio.band[i]=loud*(1-.15f*i);gAudio.beat=loud*.7f;for(int i=0;i<32;i++)gAudio.hist[i]=loud*max(0.f,sinf(i*.75f));} // 音の模擬
  UINT N=(UINT)(S.count*1e4);
  double t0=now();for(int i=0;i<6;i++)draw(at+i*.002,N,0,0,0,i<5);
  ID3D11Texture2D*b=0,*r=0;sc->GetBuffer(0,__uuidof(ID3D11Texture2D),(void**)&b);D3D11_TEXTURE2D_DESC d;b->GetDesc(&d);d.Usage=D3D11_USAGE_STAGING;d.BindFlags=d.MiscFlags=0;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
  CK(dev->CreateTexture2D(&d,0,&r),L"読み出し");cx->CopyResource(r,b);D3D11_MAPPED_SUBRESOURCE m;CK(cx->Map(r,0,D3D11_MAP_READ,0,&m),L"読み出し");
  FILE*f=_wfopen(path,L"wb");if(!f)return 1;BITMAPFILEHEADER h={0x4D42,(DWORD)(54+gW*gH*4),0,0,54};BITMAPINFOHEADER i={40,gW,-gH,1,32};fwrite(&h,14,1,f);fwrite(&i,40,1,f);
  for(int y=0;y<gH;y++){BYTE*p=(BYTE*)m.pData+y*m.RowPitch;for(int x=0;x<gW;x++){BYTE q[4]={p[x*4+2],p[x*4+1],p[x*4],255};fwrite(q,4,1,f);}}fclose(f);
  double ram,vram;memory(ram,vram);printf("%dx%d N=%u %.2fs RAM %.1fMB VRAM %.1fMB\n",gW,gH,N,now()-t0,ram,vram);return 0;
}
int WINAPI WinMain(HINSTANCE hi,HINSTANCE,LPSTR,int){
  GetModuleFileNameW(0,gExe,MAX_PATH);wcscpy(gIni,gExe);wchar_t*sl=wcsrchr(gIni,L'\\');wcscpy(gLog,gIni);wcscpy(sl?sl+1:gIni,L"settings.ini");wcscpy(sl?gLog+(sl-gIni)+1:gLog,L"debug.log");DeleteFileW(gLog);
  loadCfg();if(GetFileAttributesW(gIni)==INVALID_FILE_ATTRIBUTES)saveCfg();iniChanged();
  WNDCLASSW wc={};wc.lpfnWndProc=proc;wc.hInstance=hi;wc.lpszClassName=L"PCav";wc.hCursor=LoadCursor(0,IDC_ARROW);RegisterClassW(&wc);
  int ac;wchar_t**av=CommandLineToArgvW(GetCommandLineW(),&ac);bool win=false;
  for(int i=1;i<ac;i++){if(!wcscmp(av[i],L"--shot")&&i+1<ac){auto A=[&](int k,double d){return i+k<ac?_wtof(av[i+k]):d;};S.scene=(float)A(2,S.scene);S.shape=(float)A(3,S.shape);S.palette=(float)A(4,S.palette);return shot(av[i+1],(int)A(5,1080),(int)A(6,1080),A(7,0),(float)A(8,0));}if(!wcscmp(av[i],L"--window"))win=true;}
  CoInitializeEx(0,COINIT_APARTMENTTHREADED);
  gMutex=CreateMutexW(0,TRUE,L"Local\\ParticleCavityRuntime");if(GetLastError()==ERROR_ALREADY_EXISTS){ // 再起動時は前のプロセスの終了を待つ
    if(WaitForSingleObject(gMutex,3000)==WAIT_TIMEOUT)return 0;}
  findMonitor();int sw=gMon.right-gMon.left,sh=gMon.bottom-gMon.top;
  if(win){sw=960;sh=600;}sizeFor(sw,sh);
  OSVERSIONINFOW os={sizeof os};typedef LONG(WINAPI*Rv)(OSVERSIONINFOW*);if(Rv rv=(Rv)(void*)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"RtlGetVersion"))rv(&os);
  logf(L"粒子の空洞 1.1.0 / Windows %lu.%lu.%lu / モニター (%ld,%ld)-(%ld,%ld) / 描画 %dx%d",os.dwMajorVersion,os.dwMinorVersion,os.dwBuildNumber,gMon.left,gMon.top,gMon.right,gMon.bottom,gW,gH);
  if(win)gMethod=S.method==1?1:2;else prepare();
  for(;;){
    gWnd=CreateWindowExW((win?0:WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW)|(gMethod==1?WS_EX_NOREDIRECTIONBITMAP:0),L"PCav",L"粒子の空洞",win?WS_POPUP|WS_VISIBLE:WS_POPUP,gMon.left,gMon.top,sw,sh,0,0,hi,0);
    if(!win)attach();if(initGpu())break;
    REL(ad3);REL(cx);REL(dev);DestroyWindow(gWnd);}            // 方式1が使えなければ窓から作り直す
  initTargets();logMem(L"画像の確保後");if(!win){logf(L"貼り付け後のデスクトップ:");EnumWindows(treeCb,0);}
  gCtl=CreateWindowExW(WS_EX_TOOLWINDOW,L"PCav",L"ParticleCavityControl",WS_POPUP,0,0,0,0,0,0,hi,0);
  gTaskbar=RegisterWindowMessageW(L"TaskbarCreated");WTSRegisterSessionNotification(gCtl,NOTIFY_FOR_THIS_SESSION);
  nid.cbSize=sizeof nid;nid.hWnd=gCtl;nid.uID=1;nid.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP;nid.uCallbackMessage=WM_TRAY;nid.hIcon=(HICON)LoadImageW(hi,MAKEINTRESOURCEW(1),IMAGE_ICON,16,16,0);
  wcscpy(nid.szTip,tr(L"粒子の空洞"));Shell_NotifyIconW(NIM_ADD,&nid);
  HANDLE tm=CreateWaitableTimerExW(0,0,CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,TIMER_ALL_ACCESS);if(!tm)tm=CreateWaitableTimerW(0,FALSE,0);
  int fixes=0;HRESULT lastHr=S_OK;double t1=now();bool tree=false,logged=false;double turn=t1;double last=now(),next=last,chk=0,stat=last,T=0,seen=-9;float px=0,py=0,pull=0,cap=1e9f;int n=0,slow=0;bool idle=false;POINT old;GetCursorPos(&old);MSG m;
  for(;;){
    while(PeekMessageW(&m,0,0,0,PM_REMOVE)){if(m.message==WM_QUIT)goto end;TranslateMessage(&m);DispatchMessageW(&m);}
    double t=now();
    if(t-chk>.25){chk=t;SYSTEM_POWER_STATUS ps={};if(S.battery)GetSystemPowerStatus(&ps);
      bool was=idle;idle=gPause||gLock||covered()||(S.battery&&ps.ACLineStatus==0);
      if(idle&&!was){stat=0;gAudio.stop();}if(!idle&&was){stat=last=next=t;n=0;}
      if(iniChanged()){float c=S.count,hh=S.height,mo=S.monitor,me=S.method,lo=S.lowmem,co=S.compact;loadCfg();if(me!=S.method||lo!=S.lowmem||co!=S.compact)gRestart=true;if(c!=S.count)cap=1e9f;if(mo!=S.monitor)gRestart=true;(void)hh;}{int ow=gW,oh=gH;sizeFor(sw,sh);if(ow!=gW||oh!=gH){initTargets();logMem(L"解像度の変更後");}}
      if(!logged&&t-t1>30){logged=true;logMem(L"30秒後");}
      if(!win){RECT o=gMon;findMonitor();if(!EqualRect(&o,&gMon)||!IsWindow(gWnd)||!IsWindow(gDesk.def))gRestart=true;
        if(!gRestart&&!fixOrder()&&++fixes<=5)logf(L"%.1f秒: 重なり順がずれたので直しました",t-t1);
        if(!tree&&t-t1>5){tree=true;logf(L"5秒後のデスクトップ:");EnumWindows(treeCb,0);}}
      if(gRestart)goto end;}
    if(!idle){
      if(S.cycle<=0)turn=t;else if(t-turn>S.cycle*60){turn=t;S.scene=(float)(((int)S.scene+1+newShape()%(NS-1))%NS);S.shape=(float)newShape();} // 設定ファイルは書き換えない
      double dt=fmin(.1,t-last);last=t;
      if(S.audio>0)gAudio.step(t);else if(gAudio.en)gAudio.stop();
      T+=dt*S.speed*1.6*(1+(S.audio>0?1.2*S.audio*(gAudio.band[0]*.5+gAudio.band[1]*.5):0));
      POINT p;GetCursorPos(&p);if(p.x!=old.x||p.y!=old.y){old=p;seen=t;}
      float h=min(sw,sh)*.5f*S.zoom,tx=(p.x-(gMon.left+sw*.5f))/h,ty=(p.y-(gMon.top+sh*.5f))/h;if(pull<.01f){px=tx;py=ty;}
      float on=t-seen<1.8?S.gravity:0;pull+=(on-pull)*(float)fmin(1,dt*(on?4:1.2));px+=(tx-px)*(float)fmin(1,dt*7);py+=(ty-py)*(float)fmin(1,dt*7);
      float cnt=min(S.count,cap);HRESULT r=draw(T,(UINT)(cnt*1e4),px,py,pull);
      if(r!=lastHr){lastHr=r;logf(L"%.1f秒: Present 0x%08lX",t-t1,(unsigned long)r);}
      if(r==DXGI_ERROR_DEVICE_REMOVED||r==DXGI_ERROR_DEVICE_RESET){Sleep(2000);gRestart=true;goto end;}
      n++;if(t-stat>2){double f=n/(t-stat),ram,vram;slow=f<fmin(24,S.fps*.75)?slow+1:0;n=0;stat=t;if(slow>2&&cnt>50){cap=cnt*.7f;slow=0;} // 遅ければ粒子を減らす
        memory(ram,vram);swprintf(nid.szTip,128,tr(L"%ls  %.0ffps %.0f万粒子  RAM %.0fMB / VRAM %.0fMB"),tr(Scenes[(int)S.scene]),f,cnt,ram,vram);Shell_NotifyIconW(NIM_MODIFY,&nid);if(win){wprintf(L"%ls\n",nid.szTip);fflush(stdout);}}
      next+=1/S.fps;t=now();if(next<t)next=t;
      LARGE_INTEGER due;due.QuadPart=-(LONGLONG)((next-t)*1e7)-1;SetWaitableTimer(tm,&due,0,0,0,FALSE);MsgWaitForMultipleObjects(1,&tm,FALSE,1000,QS_ALLINPUT);
    }else MsgWaitForMultipleObjects(0,0,FALSE,250,QS_ALLINPUT);
  }
end:
  gAudio.stop();Shell_NotifyIconW(NIM_DELETE,&nid);cx->ClearState();DestroyWindow(gWnd);HWND pm=gDesk.raised?0:FindWindowW(L"Progman",0);if(pm)RedrawWindow(pm,0,0,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
  if(gRestart){ReleaseMutex(gMutex);CloseHandle(gMutex);STARTUPINFOW si={sizeof si};PROCESS_INFORMATION pi;wchar_t q[MAX_PATH+4];swprintf(q,MAX_PATH+4,L"\"%ls\"",gExe);CreateProcessW(gExe,q,0,0,0,0,0,0,&si,&pi);}
  return 0;
}
