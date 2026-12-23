// Second, separately designed counter used to cross-check mates.cpp.
// Differences: 10x12 character mailbox, one-square-at-a-time move rules, and a breadth-first walk over
// DISTINCT positions carrying the number of move orders reaching each, instead of a depth-first walk over lines.
// Usage: check2 MAX_PLY < "id FEN"  -> id, minimal mating ply, number of games
#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdlib>
#include <cstdint>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>
using namespace std;
// State: 120 chars of board ('#' = off board, '.' = empty), then turn, en-passant square, and castling rook squares for K,Q,k,q (0 = none)
typedef string St; enum{T=120,EP=121,CR=122};
static bool white(char c){return c>='A'&&c<='Z';} static bool black(char c){return c>='a'&&c<='z';}
static bool mine(char c,bool w){return w?white(c):black(c);}
static const int NJ[]={-21,-19,-12,-8,8,12,19,21}, DG[]={-11,-9,9,11}, OR[]={-10,-1,1,10}; // rank 1 is the 90s row, a8 = 21
static bool hit(const St&s,int q,bool byW){ // is q attacked by the given side
  char n=byW?'N':'n',p=byW?'P':'p',b=byW?'B':'b',r=byW?'R':'r',Q=byW?'Q':'q',k=byW?'K':'k';
  for(int d:NJ)if(s[q+d]==n)return true;
  int f=byW?10:-10; if(s[q+f-1]==p||s[q+f+1]==p)return true;
  for(int d:DG){int x=q+d; if(s[x]==k)return true; while(s[x]=='.')x+=d; if(s[x]==b||s[x]==Q)return true;}
  for(int d:OR){int x=q+d; if(s[x]==k)return true; while(s[x]=='.')x+=d; if(s[x]==r||s[x]==Q)return true;}
  return false; }
static bool kingHit(const St&s,bool w){return hit(s,(int)s.find(w?'K':'k'),!w);}
static void next(const St&s,vector<St>&out){ out.clear(); bool w=s[T]=='w';
  auto push=[&](St n){ n[T]=w?'b':'w'; if(!kingHit(n,w))out.push_back(std::move(n)); };
  auto go=[&](int a,int b,char pr,int ep,int cap){ St n=s; n[EP]=(char)ep; if(cap)n[cap]='.'; char pc=n[a]; n[a]='.'; n[b]=pr?pr:pc;
    for(int i=0;i<4;i++)if(n[CR+i]==a||n[CR+i]==b)n[CR+i]=0; if(pc=='K')n[CR]=n[CR+1]=0; if(pc=='k')n[CR+2]=n[CR+3]=0; push(std::move(n)); };
  for(int a=21;a<99;a++){ char c=s[a]; if(!mine(c,w))continue; char u=toupper(c);
    if(u=='P'){ int f=w?-10:10; bool last=w?a<40:a>80, first=w?a>80:a<40;
      auto pm=[&](int b,int ep,int cap){ if(last)for(char q:string("QRBN"))go(a,b,w?q:(char)tolower(q),0,cap); else go(a,b,0,ep,cap); };
      if(s[a+f]=='.'){ pm(a+f,0,0); if(first&&s[a+2*f]=='.')pm(a+2*f,a+f,0); }
      for(int d:{f-1,f+1}){ if(mine(s[a+d],!w))pm(a+d,0,0); else if(s[EP]&&s[EP]==a+d)pm(a+d,0,a+d-f); } }
    else if(u=='N'){for(int d:NJ)if(s[a+d]=='.'||mine(s[a+d],!w))go(a,a+d,0,0,0);}
    else { bool one=u=='K'; auto sl=[&](int d){ for(int x=a+d;;x+=d){ if(s[x]=='.'){go(a,x,0,0,0); if(one)break;} else{ if(mine(s[x],!w))go(a,x,0,0,0); break; } } };
      if(u!='R')for(int d:DG)sl(d); if(u!='B')for(int d:OR)sl(d);
      if(one)for(int i=0;i<2;i++){ int r=s[CR+(w?0:2)+i]; if(!r)continue; int row=w?91:21,kt=row+(i?2:6),rt=row+(i?3:5);
        St e=s; e[a]='.'; e[r]='.'; bool ok=true; for(int x=min(a,kt);x<=max(a,kt);x++)ok&=e[x]=='.'; for(int x=min(r,rt);x<=max(r,rt);x++)ok&=e[x]=='.'; if(!ok)continue;
        St g=s; g[a]='.'; for(int x=min(a,kt);x<=max(a,kt);x++)ok&=!hit(g,x,!w); if(!ok)continue;
        e[kt]=c; e[rt]=w?'R':'r'; e[EP]=0; e[CR+(w?0:2)]=e[CR+(w?1:3)]=0; push(e); } } } }
static St parse(const string&fen){ istringstream is(fen); string b,t,c; is>>b>>t>>c; St s(126,'#'); s[T]=t[0]; for(int i=EP;i<126;i++)s[i]=0; int q=21;
  for(char ch:b){ if(ch=='/')q+=2; else if(isdigit(ch))for(int i=0;i<ch-'0';i++)s[q++]='.'; else s[q++]=ch; }
  int K=s.find('K'),k=s.find('k'); for(char ch:c)if(ch!='-'){ bool w=isupper(ch); int r=(w?91:21)+tolower(ch)-'a'; s[CR+(w?0:2)+(r<(w?K:k))]=(char)r; } return s; }
int main(int,char**av){ int D=atoi(av[1]); vector<pair<string,St>> v; string l; while(getline(cin,l)){auto i=l.find(' '); v.push_back({l.substr(0,i),parse(l.substr(i+1))});}
  atomic<size_t> nx{0}; mutex mu; vector<thread> th; int nt=max(1u,thread::hardware_concurrency()-2);
  for(int t=0;t<nt;t++)th.emplace_back([&]{ vector<St> a,b; for(size_t i;(i=nx++)<v.size();){ unordered_map<St,uint64_t> cur,nxt; cur[v[i].second]=1; int ply=0; uint64_t mates=0;
      for(int d=1;d<=D&&!mates;d++){ nxt.clear(); bool last=d==D; for(auto&e:cur){ next(e.first,a); for(auto&n:a){ if(kingHit(n,n[T]=='w')){ next(n,b); if(b.empty())mates+=e.second; } if(!last)nxt[n]+=e.second; } } if(mates)ply=d; cur.swap(nxt); }
      lock_guard<mutex> g(mu); cout<<v[i].first<<' '<<ply<<' '<<mates<<endl; } });
  for(auto&t:th)t.join(); }
