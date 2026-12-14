#pragma once
// Bounded RGBA image input; no platform dependencies.
namespace novaTexture {
constexpr unsigned maxSide=1024,maxBytes=maxSide*maxSide*4,maxFile=16*1024*1024;
inline bool dimensions(unsigned w,unsigned h){return w&&h&&w<=maxSide&&h<=maxSide;}
inline unsigned bytes(unsigned w,unsigned h){return dimensions(w,h)?w*h*4:0;}
inline bool signature(const unsigned char* b,unsigned n){
 if(!b||n<8)return false;
 return (b[0]==137&&b[1]==80&&b[2]==78&&b[3]==71&&b[4]==13&&b[5]==10&&b[6]==26&&b[7]==10)
 ||(b[0]==255&&b[1]==216&&b[2]==255);
}
}
