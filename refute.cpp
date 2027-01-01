// Proof that 6 guesses do not suffice for Mastermind(5,8), winning guess counted.
// For each of the 7 first guesses: one answer class such that every second guess leaves a part unsolvable in 4.
#include "mm.h"
static string ds(int g){string s;for(int i=0;i<5;i++)s+='0'+dg[g][i];return s;}
static string as(int cls){for(int i=0;i<48;i++){ }return "";}
int main(int c,char**v){init(5,8);ipl();V S(N);iota(S.begin(),S.end(),0);int ab[24][2];for(int b=0;b<=5;b++)for(int w=0;b+w<=5;w++)if(!(b==4&&w==1)){int id=ansid[b*8+w];ab[id][0]=b;ab[id][1]=w;}
 Hist H0;H0.build();vector<Sol>s(4),q(4);for(auto&x:q)x.K[4]=15;double T0=now();int proved=0,tot=0;
 for(int g1=0;g1<N;g1++){if(!H0.canon(g1))continue; if(c>1&&!any_of(v+1,v+c,[&](char*a){return ds(g1)==a;}))continue; tot++;vector<V>b;Sol::split(S,g1,b);Hist H1;H1.g={g1};H1.build();vector<int>o;for(int i=0;i<W;i++)if(b[i].size())o.push_back(i);sort(o.begin(),o.end(),[&](int i,int j){return b[i].size()>b[j].size();});
  for(int cl:o){V&B=b[cl];double t0=now();vector<int>G;for(int g=0;g<N;g++)if(H1.canon(g))G.push_back(g);
   vector<string>lines(G.size());atomic<int>nx{0};atomic<bool>stop{false};atomic<int>win2nd{-1};
   string pf="prog_"+ds(g1)+"_"+to_string(ab[cl][0])+to_string(ab[cl][1])+".txt";FILE*P_=fopen(pf.c_str(),"w");if(!P_){perror(pf.c_str());return 1;}mutex mu;atomic<int>done_{0};   // progress is saved, never read back
   auto job=[&](int t){int k;while((k=nx++)<(int)G.size()&&!stop){int g2=G[k];double ts=now();vector<V>p;Sol::split(B,g2,p);Hist H2;H2.g={g1,g2};H2.build();vector<int>po;for(int i=0;i<W;i++)if(p[i].size())po.push_back(i);sort(po.begin(),po.end(),[&](int i,int j){return p[i].size()>p[j].size();});
      int bad=-1;for(int i:po)if(p[i].size()>cap[4]){bad=i;break;}
      if(bad<0){vector<int>hard;for(int i:po)if(!q[t].win(p[i],4,H2))hard.push_back(i);for(int i:hard)if(!s[t].win(p[i],4,H2)){bad=i;break;}}
      if(bad<0){win2nd=g2;stop=true;return;}
      char buf[128];snprintf(buf,128,"%s %d %d %s %d %d %zu",ds(g1).c_str(),ab[cl][0],ab[cl][1],ds(g2).c_str(),ab[bad][0],ab[bad][1],p[bad].size());lines[k]=buf;lock_guard<mutex>lk(mu);fprintf(P_,"%s\n",buf);fflush(P_);int dn=++done_;printf("  %s: %d/%zu second guesses done, last %s part %zu in %.1fs\n",ds(g1).c_str(),dn,G.size(),ds(g2).c_str(),p[bad].size(),now()-ts);fflush(stdout);}};
   vector<thread>th;for(int t=0;t<4;t++)th.emplace_back(job,t);for(auto&t:th)t.join();fclose(P_);
   if(!stop){ofstream f("cert_"+ds(g1)+".txt");for(auto&l:lines)f<<l<<"\n";printf("first %s: PROVED not solvable in 6 (answer %d black %d white, %zu codes, %zu second guesses) %.0fs\n",ds(g1).c_str(),ab[cl][0],ab[cl][1],B.size(),G.size(),now()-t0);fflush(stdout);proved++;break;}
   printf("first %s: class %d,%d (%zu) IS solvable in 5 with second guess %s\n",ds(g1).c_str(),ab[cl][0],ab[cl][1],B.size(),ds(win2nd.load()).c_str());fflush(stdout);}
 }
 printf("%d of %d first guesses refuted, %.0fs total\n",proved,tot,now()-T0);if(tot==7&&proved==7)puts("THEREFORE 7 guesses are needed");}
