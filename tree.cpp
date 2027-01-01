// Build a full strategy for Mastermind(5,8) that always names the code within 7 guesses; write it as a tree.
#include "mm.h"
int main(){init(5,8);ipl();static Sol s;s.K[4]=15;s.K[5]=4;s.K[6]=4;V S(N);iota(S.begin(),S.end(),0);FILE*f=fopen("strategy7.txt","w");
 // one line per node: answers so far (b w pairs), then the guess
 function<bool(const V&,int,const Hist&,string)> go=[&](const V&S,int d,const Hist&H,string path)->bool{
  int g=-1;if(S.size()==1)g=S[0];else if(H.g.empty()){g=0*4096+0*512+1*64+2*8+3;}else{if(!s.win(S,d,H,0,&g))return false;if(g<0)g=S[0];}
  fprintf(f,"%s:",path.c_str());for(int i=0;i<5;i++)fputc('0'+dg[g][i],f);fputc('\n',f);
  if(S.size()==1)return true;vector<V>b;Sol::split(S,g,b);Hist H2;H2.g=H.g;H2.g.push_back(g);H2.build();
  for(int a=0;a<W;a++)if(b[a].size()){int bb=0,ww=0;for(int x=0;x<=5;x++)for(int y=0;x+y<=5;y++)if(!(x==4&&y==1)&&ansid[x*8+y]==a)bb=x,ww=y;
   if(!go(b[a],d-1,H2,path+" "+to_string(bb)+to_string(ww))){fprintf(stderr,"fail at %s %d%d size %zu\n",path.c_str(),bb,ww,b[a].size());return false;}}
  return true;};
 Hist H;H.build();double t=now();bool ok=go(S,7,H,"");fclose(f);printf("strategy within 7: %s %.0fs\n",ok?"built":"FAILED",now()-t);}
