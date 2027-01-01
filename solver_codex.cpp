// Independent solver written by OpenAI Codex (GPT-6) during its review, 31 December 2026. Unchanged below this line.
#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <vector>
#include <string>
using namespace std;
using List=vector<int>;
using Hand=array<int,5>;
constexpr int M=32768;
Hand cards[M];
int shape[M];
struct Bag{
    List plays;
    unsigned char total[M];
};
vector<Bag> bags;
alignas(64) unsigned char matrix[792][800];
List universe;
void prepare(){
    map<Hand,int> names;
    for(int i=0;i<M;++i){
        universe.push_back(i);
        int v=i;
        for(int& x:cards[i]) {x=v%8;v/=8;}
        sort(cards[i].begin(),cards[i].end());
        if(!names.count(cards[i]))names[cards[i]]=int(names.size());
        shape[i]=names.at(cards[i]);
    }
    bags.resize(names.size());
    for(int i:universe)bags[shape[i]].plays.push_back(i);
    for(auto& a:bags){
        auto left=cards[a.plays.front()];
        for(int s:universe){
            int k=0;
            for(int x:cards[s]){
                while(k<5 && left[k]<x)++k;
                if(k<5 && left[k]==x){++a.total[s];++k;}
            }
        }
    }
    assert(bags.size()==792);
    for(int u=0;u<792;++u)for(int v=0;v<792;++v)matrix[u][v]=bags[v].total[bags[u].plays[0]];
}
// Count differing triples, then subtract from five.
int exact(int x,int y){
    unsigned z=x^y;
    return 5-__builtin_popcount((z|(z>>1)|(z>>2))&011111);
}
int response(int g,int s){
    int t=bags[shape[g]].total[s];
    return t*(t+1)/2+exact(g,s);
}
List filter(const List& secrets,string code,int b,int w){
    int v=stoi(code,nullptr,8);
    List out;
    for(int x:secrets)if(exact(v,x)==b && bags[shape[v]].total[x]==b+w)out.push_back(x);
    return out;
}
struct Search{
    long long entered[5]={}, tested[5]={}, kept[5]={};
    int witness=-1;
    // With two turns left the first response must identify the secret uniquely.
    bool separate(const List& a){
        for(int g:universe){
            unsigned bits=0;
            for(int x:a){
                unsigned bit=1u<<response(g,x);
                if(bits&bit)break;
                bits|=bit;
            }
            if(__builtin_popcount(bits)==int(a.size())){witness=g;return true;}
        }
        return false;
    }
    bool solve(const List& a,int turns){
        ++entered[turns];
        if(int(a.size())<=turns)return true;
        constexpr int capacity[]={0,1,20,381,7240};
        if(a.size()>size_t(capacity[turns]))return false;
        if(turns==2)return separate(a);
        int bound=capacity[turns-1];
        // Test the most useful bounds across the 792 multisets at once.
        // Use 16-bit integers. Even a full set has just 32768 elements.
        alignas(64) unsigned short q0[800]={},q1[800]={},q2[800]={},q3[800]={};
        for(int x:a){
            auto z=matrix[shape[x]];
            for(int j=0;j<800;++j){
                q0[j]+=(z[j]==0);
                q1[j]+=(z[j]==1);
                q2[j]+=(z[j]==2);
                q3[j]+=(z[j]==3);
            }
        }
        for(int j=0;j<792;++j){
            if(q0[j]>bound||q1[j]>2*bound||q2[j]>3*bound||q3[j]>4*bound)continue;
            auto& bag=bags[j];
            // Before examining any order of these colours, test the pooled
            // capacity of all responses with a given black+white total.
            int freq[6]={};
            for(int x:a)++freq[bag.total[x]];
            bool fits=true;
            for(int t=0;t<5;t++)if(freq[t]>(t+1)*bound)fits=false;
            if(!fits || freq[5]>4*bound+1)continue;
            ++kept[turns];
            for(int g:bag.plays){
                ++tested[turns];
                int counts[21]={},peak=0;
                for(int x:a){
                    int t=bag.total[x], r=t*(t+1)/2+exact(g,x);
                    if(++counts[r]>bound){peak=r;break;}
                }
                if(counts[peak]>bound)continue;
                peak=max_element(counts,counts+21)-counts;
                List child;
                bool works=true;
                for(;;){
                    if(counts[peak]<=turns-1)break;
                    child.clear();
                    for(int x:a)if(response(g,x)==peak)child.push_back(x);
                    if(!solve(child,turns-1)){works=false;break;}
                    counts[peak]=0;
                    peak=max_element(counts,counts+21)-counts;
                }
                if(works){witness=g;return true;}
            }
        }
        return false;
    }
};
using Timer=chrono::steady_clock;
double elapsed(Timer::time_point start){return chrono::duration<double>(Timer::now()-start).count();}
int main(int argc,char** argv){
    auto start=Timer::now();
    prepare();
    cout<<"prep seconds "<<elapsed(start)<<endl;
    ifstream input(argv[1]);
    vector<string> rows(1);
    string row;
    while(getline(input,row))rows.push_back(row);
    assert(rows.size()==1720);
    List jobs;
    if(argc==5 && string(argv[2])=="batch"){
        for(int n=stoi(argv[3]);n<=1719;n+=stoi(argv[4]))jobs.push_back(n);
    }else for(int j=2;j<argc;++j)jobs.push_back(stoi(argv[j]));
    for(int i:jobs){
        auto t=Timer::now();
        List a;
        int d=4;
        if(i>0){
            istringstream line(rows.at(i));string x,y;int b,w,p,q,n;
            line>>x>>b>>w>>y>>p>>q>>n;
            a=filter(filter(universe,x,b,w),y,p,q);
            assert(int(a.size())==n);
        }else{
            for(int x:universe)if(x<0100)a.push_back(x); // 00000 through 00077
            if(i==-1)d=3;
            if(i==-2){d=2;a={0,1,2,010,011};}
            if(i==-3||i==-4){
                d=-i;a.clear();
                for(int s:universe)if(cards[s][4]<=1)a.push_back(s);
            }
        }
        Search s;
        bool yes=s.solve(a,d);
        cout<<i<<" size "<<a.size()<<" d "<<d<<" "<<(yes?"YES":"NO")<<" first ";
        if(yes)cout<<oct<<s.witness<<dec;else cout<<"-";
        cout<<" calls4/3/2 "<<s.entered[4]<<" "<<s.entered[3]<<" "<<s.entered[2]<<" probes4/3 "<<s.tested[4]<<" "<<s.tested[3]<<" seconds "<<elapsed(t)<<endl;
        if(i>0 && yes)return 2;
    }
    cout<<"total seconds "<<elapsed(start)<<endl;
}
