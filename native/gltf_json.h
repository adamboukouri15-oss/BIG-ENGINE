#pragma once
// Small bounded JSON tokenizer for the glTF geometry importer.
// No allocation; reject malformed nesting, numbers, escapes and trailing data.
namespace novaGltf {
struct JsonToken {unsigned begin,end,next;char kind;};
struct Json {
 static constexpr unsigned limit=8192;
 JsonToken t[limit];unsigned count=0,p=0,n=0;const unsigned char* s=nullptr;
 bool digit(){return p<n&&s[p]>='0'&&s[p]<='9';}
 void ws(){while(p<n&&(s[p]==' '||s[p]=='\t'||s[p]=='\r'||s[p]=='\n'))++p;}
 bool eat(char c){if(p<n&&s[p]==c){++p;return true;}return false;}
 bool literal(const char* a){while(*a)if(p>=n||s[p++]!=*a++)return false;return true;}
 bool string(){
  if(!eat('"'))return false;
  while(p<n){unsigned c=s[p++];if(c=='"')return true;if(c<32)return false;
   if(c=='\\'){if(p>=n)return false;c=s[p++];if(c=='u'){for(int i=0;i<4;i++){if(p>=n)return false;unsigned h=s[p++];if(!((h>='0'&&h<='9')||(h>='a'&&h<='f')||(h>='A'&&h<='F')))return false;}}
   else if(c!='"'&&c!='\\'&&c!='/'&&c!='b'&&c!='f'&&c!='n'&&c!='r'&&c!='t')return false;}
  }return false;
 }
 bool number(){eat('-');if(!eat('0')){if(!digit())return false;while(digit())p++;}
  if(eat('.')){if(!digit())return false;while(digit())p++;}
  if(eat('e')||eat('E')){if(!eat('+'))eat('-');if(!digit())return false;while(digit())p++;}return true;
 }
 bool value(unsigned depth){
  ws();if(depth>32||p>=n||count>=limit)return false;
  unsigned i=count++;t[i]={p,0,0,char(s[p])};char c=t[i].kind;
  if(c=='{'||c=='['){
   p++;ws();char close=c=='{'?'}':']';
   if(!eat(close)){for(;;){
    ws();
    if(c=='{'){if(p>=n||s[p]!='"'||!value(depth+1))return false;ws();if(!eat(':'))return false;}
    if(!value(depth+1))return false;ws();if(eat(close))break;if(!eat(','))return false;
   }}
  }else if(c=='"'){if(!string())return false;}
  else if(c=='t'){if(!literal("true"))return false;}
  else if(c=='f'){if(!literal("false"))return false;}
  else if(c=='n'){if(!literal("null"))return false;}
  else{if(!number())return false;}
  t[i].end=p;t[i].next=count;return true;
 }
 bool parse(const unsigned char* b,unsigned len){s=b;n=len;p=count=0;if(!value(0))return false;ws();return p==n&&t[0].kind=='{';}
 bool eq(int i,const char* text)const{
  if(i<0||t[i].kind!='"')return false;
  unsigned j=t[i].begin+1,e=t[i].end-1;while(*text&&j<e&&s[j]==*text){++j;++text;}return !*text&&j==e;
 }
 int field(int i,const char* name)const{
  if(i<0||t[i].kind!='{')return -1;
  int result=-1;
  for(unsigned k=i+1;k<t[i].next;){unsigned v=k+1;if(eq(k,name)){if(result>=0)return -2;result=int(v);}k=t[v].next;}
  return result;
 }
 int item(int i,unsigned index)const{
  if(i<0||t[i].kind!='[')return -1;
  for(unsigned k=i+1;k<t[i].next;k=t[k].next){if(!index--)return int(k);}return -1;
 }
 bool uintAt(int i,unsigned& out)const{
  if(i<0)return false;unsigned b=t[i].begin,e=t[i].end,v=0;
  for(unsigned k=b;k<e;k++){unsigned c=s[k];if(c<'0'||c>'9'||v>429496729u||(v==429496729u&&c>'5'))return false;v=v*10+c-'0';}out=v;return true;
 }
 bool uintField(int i,const char* name,unsigned& out,unsigned fallback=~0u)const{
  int f=field(i,name);if(f==-1&&fallback!=~0u){out=fallback;return true;}return uintAt(f,out);
 }
 bool absent(int i,const char* name)const{return field(i,name)==-1;}
};
}
