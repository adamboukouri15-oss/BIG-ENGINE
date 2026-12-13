#pragma once
inline wchar_t lowerAscii(wchar_t c){return c>=L'A'&&c<=L'Z'?c+32:c;}
inline bool matchesText(const wchar_t* text,const wchar_t* query){if(!*query)return true;for(;*text;text++){unsigned i=0;while(query[i]&&text[i]&&lowerAscii(query[i])==lowerAscii(text[i]))i++;if(!query[i])return true;}return false;}
inline bool appendSearch(wchar_t* q,unsigned capacity,wchar_t c){unsigned n=0;while(n<capacity&&q[n])n++;if(n>=capacity)return false;if(c==8){if(n)q[n-1]=0;return true;}if(c>=32&&c<127&&n+1<capacity){q[n]=c;q[n+1]=0;return true;}return false;}
inline bool groundPick(const Camera& c,float x,float y,Vec& out){
 if(c.focal<=0)return false;float u=(x-c.halfW)/c.focal,v=(c.halfH-y)/c.focal;float denominator=c.sp-v*c.cp;if(denominator<.025f)return false;
 float b=(v*(c.zoom+.5f*c.sp)+.5f*c.cp+.3f)/(-denominator);
 // camera vertical equation: -.5*cp - sp*b - .3 = v*(zoom+.5*sp-cp*b)
 float a=u*(c.zoom+.5f*c.sp-c.cp*b);
 out={c.panx+c.cy*a-c.sy*b,0,c.panz+c.sy*a+c.cy*b};
 return finiteRange(out.x,1000)&&finiteRange(out.z,1000);
}
