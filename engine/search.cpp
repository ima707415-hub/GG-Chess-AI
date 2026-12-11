#include "search.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <limits>
#include <vector>

namespace gg {
namespace {
constexpr int INF = 32000;
constexpr int MATE = 30000;
constexpr int MAX_PLY = 128;
constexpr std::size_t TT_SIZE = 1u << 18;
enum Bound : std::uint8_t { Exact, Lower, Upper };
struct TTEntry { std::uint64_t key=0; Move move{}; int score=0; int depth=-1; Bound bound=Exact; };
std::array<TTEntry, TT_SIZE> table{};
std::array<std::array<Move,2>, MAX_PLY> killers{};
std::array<std::array<int,128>,2> history{};
std::uint64_t nodes=0;

bool white(char p) { return p>='A' && p<='Z'; }
int value(char p) {
    switch(static_cast<char>(std::tolower(static_cast<unsigned char>(p)))) {
        case 'p': return 100; case 'n': return 320; case 'b': return 335;
        case 'r': return 500; case 'q': return 950; default: return 0;
    }
}
std::uint64_t hash(const Position& p) {
    std::uint64_t h=1469598103934665603ULL;
    auto mix=[&h](unsigned char x){ h^=x; h*=1099511628211ULL; };
    for(int s=0;s<128;++s) if(!(s&0x88)) mix(static_cast<unsigned char>(p.board[s]));
    mix(p.whiteToMove?1:0); mix(static_cast<unsigned char>(p.castling));
    mix(static_cast<unsigned char>(p.epSquare+1));
    return h;
}
int evaluate(const Position& p) {
    int score=0;
    for(int s=0;s<128;++s) if(!(s&0x88) && p.board[s]!='.') {
        const char pc=p.board[s]; const int v=value(pc);
        const int file=s&7, rank=s>>4;
        const int advance=white(pc)?rank:7-rank;
        int positional=0;
        switch(static_cast<char>(std::tolower(static_cast<unsigned char>(pc)))) {
            case 'p': positional=advance*7 + (file>=2&&file<=5?4:0); break;
            case 'n': positional= (3-(std::abs(3-file)+std::abs(3-rank)))*8; break;
            case 'b': positional= (3-(std::abs(3-file)+std::abs(3-rank)))*4; break;
            case 'r': positional=advance*2; break;
            case 'q': positional= (3-(std::abs(3-file)+std::abs(3-rank)))*2; break;
            default: positional=0; break;
        }
        score += white(pc)?v+positional:-(v+positional);
    }
    return p.whiteToMove?score:-score;
}
bool same(const Move& a,const Move& b) { return a.from==b.from&&a.to==b.to&&a.promotion==b.promotion; }
int moveScore(const Position& p,const Move& m,const Move& ttMove,int ply) {
    if(same(m,ttMove)) return 2000000;
    char victim=p.board[m.to], attacker=p.board[m.from];
    if(victim!='.' || (std::tolower(static_cast<unsigned char>(attacker))=='p' && m.to==p.epSquare && (m.from&7)!=(m.to&7)))
        return 1000000 + value(victim)*16 - value(attacker);
    if(m.promotion) return 900000 + value(m.promotion);
    if(ply<MAX_PLY && same(m,killers[ply][0])) return 800000;
    if(ply<MAX_PLY && same(m,killers[ply][1])) return 700000;
    return history[p.whiteToMove?0:1][m.to];
}
void order(const Position& p,std::vector<Move>& moves,const Move& ttMove,int ply) {
    std::stable_sort(moves.begin(),moves.end(),[&](const Move& a,const Move& b){
        return moveScore(p,a,ttMove,ply)>moveScore(p,b,ttMove,ply);
    });
}
int qsearch(Position& p,int alpha,int beta,int ply) {
    ++nodes;
    const bool check=p.inCheck(p.whiteToMove);
    if(!check) {
        const int stand=evaluate(p);
        if(stand>=beta) return beta;
        if(stand>alpha) alpha=stand;
    }
    if(ply>=MAX_PLY-1) return evaluate(p);
    auto moves=p.legalMoves();
    if(moves.empty()) return check?-MATE+ply:0;
    if(!check) {
        moves.erase(std::remove_if(moves.begin(),moves.end(),[&](const Move& m){
            return p.board[m.to]=='.' && !(std::tolower(static_cast<unsigned char>(p.board[m.from]))=='p' &&
                m.to==p.epSquare && (m.from&7)!=(m.to&7)) && !m.promotion;
        }),moves.end());
    }
    order(p,moves,Move{},ply);
    for(const Move& m:moves) {
        Position child=p; child.makeMove(m);
        const int score=-qsearch(child,-beta,-alpha,ply+1);
        if(score>=beta) return beta;
        if(score>alpha) alpha=score;
    }
    return alpha;
}
int negamax(Position& p,int depth,int alpha,int beta,int ply) {
    if(ply>=MAX_PLY-1) return evaluate(p);
    if(depth<=0) return qsearch(p,alpha,beta,ply);
    ++nodes;
    const int originalAlpha=alpha;
    const std::uint64_t key=hash(p);
    TTEntry& entry=table[key%TT_SIZE];
    Move ttMove{};
    if(entry.key==key) {
        ttMove=entry.move;
        if(entry.depth>=depth) {
            const int s=entry.score> MATE-MAX_PLY?entry.score-ply:
                        entry.score<-MATE+MAX_PLY?entry.score+ply:entry.score;
            if(entry.bound==Exact) return s;
            if(entry.bound==Lower && s>=beta) return s;
            if(entry.bound==Upper && s<=alpha) return s;
        }
    }
    auto moves=p.legalMoves();
    if(moves.empty()) return p.inCheck(p.whiteToMove)?-MATE+ply:0;
    order(p,moves,ttMove,ply);
    int best=-INF;
    Move bestMove=moves.front();
    for(const Move& m:moves) {
        Position child=p; child.makeMove(m);
        const int score=-negamax(child,depth-1,-beta,-alpha,ply+1);
        if(score>best) { best=score; bestMove=m; }
        if(score>alpha) alpha=score;
        if(alpha>=beta) {
            const char moving=p.board[m.from];
            const bool quiet=p.board[m.to]=='.' && !m.promotion;
            if(quiet && ply<MAX_PLY) {
                if(!same(m,killers[ply][0])) { killers[ply][1]=killers[ply][0]; killers[ply][0]=m; }
                int& h=history[p.whiteToMove?0:1][m.to];
                h=std::min(100000,h+depth*depth);
            }
            break;
        }
    }
    entry.key=key; entry.move=bestMove; entry.depth=depth;
    entry.score=best> MATE-MAX_PLY?best+ply:best<-MATE+MAX_PLY?best-ply:best;
    entry.bound=best<=originalAlpha?Upper:best>=beta?Lower:Exact;
    return best;
}
}

SearchResult search(Position& position,int depth) {
    nodes=0;
    for(auto& k:killers) { k[0]=Move{}; k[1]=Move{}; }
    for(auto& side:history) side.fill(0);
    SearchResult result;
    auto legal=position.legalMoves();
    if(legal.empty()) return result;
    result.bestMove=legal.front();
    for(int d=1;d<=depth;++d) {
        int alpha=-INF, beta=INF, best=-INF;
        Move iterationBest=result.bestMove;
        const std::uint64_t key=hash(position);
        Move ttMove=table[key%TT_SIZE].key==key?table[key%TT_SIZE].move:Move{};
        order(position,legal,ttMove,0);
        for(const Move& m:legal) {
            Position child=position; child.makeMove(m);
            const int score=-negamax(child,d-1,-beta,-alpha,1);
            if(score>best) { best=score; iterationBest=m; }
            if(score>alpha) alpha=score;
        }
        result.bestMove=iterationBest;
        result.score=best;
        result.completedDepth=d;
    }
    result.nodes=nodes;
    return result;
}
}
