// Exhaustive search for the fastest possible checkmates in Chess960.
// Usage:  mates search START_PLY MAX_PLY OUTDIR < list_of_"id FEN"   (enumerates ALL mates at the minimal ply)
//         mates perft DEPTH            < list_of_"id FEN"   (prints id and perft 1..DEPTH)
// No pruning, no hashing, no heuristics: every legal move sequence is visited.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <atomic>
#include <thread>
#include <mutex>
typedef uint64_t U;
enum {P,N,B,R,Q,K};
static U NA[64],KA[64],PA[2][64],RAY[8][64];
static const int DX[8]={0,1,1,1,0,-1,-1,-1}, DY[8]={1,1,0,-1,-1,-1,0,1};
static inline U bit(int s){return 1ull<<s;}
static inline int lsb(U b){return __builtin_ctzll(b);}
static inline int msb(U b){return 63-__builtin_clzll(b);}
static void init(){
  auto ok=[](int x,int y){return x>=0&&x<8&&y>=0&&y<8;};
  for(int s=0;s<64;s++){int x=s&7,y=s>>3;
    for(int a=-2;a<=2;a++)for(int b=-2;b<=2;b++){ if(!ok(x+a,y+b))continue; int t=(y+b)*8+x+a;
      if(a*a+b*b==5)NA[s]|=bit(t); if((a||b)&&abs(a)<2&&abs(b)<2)KA[s]|=bit(t);}
    for(int a=-1;a<=1;a+=2){ if(ok(x+a,y+1))PA[0][s]|=bit(s+8+a); if(ok(x+a,y-1))PA[1][s]|=bit(s-8+a);}
    for(int d=0;d<8;d++)for(int i=1;ok(x+DX[d]*i,y+DY[d]*i);i++)RAY[d][s]|=bit((y+DY[d]*i)*8+x+DX[d]*i);
  }
}
static inline U ray(int d,int s,U occ){ U r=RAY[d][s],b=r&occ; if(b){int k=(d<3||d==7)?lsb(b):msb(b); r^=RAY[d][k];} return r;}
static inline U rookA(int s,U o){return ray(0,s,o)|ray(2,s,o)|ray(4,s,o)|ray(6,s,o);}
static inline U bishA(int s,U o){return ray(1,s,o)|ray(3,s,o)|ray(5,s,o)|ray(7,s,o);}
struct Pos{ U p[2][6],c[2]; int8_t ep; int8_t cr[2][2]; int8_t stm; }; // cr[color][0=king side,1=queen side] = rook square or -1
struct Move{ uint8_t f,t,pc,pr,fl; }; // fl: 1 = en passant, 2 = castling (t = rook square)
static inline bool attacked(const Pos&b,int s,int by,U occ){
  if(NA[s]&b.p[by][N])return true; if(PA[by^1][s]&b.p[by][P])return true; if(KA[s]&b.p[by][K])return true;
  U rq=b.p[by][R]|b.p[by][Q], bq=b.p[by][B]|b.p[by][Q];
  return (rq&&(rookA(s,occ)&rq))||(bq&&(bishA(s,occ)&bq));
}
static inline bool inCheck(const Pos&b,int c){return attacked(b,lsb(b.p[c][K]),c^1,b.c[0]|b.c[1]);}
static inline U between(int a,int z){ int l=a<z?a:z,h=a<z?z:a; U r=0; for(int i=l;i<=h;i++)r|=bit(i); return r;} // inclusive, same rank
static int gen(const Pos&b,Move*m){
  int n=0,c=b.stm; U occ=b.c[0]|b.c[1],own=b.c[c],opp=b.c[c^1];
  int up=c?-8:8, promo=c?0:7, home=c?6:1;
  for(U x=b.p[c][P];x;x&=x-1){ int f=lsb(x); auto add=[&](int t,int fl){
      if((t>>3)==promo)for(int q=N;q<=Q;q++)m[n++]={(uint8_t)f,(uint8_t)t,P,(uint8_t)q,0}; else m[n++]={(uint8_t)f,(uint8_t)t,P,0,(uint8_t)fl};};
    int t=f+up; if(!(occ&bit(t))){add(t,0); if((f>>3)==home&&!(occ&bit(t+up)))add(t+up,0);}
    for(U a=PA[c][f]&opp;a;a&=a-1)add(lsb(a),0);
    if(b.ep>=0&&(PA[c][f]&bit(b.ep)))add(b.ep,1);
  }
  for(int pc=N;pc<=K;pc++)for(U x=b.p[c][pc];x;x&=x-1){ int f=lsb(x); U a=0;
    if(pc==N)a=NA[f]; else if(pc==K)a=KA[f]; else{ if(pc!=B)a|=rookA(f,occ); if(pc!=R)a|=bishA(f,occ);}
    for(a&=~own;a;a&=a-1)m[n++]={(uint8_t)f,(uint8_t)lsb(a),(uint8_t)pc,0,0};}
  int k=lsb(b.p[c][K]);
  for(int s=0;s<2;s++)if(b.cr[c][s]>=0){ int r=b.cr[c][s],base=c?56:0,kt=base+(s?2:6),rt=base+(s?3:5);
    U need=(between(k,kt)|between(r,rt))&~bit(k)&~bit(r); if(occ&need)continue;
    bool bad=false; for(U x=between(k,kt);x&&!bad;x&=x-1)bad=attacked(b,lsb(x),c^1,occ&~bit(k));
    if(!bad)m[n++]={(uint8_t)k,(uint8_t)r,K,0,2}; }
  return n;
}
static inline void make(const Pos&a,const Move&m,Pos&b){
  b=a; int c=a.stm,o=c^1; b.ep=-1; b.stm=o;
  if(m.fl==2){ int base=c?56:0; bool qs=m.t<m.f; int kt=base+(qs?2:6),rt=base+(qs?3:5);
    b.p[c][K]=bit(kt); b.p[c][R]=(b.p[c][R]&~bit(m.t))|bit(rt); b.c[c]=(b.c[c]&~bit(m.f)&~bit(m.t))|bit(kt)|bit(rt);
    b.cr[c][0]=b.cr[c][1]=-1; return; }
  U t=bit(m.t),f=bit(m.f);
  if(a.c[o]&t){ for(int i=0;i<6;i++)b.p[o][i]&=~t; b.c[o]&=~t; for(int s=0;s<2;s++)if(b.cr[o][s]==m.t)b.cr[o][s]=-1; }
  if(m.fl==1){ U x=bit(m.t+(c?8:-8)); b.p[o][P]&=~x; b.c[o]&=~x; }
  b.p[c][m.pc]&=~f; b.p[c][m.pr?m.pr:m.pc]|=t; b.c[c]=(b.c[c]&~f)|t;
  if(m.pc==K)b.cr[c][0]=b.cr[c][1]=-1;
  if(m.pc==R)for(int s=0;s<2;s++)if(b.cr[c][s]==m.f)b.cr[c][s]=-1;
  if(m.pc==P&&abs(m.t-m.f)==16)b.ep=(m.t+m.f)/2;
}
static bool hasLegal(const Pos&b){ Move m[256]; int n=gen(b,m); Pos x; for(int i=0;i<n;i++){make(b,m[i],x); if(!inCheck(x,b.stm))return true;} return false;}
static uint64_t perft(const Pos&b,int d){ Move m[256]; int n=gen(b,m); Pos x; uint64_t r=0;
  for(int i=0;i<n;i++){make(b,m[i],x); if(!inCheck(x,b.stm))r+=d==1?1:perft(x,d-1);} return r;}
