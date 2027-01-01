// Worst-case Mastermind(P,C), winning guess counted. win(S,d): can every code of S be named within d guesses?
#include <bits/stdc++.h>
#include <immintrin.h>
#include <atomic>
#include <thread>
#include <mutex>
using namespace std; typedef uint64_t u64; typedef vector<uint16_t> V;
static int P,C,N,NB,W; static uint8_t*T; static uint8_t dg[65536][5]; static u64 zob[65536]; static int R; // R = number of answers incl. win
static u64 cap[8]; // cap[d]: no set larger than this is winnable in d
static uint8_t ansid[64];
static inline const uint8_t* row(int g){return T+(size_t)g*NB;}
static int score(int x,int y){int b=0,t=0;for(int i=0;i<P;i++)b+=dg[x][i]==dg[y][i];for(int c=0;c<C;c++){int p=0,q=0;for(int i=0;i<P;i++)p+=dg[x][i]==c,q+=dg[y][i]==c;t+=min(p,q);}return b*8+t-b;}
static void init(int p,int c){P=p;C=c;N=1;for(int i=0;i<P;i++)N*=C;NB=(N+63)/64*64;for(int i=0;i<N;i++){int x=i;for(int j=P-1;j>=0;j--)dg[i][j]=x%C,x/=C;}
 mt19937_64 rg(12345);for(auto&z:zob)z=rg(); R=0;for(int b=0;b<P;b++)for(int w=0;b+w<=P;w++)if(!(b==P-1&&w==1))ansid[b*8+w]=R++; W=R;ansid[P*8]=R++;
 T=(uint8_t*)aligned_alloc(64,(size_t)N*NB);
 vector<thread> th;for(int t=0;t<4;t++)th.emplace_back([t]{for(int g=t;g<N;g+=4){uint8_t*r=T+(size_t)g*NB;for(int y=0;y<N;y++)r[y]=ansid[score(g,y)];for(int y=N;y<NB;y++)r[y]=0;}});for(auto&t:th)t.join();
 cap[0]=0;cap[1]=1;for(int d=2;d<8;d++){cap[d]=0;for(int g=0;g<N;g++){bool nd=true;for(int i=1;i<P;i++)nd&=dg[g][i]>=dg[g][i-1];if(!nd)continue;u64 h[32]={0};for(int y=0;y<N;y++)h[row(g)[y]]++;u64 s=1;for(int r=0;r<W;r++)s+=min(h[r],cap[d-1]);cap[d]=max(cap[d],s);}}
}
// history canonical test: is g the smallest among its images under symmetries fixing all earlier guesses?
struct Hist{vector<int> g; vector<pair<vector<int>,vector<int>>> sym; vector<int> freec; vector<char> used;
 void build(){used.assign(C,0);for(int x:g)for(int i=0;i<P;i++)used[dg[x][i]]=1;freec.clear();for(int c=0;c<C;c++)if(!used[c])freec.push_back(c);sym.clear();vector<int>p(P);iota(p.begin(),p.end(),0);
  do{vector<int>m(C,-1),inv(C,-1);bool ok=true;for(int x:g){for(int i=0;i<P&&ok;i++){int a=dg[x][p[i]],b=dg[x][i];if(m[a]<0&&inv[b]<0){m[a]=b;inv[b]=a;}else if(m[a]!=b)ok=false;}if(!ok)break;}if(ok)sym.push_back({p,m});}while(next_permutation(p.begin(),p.end()));}
 bool canon(int x)const{for(auto&s:sym){int v=0,nf=0;int8_t fm[16];memset(fm,-1,16);for(int i=0;i<P;i++){int c=dg[x][s.first[i]];int t=s.second[c];if(t<0){if(fm[c]<0)fm[c]=freec[nf++];t=fm[c];}v=v*C+t;}if(v<x)return false;}return true;}
};
static __m512i pl[3]; static void ipl(){alignas(64) uint8_t a[3][64];memset(a,0,sizeof a);for(int r=0;r<24;r++)for(int k=0;k<64;k++)if(k==r)a[r/8][k]=1<<(r%8);for(int i=0;i<3;i++)pl[i]=_mm512_load_si512(a[i]);}
struct Memo{vector<u64> a;u64 m;Memo(int b):a(1ull<<b),m((1ull<<b)-1){} int get(u64 h){u64 v=a[h&m];return (v^h)>>1?-1:(int)(v&1);} void put(u64 h,bool r){a[h&m]=(h&~1ull)|r;}};
struct Sol{Memo m2{20},m3{20}; u64 n2=0,n3=0,n4=0,h2=0,s2=0,c3=0; int K[8]={0,0,0,0,1<<30,1<<30,1<<30,1<<30}; double stopat=1e18; unordered_map<u64,bool> m4; 
 u64 hs(const uint16_t*s,int n){u64 h=n*0x9E3779B97F4A7C15ull;for(int i=0;i<n;i++)h+=zob[s[i]];h^=h>>29;h*=0xBF58476D1CE4E5B9ull;h^=h>>32;return h;}
 int find2(const uint16_t*s,int n){ // guess giving n different answers, or -1
  if(n>(int)cap[2])return -1; const uint8_t*r[24];for(int i=0;i<n;i++)r[i]=row(s[i]);
  for(int i=0;i<n;i++){unsigned m=0;int j=0;for(;j<n;j++){unsigned b=1u<<r[i][s[j]];if(m&b)break;m|=b;}if(j==n)return s[i];}
  for(int b=0;b<NB;b+=64){__m512i A=_mm512_setzero_si512(),B=A,D=A;__mmask64 ok=~0ull;for(int i=0;i<n;i++){__m512i v=_mm512_load_si512(r[i]+b);__m512i x=_mm512_permutexvar_epi8(v,pl[0]),y=_mm512_permutexvar_epi8(v,pl[1]),z=_mm512_permutexvar_epi8(v,pl[2]);
    __m512i c=_mm512_ternarylogic_epi64(_mm512_and_si512(A,x),_mm512_and_si512(B,y),_mm512_and_si512(D,z),0xFE);ok&=_mm512_testn_epi8_mask(c,c);if(!ok)break;A=_mm512_or_si512(A,x);B=_mm512_or_si512(B,y);D=_mm512_or_si512(D,z);}
   if(ok)return min<int>(N-1,b+__builtin_ctzll(ok));}
  return -1;}
 bool win2(const uint16_t*s,int n){if(n<=2)return true;n2++;u64 h=hs(s,n);int q=m2.get(h);if(q>=0){h2++;return q;}s2++;bool r=find2(s,n)>=0;m2.put(h,r);return r;}
 // split S by g
 static void split(const V&S,int g,vector<V>&b){b.assign(R,V());const uint8_t*r=row(g);for(int y:S)b[r[y]].push_back(y);}
 bool win3(const V&S,const Hist&H,int*best=nullptr){int n=S.size();if(n<=2)return true;if(n>(int)cap[3])return false;u64 h=hs(S.data(),n)^0x1234;if(!best){int q=m3.get(h);if(q>=0)return q;}n3++;
  static thread_local vector<uint8_t> mx;mx.resize(NB); int c2=cap[2];
  for(int b=0;b<NB;b+=64){__m512i ct[20];for(int r=0;r<W;r++)ct[r]=_mm512_setzero_si512();const __m512i one=_mm512_set1_epi8(1);
   __m512i ids[20];for(int r=0;r<W;r++)ids[r]=_mm512_set1_epi8(r);
   for(int i=0;i<n;i++){__m512i v=_mm512_load_si512(row(S[i])+b);for(int r=0;r<W;r++)ct[r]=_mm512_mask_adds_epu8(ct[r],_mm512_cmpeq_epi8_mask(v,ids[r]),ct[r],one);}
   __m512i m=ct[0];for(int r=1;r<W;r++)m=_mm512_max_epu8(m,ct[r]);_mm512_storeu_si512(&mx[b],m);}
  vector<int> bk[24];for(int g=0;g<N;g++)if(mx[g]<=c2)bk[mx[g]].push_back(g);
  bool res=false;uint16_t buf[21][24];int cn[21];
  for(int k=1;k<=c2&&!res;k++)for(int g:bk[k]){if(!H.canon(g))continue;c3++;memset(cn,0,sizeof cn);const uint8_t*r=row(g);for(int y:S){int a=r[y];if(a<W)buf[a][cn[a]++]=y;}
    int o[21];for(int i=0;i<W;i++)o[i]=i;sort(o,o+W,[&](int a,int b){return cn[a]>cn[b];});bool ok=true;for(int i=0;i<W&&cn[o[i]]>2;i++)if(!win2(buf[o[i]],cn[o[i]])){ok=false;break;}
    if(ok){res=true;if(best)*best=g;break;}}
  if(!best)m3.put(h,res);return res;}
 bool win(const V&S,int d,const Hist&H,double tl=0,int*best=nullptr);
};
static double now(){return chrono::duration<double>(chrono::steady_clock::now().time_since_epoch()).count();}
struct Cand{double key;int g;int mx;};
static vector<Cand> cands(const V&S,int d,const Hist&H){vector<Cand> r;for(int g=0;g<N;g++){if(!H.canon(g))continue;unsigned h[24]={0};const uint8_t*q=row(g);for(int y:S)h[q[y]]++;double k=0;bool ok=true;int m=0;for(int a=0;a<W;a++){if(h[a]>cap[d-1])ok=false;m=max<int>(m,h[a]);k+=(double)h[a]*h[a];}if(ok)r.push_back({k,g,m});}
 sort(r.begin(),r.end(),[](auto&a,auto&b){return a.key<b.key;});return r;}
