// PCで鳴っている音(再生中の出力)を読み、4つの帯域の強さにする。録音も保存もしない
#include <mmdeviceapi.h>
#include <audioclient.h>
// MinGWのヘッダーに定義がないので補う (Windows SDKのendpointvolume.hと同じ並び)
static const IID IID_Meter={0xC02216F6,0x8C67,0x4B5B,{0x9D,0x00,0xD0,0x08,0xE7,0x3E,0x00,0x64}};
struct Meter:IUnknown{virtual HRESULT STDMETHODCALLTYPE GetPeakValue(float*)=0;virtual HRESULT STDMETHODCALLTYPE GetMeteringChannelCount(UINT*)=0;virtual HRESULT STDMETHODCALLTYPE GetChannelsPeakValues(UINT32,float*)=0;virtual HRESULT STDMETHODCALLTYPE QueryHardwareSupport(DWORD*)=0;};
#ifdef TEST_INPUT // 開発時の試験だけ: 出力の代わりに入力端子から読む
#define FLOW eCapture
#define MODE 0
#else
#define FLOW eRender
#define MODE AUDCLNT_STREAMFLAGS_LOOPBACK
#endif
struct Audio{
  enum{N=2048};
  IMMDeviceEnumerator*en;IMMDevice*dev;Meter*met;IAudioClient*cl;IAudioCaptureClient*cap;wchar_t*id;
  int rate,ch,bytes;bool flt;float buf[N];int w;double quiet,look,last,retry;float peak[4],band[4],avg,beat,hist[32];double push;bool told;
  template<class T>static void rel(T*&p){if(p){p->Release();p=0;}}
  void close(){if(cl)cl->Stop();rel(cap);rel(cl);}
  void drop(){close();rel(met);rel(dev);if(id){CoTaskMemFree(id);id=0;}}
  void stop(){drop();rel(en);for(float&x:band)x=0;for(float&x:hist)x=0;beat=avg=0;}
  void pick(){ // 既定の出力先。変わったら付け直す
    if(!en&&FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator),0,CLSCTX_ALL,__uuidof(IMMDeviceEnumerator),(void**)&en)))return;
    IMMDevice*d=0;wchar_t*n=0;if(FAILED(en->GetDefaultAudioEndpoint(FLOW,eConsole,&d))){drop();return;}
    if(SUCCEEDED(d->GetId(&n))&&id&&!wcscmp(n,id)){CoTaskMemFree(n);d->Release();return;}
    drop();retry=0;told=false;dev=d;id=n;HRESULT h=dev->Activate(IID_Meter,CLSCTX_ALL,0,(void**)&met);logf(L"音声の出力先を取得: 0x%08lX",(unsigned long)h);
  }
  void open(){
    WAVEFORMATEX*f=0;HRESULT h=dev->Activate(__uuidof(IAudioClient),CLSCTX_ALL,0,(void**)&cl);if(SUCCEEDED(h))h=cl->GetMixFormat(&f);
    if(SUCCEEDED(h)){rate=f->nSamplesPerSec;ch=f->nChannels;bytes=f->nBlockAlign;flt=f->wFormatTag==WAVE_FORMAT_IEEE_FLOAT;
      if(f->wFormatTag==WAVE_FORMAT_EXTENSIBLE)flt=((WAVEFORMATEXTENSIBLE*)f)->SubFormat.Data1==WAVE_FORMAT_IEEE_FLOAT;
      if(ch<1||bytes/ch!=(flt?4:bytes/ch)||bytes/ch<2)h=AUDCLNT_E_UNSUPPORTED_FORMAT;
      else h=cl->Initialize(AUDCLNT_SHAREMODE_SHARED,MODE,2000000,0,f,0);}
    if(SUCCEEDED(h))h=cl->GetService(__uuidof(IAudioCaptureClient),(void**)&cap);if(SUCCEEDED(h))h=cl->Start();if(f)CoTaskMemFree(f);
    if(!told){told=true;logf(L"音声の読み取り: 0x%08lX (%dHz, %dch)",(unsigned long)h,rate,ch);}
    if(FAILED(h)){close();retry=last+30;}
  }
  void feed(const BYTE*p,int n){for(int i=0;i<n;i++){float v=0;if(p){const BYTE*q=p+i*bytes;int b=bytes/ch;for(int c=0;c<ch&&c<2;c++)v+=flt?((const float*)q)[c]:(b==2?((const short*)q)[c]/32768.f:(float)((signed char)q[c*b+b-1])/128.f);v*=ch>1?.5f:1.f;}buf[w]=v;w=(w+1)%N;}}
  void analyze(double t,double dt){
    static float re[N],im[N];for(int i=0;i<N;i++){int r=0;for(int b=0;b<11;b++)r|=((i>>b)&1)<<(10-b);re[r]=buf[(w+i)%N]*(.5f-.5f*cosf(6.2831853f*i/N));im[r]=0;}
    for(int L=2;L<=N;L*=2)for(int k=0;k<L/2;k++){float a=-6.2831853f*k/L,c=cosf(a),s=sinf(a);for(int i=k;i<N;i+=L){int j=i+L/2;float x=re[j]*c-im[j]*s,y=re[j]*s+im[j]*c;re[j]=re[i]-x;im[j]=im[i]-y;re[i]+=x;im[i]+=y;}}
    static const float E[5]={30,150,600,2600,11000};
    for(int b=0;b<4;b++){int lo=max(1,(int)(E[b]*N/rate)),hi=min(N/2-1,(int)(E[b+1]*N/rate));float e=0;for(int i=lo;i<=hi;i++)e+=re[i]*re[i]+im[i]*im[i];e=sqrtf(e)/N;
      peak[b]=max(max(e,.0015f),peak[b]*(float)exp(-dt*.08));float v=e<.0004f?0:powf(min(1.f,e/peak[b]),1.4f); // 音量が違っても同じように動くよう、最近の最大で割る
      band[b]+=(v-band[b])*(float)(1-exp(-dt*(v>band[b]?28:5)));}
    float up=band[0]-avg;avg+=up*(float)(1-exp(-dt*2.5));beat=max(beat*(float)exp(-dt*6),min(1.f,max(0.f,up*2-.25f)));
  }
  void step(double t){ // 1コマに1回
    double dt=last?fmin(.1,t-last):.03;last=t;if(t>=look){look=t+2;pick();}
    float pk=0;if(!met||FAILED(met->GetPeakValue(&pk)))pk=1; // メーターがなければ開いたままにする
    if(pk>1e-4f)quiet=t;
    if(!cl&&dev&&pk>1e-4f&&t>=retry)open();else if(cl&&t-quiet>15)close(); // 無音が続いたら閉じる
    if(cap){UINT n=0;HRESULT h=S_OK;while(SUCCEEDED(h=cap->GetNextPacketSize(&n))&&n){BYTE*p;DWORD fl;if(FAILED(h=cap->GetBuffer(&p,&n,&fl,0,0)))break;feed(fl&AUDCLNT_BUFFERFLAGS_SILENT?0:p,n);cap->ReleaseBuffer(n);}
      if(FAILED(h)){drop();look=t+1;}}
    if(cl&&t-quiet<.25)analyze(t,dt);else{for(float&x:band)x*=(float)exp(-dt*5);beat*=(float)exp(-dt*6);}
    if(t-push>.5)push=t;while(t-push>=.05){push+=.05;memmove(hist+1,hist,sizeof hist-sizeof*hist);hist[0]=min(1.f,band[0]*.8f+beat*.5f);}
  }
};
static Audio gAudio;