static std::string uci(const Move&m){ std::string s; s+=char('a'+(m.f&7)); s+=char('1'+(m.f>>3)); s+=char('a'+(m.t&7)); s+=char('1'+(m.t>>3)); if(m.pr)s+=" nbrq"[m.pr]; return s;} // castling = king takes own rook
struct Res{ uint64_t mates=0,lines=0; std::string out; };
static void search(const Pos&b,int d,Move*path,int len,Res&r){ Move m[256]; int n=gen(b,m); Pos x;
  for(int i=0;i<n;i++){ make(b,m[i],x); if(inCheck(x,b.stm))continue; path[len]=m[i];
    if(d>1)search(x,d-1,path,len+1,r);
    else{ r.lines++; if(inCheck(x,x.stm)&&!hasLegal(x)){ r.mates++; for(int j=0;j<=len;j++){ if(j)r.out+=' '; r.out+=uci(path[j]); } r.out+='\n'; } } } }
static Pos parse(const std::string&fen){ Pos b; memset(&b,0,sizeof b); b.ep=-1; memset(b.cr,-1,sizeof b.cr);
  std::istringstream is(fen); std::string bd,st,ca,ep; is>>bd>>st>>ca>>ep; int x=0,y=7;
  for(char ch:bd){ if(ch=='/'){y--;x=0;} else if(ch<='8')x+=ch-'0'; else{ int c=ch>='a'; int pc=std::string("pnbrqk").find(tolower(ch)); b.p[c][pc]|=bit(y*8+x); b.c[c]|=bit(y*8+x); x++; } }
  b.stm=st=="b"; for(char ch:ca)if(ch!='-'){ int c=ch>='a',k=lsb(b.p[c][K]),base=c?56:0; char l=tolower(ch); int r;
    if(l=='k'){r=msb(b.p[c][R]&(0xffull<<base));} else if(l=='q'){r=lsb(b.p[c][R]&(0xffull<<base));} else r=base+l-'a';
    b.cr[c][r<k]=r; }
  if(ep!="-"&&ep.size()==2)b.ep=(ep[1]-'1')*8+ep[0]-'a'; return b; }
int main(int ac,char**av){ init(); std::string mode=av[1],line; std::vector<std::pair<std::string,Pos>> v;
  while(std::getline(std::cin,line)){ auto i=line.find(' '); v.push_back({line.substr(0,i),parse(line.substr(i+1))}); }
  std::atomic<size_t> nx{0}; std::mutex mu; int nt=std::max(1u,std::thread::hardware_concurrency()-2); std::vector<std::thread> th;
  for(int t=0;t<nt;t++)th.emplace_back([&]{ for(size_t i;(i=nx++)<v.size();){ std::ostringstream o; o<<v[i].first;
    if(mode=="perft"){ for(int d=1;d<=atoi(av[2]);d++)o<<' '<<perft(v[i].second,d); }
    else{ int found=0; for(int d=atoi(av[2]);d<=atoi(av[3])&&!found;d++){ Res r; Move p[32]; search(v[i].second,d,p,0,r); o<<" ply"<<d<<" lines="<<r.lines<<" mates="<<r.mates;
        if(r.mates){found=d; std::string fn=std::string(av[4])+"/"+v[i].first+".txt"; FILE*f=fopen(fn.c_str(),"w"); fwrite(r.out.data(),1,r.out.size(),f); fclose(f);} } }
    std::lock_guard<std::mutex> g(mu); std::cout<<o.str()<<std::endl; } });
  for(auto&t:th)t.join(); }