bool Sol::win(const V&S,int d,const Hist&H,double tl,int*best){int n=S.size();if(n<=2&&d>=2)return true;if(n==0||(d==1&&n==1))return true;if(d<=1||n>(long)cap[d])return false;if(d==2){int g=find2(S.data(),n);if(best)*best=g;return g>=0;}if(d==3)return win3(S,H,best);if(d==4)n4++;
 u64 hh=0;if(d==4&&!best){hh=hs(S.data(),n)^0x777;auto it=m4.find(hh);if(it!=m4.end())return it->second;}
 auto c=cands(S,d,H);vector<V> b;int tried=0;for(auto&x:c){if(tried++>=K[d]||now()>stopat)break; if(d==4){split(S,x.g,b);bool ok=true;int o[24],m=0;for(int i=0;i<W;i++)if(b[i].size()>2){if(b[i].size()>cap[3]){ok=false;break;}o[m++]=i;}if(ok){sort(o,o+m,[&](int i,int j){return b[i].size()>b[j].size();});Hist H3;H3.g=H.g;H3.g.push_back(x.g);H3.build();for(int i=0;i<m;i++)if(!win3(b[o[i]],H3)){ok=false;break;}}if(ok){if(best)*best=x.g;if(hh)m4[hh]=1;return true;}continue;}split(S,x.g,b);Hist H2;H2.g=H.g;H2.g.push_back(x.g);H2.build();vector<int>o;for(int i=0;i<W;i++)if(b[i].size())o.push_back(i);sort(o.begin(),o.end(),[&](int i,int j){return b[i].size()>b[j].size();});bool ok=true;for(int i:o)if(!win(b[i],d-1,H2)){ok=false;break;}if(ok){if(best)*best=x.g;if(hh)m4[hh]=1;return true;}}if(hh)m4[hh]=0;return false;}
