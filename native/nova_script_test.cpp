#include "nova_script.h"
#include <cassert>
#include <cstring>
#include <cstdio>
int main(){
 novaScript::Program p;Scene s{};demo(s);Object before=s.obj[0],after=before;
 auto parse=[&](const char*q){return p.parse(q,unsigned(std::strlen(q)));};
 assert(parse("# hello\r\nmove 2 0 1\nrotate 45\nscale 2 1 2\ncolor 0.2 0.4 1\n"));
 assert(p.count==4&&p.run(before,after));
 assert(after.x==before.x+2&&after.z==before.z+1&&after.angle==45&&after.sx==2&&after.b==1&&after.kind==before.kind);
 assert(parse("position 1 2 3 # comment\n")&&p.run(before,after)&&after.x==1&&after.y==2&&after.z==3);
 assert(!parse("move 1 2 3\nwrong 1\n")&&p.errorLine==2);
 assert(!parse("scale -1 1 1")&&!parse("color 1 2 0")&&!parse("rotate 2 extra")&&!parse("move 1 2")&&!parse("# empty"));
 assert(!parse("rotate45")&&!parse("rotate 1e999"));
 assert(parse("move 1 0 0\nmove 1000 0 0\n"));after=before;Object edge=before;edge.x=100;
 assert(!p.run(edge,after)&&p.errorLine==2&&after.x==before.x);
 char invalid[]={ 'r','o','t','a','t','e',' ','1',0,'x' };assert(!p.parse(invalid,sizeof(invalid)));
 assert(!p.parse("x",novaScript::maxText+1));
 puts("NOVA Script: parser, transforms, line diagnostics and atomic result passed");
}
