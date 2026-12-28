// HLSLを事前にバイトコードへ変換する開発用ツール: hc.exe shader.hlsl bytecode.h [フラグ]
#include <windows.h>
#include <d3dcompiler.h>
#include <stdio.h>
#include <stdlib.h>
int main(int c,char**v){static char s[65536];FILE*f=fopen(v[1],"rb");size_t n=fread(s,1,sizeof s,f);fclose(f);UINT fl=c>3?strtoul(v[3],0,0):D3DCOMPILE_OPTIMIZATION_LEVEL3;
 f=fopen(v[2],"wb");const char*e[][3]={{"vsPoint","vs_4_0","scene0"},{"vsPoint","vs_4_0","scene1"},{"vsPoint","vs_4_0","scene2"},{"vsPoint","vs_4_0","scene3"},{"vsPoint","vs_4_0","scene4"},{"vsPoint","vs_4_0","scene5"},{"vsPoint","vs_4_0","scene6"},{"vsPoint","vs_4_0","scene7"},{"vsPoint","vs_4_0","scene8"},{"vsPoint","vs_4_0","scene9"},{"vsFull","vs_4_0"},{"psPoint","ps_4_0"},{"psZero","ps_4_0"},{"psShow","ps_4_0"}};
 for(auto&p:e){ID3DBlob*b=0,*r=0;const char*nm=p[2]?p[2]:p[0];D3D_SHADER_MACRO mc[]={{"SCENE",p[2]?p[2]:"scene0"},{0,0}};if(FAILED(D3DCompile(s,n,0,mc,0,p[0],p[1],fl,0,&b,&r))){printf("%s\n",(char*)r->GetBufferPointer());return 1;}
  if(r&&c>4)printf("%s\n",(char*)r->GetBufferPointer());ID3DBlob*o=0;if(SUCCEEDED(D3DStripShader(b->GetBufferPointer(),b->GetBufferSize(),D3DCOMPILER_STRIP_REFLECTION_DATA|D3DCOMPILER_STRIP_DEBUG_INFO,&o)))b=o;
  BYTE*q=(BYTE*)b->GetBufferPointer();fprintf(f,"static const BYTE %s_[]={",nm);for(size_t i=0;i<b->GetBufferSize();i++)fprintf(f,"%s%d,",i%40?"":"\n",q[i]);fprintf(f,"};\n");printf("%s %u bytes\n",nm,(unsigned)b->GetBufferSize());
  if(c>4){ID3DBlob*d=0;D3DDisassemble(q,b->GetBufferSize(),0,0,&d);if(d)fwrite(d->GetBufferPointer(),1,d->GetBufferSize()-1,stdout);}}
 fclose(f);}
