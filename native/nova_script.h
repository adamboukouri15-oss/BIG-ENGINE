#pragma once
#include "assets.h"
// Small, deterministic editor scripting language. No OS, file, network,
// process, arbitrary memory, loop or native-code operations.
namespace novaScript {
constexpr unsigned maxText=8192,maxCommands=256;
enum class Op{move,position,rotate,scale,color};
struct Command{Op op;float x,y,z;unsigned line;};
struct Program{
 Command commands[maxCommands];unsigned count=0,errorLine=0;
 static bool word(Token&t,const char* w){
  const char*p=t.p;
  while(*w&&p<t.end&&*p==*w){++p;++w;}
  if(*w||(p<t.end&&*p!=' '&&*p!='\t'&&*p!='\r'&&*p!='#'))return false;
  t.p=p;return true;
 }
 bool parse(const char*src,unsigned len){
  count=0;errorLine=1;if(!src||len>maxText)return false;
  for(unsigned i=0;i<len;i++){unsigned char c=src[i];if(c!=9&&c!=10&&c!=13&&(c<32||c>126))return false;}
  const char*end=src+len;unsigned line=1;
  while(src<end){
   const char*start=src;while(src<end&&*src!='\n')++src;
   Token t{start,src};if(src<end)++src;errorLine=line++;
   if(t.done())continue;
   if(count==maxCommands)return false;
   Command c{};c.line=errorLine;
   if(word(t,"move"))c.op=Op::move;
   else if(word(t,"position"))c.op=Op::position;
   else if(word(t,"rotate"))c.op=Op::rotate;
   else if(word(t,"scale"))c.op=Op::scale;
   else if(word(t,"color"))c.op=Op::color;
   else return false;
   if(!t.number(c.x))return false;
   if(c.op!=Op::rotate&&(!t.number(c.y)||!t.number(c.z)))return false;
   if(!t.done())return false;
   if(c.op==Op::scale&&(!(c.x>=.1f&&c.x<=30)||!(c.y>=.1f&&c.y<=30)||!(c.z>=.1f&&c.z<=30)))return false;
   if(c.op==Op::color&&(!(c.x>=0&&c.x<=1)||!(c.y>=0&&c.y<=1)||!(c.z>=0&&c.z<=1)))return false;
   commands[count++]=c;
  }
  if(!count){errorLine=1;return false;}errorLine=0;return true;
 }
 bool run(const Object& input,Object& output){
  if(!count||count>maxCommands)return false;
  Object o=input;
  for(unsigned i=0;i<count;i++){
   const auto&c=commands[i];errorLine=c.line;
   switch(c.op){
   case Op::move:o.x+=c.x;o.y+=c.y;o.z+=c.z;break;
   case Op::position:o.x=c.x;o.y=c.y;o.z=c.z;break;
   case Op::rotate:o.angle+=c.x;break;
   case Op::scale:o.sx=c.x;o.sy=c.y;o.sz=c.z;break;
   case Op::color:o.r=c.x;o.g=c.y;o.b=c.z;break;
   }
   if(!finiteRange(o.x,1000)||!finiteRange(o.y,1000)||!finiteRange(o.z,1000)||!finiteRange(o.angle,36000))return false;
  }
  output=o;errorLine=0;return true;
 }
};
}
