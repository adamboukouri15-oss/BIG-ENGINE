#pragma once
#include "texture_wic.h"
// D3D11 offscreen triangle backend for the freestanding Win32 build.
// Uses system DLLs, public COM ABI, and a bounded staging readback to retain GDI overlays.
namespace novaGpu {
template<class F> static F method(H o,U index){return reinterpret_cast<F>((*reinterpret_cast<void***>(o))[index]);}
static void drop(H &o){if(o){method<U(*)(H)>(o,2)(o);o=nullptr;}}
struct BufferDesc{U bytes,usage,bind,cpu,misc,stride;};
struct TextureDesc{U width,height,mips,array,format,samples,quality,usage,bind,cpu,misc;};
struct RasterDesc{U fill,cull;B front;int bias;float clamp,slope;B depth,scissor,multi,line;};
struct Element{const char* name;U index,format,slot,offset,classification,step;};
struct Viewport{float x,y,w,h,nearDepth,farDepth;};
struct Mapping{void* data;U row,depth;};
struct Vertex{float x,y,z,w,r,g,b,a,nx,ny,nz,wx,wy,wz,fr,fg,fb,metal,rough,tex,pbr;};
struct Constants{float eye[4],light[4],tint[4],params[4];};
struct Subresource{const void* data;U row,slice;};
struct SamplerDesc{U filter,u,v,w;float bias;U anisotropy,comparison;float border[4],minLod,maxLod;};
static_assert(sizeof(Constants)==64&&sizeof(SamplerDesc)==52&&sizeof(Subresource)==16);
static_assert(sizeof(BufferDesc)==24&&sizeof(TextureDesc)==44&&sizeof(RasterDesc)==40&&sizeof(Element)==32);
static constexpr U capacity=(128*8+MeshBudget)*12;
static Vertex vertices[capacity];
static unsigned char importedPixels[novaTexture::maxBytes];
static U importedWidth=0,importedHeight=0;
static bool importedDirty=false;
static const char shader[]=R"HLSL(
cbuffer Material : register(b0) {
 float4 eye; float4 light; float4 tint; float4 params;
};
Texture2D albedoMap : register(t0);
SamplerState albedoSampler : register(s0);
struct V {float4 p:POSITION; float4 c:COLOR; float3 n:NORMAL; float3 world:TEXCOORD0; float3 flatColor:TEXCOORD1; float4 mat:TEXCOORD2;};
struct O {float4 p:SV_POSITION; float4 c:COLOR; float3 n:NORMAL; float3 world:TEXCOORD0; float3 flatColor:TEXCOORD1; float4 mat:TEXCOORD2;};
O vs(V v){O o;o.p=v.p;o.c=v.c;o.n=v.n;o.world=v.world;o.flatColor=v.flatColor;o.mat=v.mat;return o;}
float3 safeUnit(float3 v){return v*rsqrt(max(dot(v,v),1e-10));}
float4 ps(O o):SV_TARGET {
 if(o.mat.w<0.5) return float4(o.flatColor,1);
 float3 N=safeUnit(o.n);
 float3 viewDir=safeUnit(eye.xyz-o.world);
 if(dot(N,viewDir)<0)N=-N;
 float3 L=safeUnit(light.xyz), H=safeUnit(viewDir+L);
 float NoL=saturate(dot(N,L)),NoV=max(saturate(dot(N,viewDir)),0.001);
 float NoH=saturate(dot(N,H)),VoH=saturate(dot(viewDir,H));
 float3 base=pow(saturate(o.c.rgb),2.2);
 if(o.mat.z>0.5){
  float3 weights=abs(N);weights/=max(weights.x+weights.y+weights.z,.001);
  float3 t=albedoMap.Sample(albedoSampler,o.world.zy*.5).rgb*weights.x
   +albedoMap.Sample(albedoSampler,o.world.xz*.5).rgb*weights.y
   +albedoMap.Sample(albedoSampler,o.world.xy*.5).rgb*weights.z;
  base*=pow(saturate(t),2.2);
 }
 float metal=saturate(o.mat.x),rough=max(.04,saturate(o.mat.y));
 float3 F0=lerp(float3(.04,.04,.04),base,metal);
 float3 F=F0+(1-F0)*pow(1-VoH,5);
 float a=rough*rough,a2=a*a;
 float q=NoH*NoH*(a2-1)+1;
 float D=a2/max(3.14159265*q*q,1e-6);
 float k=(rough+1)*(rough+1)/8;
 float G=NoV/(NoV*(1-k)+k)*NoL/max(NoL*(1-k)+k,.001);
 float3 spec=D*G*F/max(4*NoV*NoL,.001);
 float3 diffuse=(1-F)*(1-metal)*base/3.14159265;
 float3 c=(diffuse+spec)*NoL*light.w*tint.rgb*3
   +base*tint.w*(1-metal*.75)+F0*tint.w*.22;
 c=c/(1+c);
 c=pow(saturate(c),1.0/2.2);
 if(o.c.a>.5)c=lerp(c,float3(.25,.48,1),.25);
 return float4(c,1);
}
)HLSL";
struct Backend{
 H runtime,compiler,device,context,vs,ps,layout,buffer,raster,rt,rtv,depth,dsv,readback,constants,texture,textureView,sampler;
 int width,height;unsigned mode,reportedMaterial;bool attempted,reported,importedFrameReported;
 void targets(){
  if(context)method<void(*)(H,U,const H*,H)>(context,33)(context,0,nullptr,nullptr);
  drop(rtv);drop(dsv);drop(rt);drop(depth);drop(readback);width=height=0;
 }
 void release(){
  targets();drop(buffer);drop(raster);drop(layout);drop(vs);drop(ps);drop(constants);drop(textureView);drop(texture);drop(sampler);drop(context);drop(device);
  if(compiler)FreeLibrary(compiler);if(runtime)FreeLibrary(runtime);
  compiler=runtime=nullptr;attempted=false;reported=false;reportedMaterial=~0u;
 }
 bool init(unsigned requested){
  if(attempted&&mode==requested)return device&&buffer&&layout&&raster&&vs&&ps&&constants&&textureView&&sampler;
  release();mode=requested;attempted=true;
  runtime=LoadLibraryExW(L"d3d11.dll",nullptr,0x800);
  compiler=LoadLibraryExW(L"d3dcompiler_47.dll",nullptr,0x800);
  if(!runtime||!compiler)return false;
  using Create=I(*)(H,U,H,U,const U*,U,U,H*,U*,H*);
  using Compile=I(*)(const void*,W,const char*,const void*,H,const char*,const char*,U,U,H*,H*);
  auto create=reinterpret_cast<Create>(GetProcAddress(runtime,"D3D11CreateDevice"));
  auto compile=reinterpret_cast<Compile>(GetProcAddress(compiler,"D3DCompile"));
  U level=0;if(!create||!compile||create(nullptr,requested==2?5:1,nullptr,0,nullptr,0,7,&device,&level,&context)<0||level<0xa000)return false;
  H v=nullptr,p=nullptr,errors=nullptr;
  I result=compile(shader,sizeof(shader)-1,nullptr,nullptr,nullptr,"vs","vs_4_0",0,0,&v,&errors);drop(errors);
  if(result<0||!v){drop(v);return false;}
  result=compile(shader,sizeof(shader)-1,nullptr,nullptr,nullptr,"ps","ps_4_0",0,0,&p,&errors);drop(errors);
  if(result<0||!p){drop(v);drop(p);return false;}
  auto ptr=[](H b){return method<void*(*)(H)>(b,3)(b);};
  auto size=[](H b){return method<W(*)(H)>(b,4)(b);};
  using MakeShader=I(*)(H,const void*,W,H,H*);
  Element elements[]={{"POSITION",0,2,0,0,0,0},{"COLOR",0,2,0,16,0,0},{"NORMAL",0,6,0,32,0,0},{"TEXCOORD",0,6,0,44,0,0},{"TEXCOORD",1,6,0,56,0,0},{"TEXCOORD",2,2,0,68,0,0}};
  bool ok=method<MakeShader>(device,12)(device,ptr(v),size(v),nullptr,&vs)>=0
   &&method<MakeShader>(device,15)(device,ptr(p),size(p),nullptr,&ps)>=0
   &&method<I(*)(H,const Element*,U,const void*,W,H*)>(device,11)(device,elements,6,ptr(v),size(v),&layout)>=0;
  drop(v);drop(p);if(!ok)return false;
  BufferDesc desc={capacity*sizeof(Vertex),2,1,0x10000,0,0};
  RasterDesc rd={3,1,0,0,0,0,1,0,0,0};
  BufferDesc cb={sizeof(Constants),0,4,0,0,0};
  if(method<I(*)(H,const BufferDesc*,const void*,H*)>(device,3)(device,&desc,nullptr,&buffer)<0
   ||method<I(*)(H,const RasterDesc*,H*)>(device,22)(device,&rd,&raster)<0
   ||method<I(*)(H,const BufferDesc*,const void*,H*)>(device,3)(device,&cb,nullptr,&constants)<0)return false;
  SamplerDesc sd={0x15,1,1,1,0,1,1,{0,0,0,0},0,0};
  return method<I(*)(H,const SamplerDesc*,H*)>(device,23)(device,&sd,&sampler)>=0&&uploadTexture();
 }
 bool uploadTexture(){
  static unsigned checker[64*64];
  U w=importedWidth?importedWidth:64,h=importedHeight?importedHeight:64;
  if(!importedWidth)for(U y=0;y<64;y++)for(U x=0;x<64;x++)checker[y*64+x]=materialTexel(x,y);
  const void* data=importedWidth?static_cast<const void*>(importedPixels):static_cast<const void*>(checker);
  TextureDesc td={w,h,1,1,28,1,0,1,8,0,0};Subresource pixels={data,w*4,w*h*4};
  H next=nullptr,nextView=nullptr;
  bool ok=method<I(*)(H,const TextureDesc*,const void*,H*)>(device,5)(device,&td,&pixels,&next)>=0
    &&method<I(*)(H,H,const void*,H*)>(device,7)(device,next,nullptr,&nextView)>=0;
  if(!ok){drop(nextView);drop(next);return false;}
  H empty=nullptr;
  method<void(*)(H,U,U,const H*)>(context,8)(context,0,1,&empty);
  drop(textureView);drop(texture);texture=next;textureView=nextView;importedDirty=false;importedFrameReported=false;
  if(importedWidth)trace("Imported texture uploaded to D3D11\r\n");
  return true;
 }
 bool resize(int w,int h){
  if(w==width&&h==height&&rtv&&dsv&&readback)return true;
  targets();if(w<1||h<1||W(w)*h>2400000)return false;
  TextureDesc color={U(w),U(h),1,1,28,1,0,0,0x20,0,0};
  TextureDesc z=color;z.format=40;z.bind=0x40;
  TextureDesc staging=color;staging.usage=3;staging.bind=0;staging.cpu=0x20000;
  auto tex=method<I(*)(H,const TextureDesc*,const void*,H*)>(device,5);
  if(tex(device,&color,nullptr,&rt)<0||tex(device,&z,nullptr,&depth)<0||tex(device,&staging,nullptr,&readback)<0
    ||method<I(*)(H,H,const void*,H*)>(device,9)(device,rt,nullptr,&rtv)<0
    ||method<I(*)(H,H,const void*,H*)>(device,10)(device,depth,nullptr,&dsv)<0){targets();return false;}
  width=w;height=h;return true;
 }
 bool render(ViewSurface &surface,unsigned requested,const Camera& camera,Light sun,unsigned material){
  if(!requested||!surface.pixels||!init(requested)||!resize(surface.width,surface.height)||!GdiFlush())return false;
  if(importedDirty&&!uploadTexture())return false;
  U count=0, materialMask=0;
  for(int i=0;i<faceCount;i++){
   auto &f=faces[i];unsigned mode=material?material:f.material;
   auto local=materialPreset(mode);materialMask|=1u<<mode;
   float r=float(f.color&255)/255,g=float((f.color>>8)&255)/255,b=float((f.color>>16)&255)/255;
   if(f.selected){r=r*.5f+.14f;g=g*.5f+.19f;b=b*.5f+.49f;}
   for(int j=2;j<f.n;j++){
    if(count+3>capacity)return false;
    const int corners[3]={0,j-1,j};
    for(int k:corners){auto p=f.screen[k];float w=1/p.iz;auto wp=f.world[k];
     vertices[count++]={(2*p.x/width-1)*w,(1-2*p.y/height)*w,clamp01(1-.1f*p.iz)*w,w,
      f.albedo.x,f.albedo.y,f.albedo.z,f.selected?1.f:0.f,
      f.normal.x,f.normal.y,f.normal.z,wp.x,wp.y,wp.z,r,g,b,local.metallic,local.roughness,local.textured,local.pbr};}
   }
  }
  if(!count)return false;
  auto map=method<I(*)(H,H,U,U,U,Mapping*)>(context,14);
  auto unmap=method<void(*)(H,H,U)>(context,15);
  Mapping m={};if(map(context,buffer,0,4,0,&m)<0)return false;
  memcpy(m.data,vertices,W(count)*sizeof(Vertex));unmap(context,buffer,0);
  auto cfg=materialPreset(material);auto eye=inverseCamera(camera,{0,0,0});
  Constants cb={{eye.x,eye.y,eye.z,0},{sun.dir.x,sun.dir.y,sun.dir.z,sun.diffuse},{sun.tint.x,sun.tint.y,sun.tint.z,sun.ambient},{cfg.metallic,cfg.roughness,cfg.textured,cfg.pbr}};
  method<void(*)(H,H,U,const void*,const void*,U,U)>(context,48)(context,constants,0,nullptr,&cb,0,0);
  method<void(*)(H,U,U,const H*)>(context,16)(context,0,1,&constants);
  method<void(*)(H,U,U,const H*)>(context,8)(context,0,1,&textureView);
  method<void(*)(H,U,U,const H*)>(context,10)(context,0,1,&sampler);
  float clear[4]={0,0,0,0};Viewport viewport={0,0,float(width),float(height),0,1};
  method<void(*)(H,U,const H*,H)>(context,33)(context,1,&rtv,dsv);
  method<void(*)(H,H,const float*)>(context,50)(context,rtv,clear);
  method<void(*)(H,H,U,float,unsigned char)>(context,53)(context,dsv,1,1,0);
  method<void(*)(H,H)>(context,43)(context,raster);
  method<void(*)(H,U,const Viewport*)>(context,44)(context,1,&viewport);
  method<void(*)(H,H)>(context,17)(context,layout);
  U stride=sizeof(Vertex),offset=0;
  method<void(*)(H,U,U,const H*,const U*,const U*)>(context,18)(context,0,1,&buffer,&stride,&offset);
  method<void(*)(H,U)>(context,24)(context,4);
  method<void(*)(H,H,const H*,U)>(context,11)(context,vs,nullptr,0);
  method<void(*)(H,H,const H*,U)>(context,9)(context,ps,nullptr,0);
  method<void(*)(H,U,U)>(context,13)(context,count,0);
  method<void(*)(H,U,const H*,H)>(context,33)(context,0,nullptr,nullptr);
  method<void(*)(H,H,H)>(context,47)(context,readback,rt);
  m={};if(map(context,readback,0,1,0,&m)<0)return false;
  bool any=false;
  if(m.data&&m.row>=U(width)*4)for(int y=0;y<height;y++){
    const unsigned char* row=static_cast<const unsigned char*>(m.data)+W(y)*m.row;
    for(int x=0;x<width;x++){const auto* p=row+x*4;if(p[3]){surface.pixels[y*width+x]=(U(p[0])<<16)|(U(p[1])<<8)|p[2];any=true;}}
  }
  unmap(context,readback,0);
  if(any&&!reported){trace(requested==2?"D3D11 WARP rendered pixels\r\n":"D3D11 hardware rendered pixels\r\n");reported=true;}
  if(any&&materialMask!=reportedMaterial){
    if(materialMask&((1u<<1)|(1u<<2)))trace("D3D11 PBR material rendered pixels\r\n");
    if(materialMask&((1u<<3)|(1u<<4)))trace("D3D11 PBR texture rendered pixels\r\n");
    if(!material&&(materialMask&(materialMask-1)))trace("D3D11 mixed object materials submitted and frame rendered\r\n");
    reportedMaterial=materialMask;
  }
  if(any&&importedWidth&&(materialMask&((1u<<3)|(1u<<4)))&&!importedFrameReported){
    trace("Imported texture preview frame rendered\r\n");importedFrameReported=true;
  }
  return any;
 }
};
static Backend backend;
}
static unsigned materialMode=0;
static unsigned gpuMode=0; // CPU default until hardware compatibility is verified.
static bool gpuUsed=false;
static P rendererName(){return gpuUsed?(gpuMode==2?L"D3D11 WARP":L"D3D11 hardware"):depthUsed?L"CPU depth":L"GDI software";}
