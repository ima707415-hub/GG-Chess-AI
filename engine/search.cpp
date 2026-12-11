#include "search.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <cstdlib>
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
struct ZobristKeys {
    std::array<std::array<std::uint64_t,12>,128> piece{};
    std::uint64_t side=0;
    std::array<std::uint64_t,16> castling{};
    std::array<std::uint64_t,8> epFile{};
    std::array<std::uint64_t,101> halfmove{};
};
std::uint64_t splitmix64(std::uint64_t& state) {
    std::uint64_t z=(state+=0x9e3779b97f4a7c15ULL);
    z=(z^(z>>30))*0xbf58476d1ce4e5b9ULL;
    z=(z^(z>>27))*0x94d049bb133111ebULL;
    return z^(z>>31);
}
const ZobristKeys& zobrist() {
    static const ZobristKeys keys=[] {
        ZobristKeys k;
        std::uint64_t seed=0x777D0B11A1E5ULL;
        for(auto& square:k.piece) for(auto& value:square) value=splitmix64(seed);
        k.side=splitmix64(seed);
        for(auto& value:k.castling) value=splitmix64(seed);
        for(auto& value:k.epFile) value=splitmix64(seed);
        for(auto& value:k.halfmove) value=splitmix64(seed);
        return k;
    }();
    return keys;
}
int pieceIndex(char p) {
    switch(p) {
        case 'P': return 0; case 'N': return 1; case 'B': return 2;
        case 'R': return 3; case 'Q': return 4; case 'K': return 5;
        case 'p': return 6; case 'n': return 7; case 'b': return 8;
        case 'r': return 9; case 'q': return 10; case 'k': return 11;
        default: return -1;
    }
}
std::uint64_t hash(const Position& p) {
    const auto& keys=zobrist();
    std::uint64_t h=keys.castling[static_cast<unsigned>(p.castling)&15U];
    for(int s=0;s<128;++s) if(!(s&0x88)) {
        const int index=pieceIndex(p.board[s]);
        if(index>=0) h^=keys.piece[s][index];
    }
    if(!p.whiteToMove) h^=keys.side;
    if(p.epSquare>=0) h^=keys.epFile[p.epSquare&7];
    h^=keys.halfmove[static_cast<std::size_t>(std::min(p.halfmove,100))];
    return h;
}
int evaluate(const Position& p) {
    int score=0;
    int pawnFiles[2][8]{};
    int bishops[2]{};
    int nonPawnMaterial=0;

    for(int s=0;s<128;++s) if(!(s&0x88) && p.board[s]!='.') {
        const char pc=p.board[s];
        const bool isWhite=white(pc);
        const int side=isWhite?0:1;
        const int file=s&7, rank=s>>4;
        const int advance=isWhite?rank:7-rank;
        const char type=static_cast<char>(std::tolower(static_cast<unsigned char>(pc)));
        const int v=value(pc);
        int positional=0;
        switch(type) {
            case 'p':
                ++pawnFiles[side][file];
                positional=advance*7 + (file>=2&&file<=5?4:0);
                break;
            case 'n':
                positional=(6-(std::abs(3-file)+std::abs(3-rank)))*9;
                nonPawnMaterial+=v;
                break;
            case 'b':
                positional=(6-(std::abs(3-file)+std::abs(3-rank)))*5;
                ++bishops[side];
                nonPawnMaterial+=v;
                break;
            case 'r':
                positional=advance*2;
                nonPawnMaterial+=v;
                break;
            case 'q':
                positional=(6-(std::abs(3-file)+std::abs(3-rank)))*2;
                nonPawnMaterial+=v;
                break;
            default:
                break;
        }
        score += isWhite?v+positional:-(v+positional);
    }

    // Pawn structure: doubled and isolated pawns are long-term weaknesses.
    for(int side=0;side<2;++side) {
        const bool sideWhite=side==0;
        for(int file=0;file<8;++file) {
            if(pawnFiles[side][file]>1)
                score+=(sideWhite?-1:1)*14*(pawnFiles[side][file]-1);
            if(pawnFiles[side][file]>0 &&
               (file==0||pawnFiles[side][file-1]==0) &&
               (file==7||pawnFiles[side][file+1]==0))
                score+=(sideWhite?-1:1)*12*pawnFiles[side][file];
        }
    }

    // Passed pawns gain value as they approach promotion.
    for(int s=0;s<128;++s) if(!(s&0x88) && (p.board[s]=='P'||p.board[s]=='p')) {
        const bool isWhite=p.board[s]=='P';
        const int file=s&7, rank=s>>4;
        bool passed=true;
        for(int enemy=0;enemy<128;++enemy) if(!(enemy&0x88) && p.board[enemy]==(isWhite?'p':'P')) {
            const int enemyFile=enemy&7, enemyRank=enemy>>4;
            if(std::abs(enemyFile-file)<=1 &&
               (isWhite?enemyRank>rank:enemyRank<rank)) {
                passed=false;
                break;
            }
        }
        if(passed) {
            const int advance=isWhite?rank:7-rank;
            const int bonus=8+advance*advance*3;
            score+=isWhite?bonus:-bonus;
        }
    }

    // Bishop pair and rook activity on open or semi-open files.
    if(bishops[0]>=2) score+=28;
    if(bishops[1]>=2) score-=28;
    for(int s=0;s<128;++s) if(!(s&0x88) && (p.board[s]=='R'||p.board[s]=='r')) {
        const bool isWhite=p.board[s]=='R';
        const int file=s&7;
        if(pawnFiles[0][file]==0 && pawnFiles[1][file]==0)
            score+=isWhite?18:-18;
        else if(pawnFiles[isWhite?0:1][file]==0)
            score+=isWhite?10:-10;
    }

    // In simplified positions, centralize the king; otherwise keep it safer.
    const int kingSquare[2]={-1,-1};
    (void)kingSquare;
    const bool endgame=nonPawnMaterial<=2600;
    for(int s=0;s<128;++s) if(!(s&0x88) && (p.board[s]=='K'||p.board[s]=='k')) {
        const bool isWhite=p.board[s]=='K';
        const int center=6-(std::abs(3-(s&7))+std::abs(3-(s>>4)));
        const int rank=(s>>4);
        const int kingBonus=endgame?center*8:((isWhite?rank<=1:rank>=6)?12:0);
        score+=isWhite?kingBonus:-kingBonus;
    }
    return p.whiteToMove?score:-score;
}
bool same(const Move& a,const Move& b) { return a.from==b.from&&a.to==b.to&&a.promotion==b.promotion; }
int moveScore(const Position& p,const Move& m,const Move& ttMove,int ply) {
    if(same(m,ttMove)) return 2000000;
    char victim=p.board[m.to], attacker=p.board[m.from];
    if(victim!='.' || (std::tolower(static_cast<unsigned char>(attacker))=='p' && m.to==p.epSquare && (m.from&7)!=(m.to&7))) {
        const int victimValue = victim=='.' ? 100 : value(victim);
        return 1000000 + victimValue*16 - value(attacker);
    }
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
    if(p.halfmove>=100) {
        if(!p.inCheck(p.whiteToMove)) return 0;
        if(p.legalMoves().empty()) return -MATE+ply;
        return 0;
    }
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
    if(p.halfmove>=100) {
        if(!p.inCheck(p.whiteToMove)) return 0;
        if(p.legalMoves().empty()) return -MATE+ply;
        return 0;
    }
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
    const bool nodeInCheck=p.inCheck(p.whiteToMove);
    int moveNumber=0;
    for(const Move& m:moves) {
        ++moveNumber;
        const bool enPassant = std::tolower(static_cast<unsigned char>(p.board[m.from]))=='p' &&
                               m.to==p.epSquare && (m.from&7)!=(m.to&7);
        const bool quiet = p.board[m.to]=='.' && !enPassant && !m.promotion;
        Position child=p; child.makeMove(m);
        int score;
        if(moveNumber==1) {
            score=-negamax(child,depth-1,-beta,-alpha,ply+1);
        } else {
            int reduction=0;
            if(depth>=3 && moveNumber>=4 && quiet && !nodeInCheck)
                reduction=1 + (moveNumber>=8 && depth>=5 ? 1 : 0);
            score=-negamax(child,depth-1-reduction,-alpha-1,-alpha,ply+1);
            if(score>alpha && reduction>0)
                score=-negamax(child,depth-1,-alpha-1,-alpha,ply+1);
            if(score>alpha && score<beta)
                score=-negamax(child,depth-1,-beta,-alpha,ply+1);
        }
        if(score>best) { best=score; bestMove=m; }
        if(score>alpha) alpha=score;
        if(alpha>=beta) {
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

    // A player may claim a draw before moving once the fifty-move
    // threshold is reached. Checkmate still takes precedence because
    // the no-legal-moves case above is handled first.
    if(position.halfmove>=100) {
        result.score=0;
        return result;
    }

    int previousScore=0;
    for(int d=1;d<=depth;++d) {
        int window=d>=4?30:INF;
        int alpha=d>=4?std::max(-INF,previousScore-window):-INF;
        int beta=d>=4?std::min(INF,previousScore+window):INF;
        int best=-INF;
        Move iterationBest=result.bestMove;
        for(;;) {
            best=-INF;
            int moveNumber=0;
            const std::uint64_t key=hash(position);
            Move ttMove=table[key%TT_SIZE].key==key?table[key%TT_SIZE].move:Move{};
            order(position,legal,ttMove,0);
            int localAlpha=alpha;
            for(const Move& m:legal) {
                ++moveNumber;
                Position child=position; child.makeMove(m);
                int score;
                if(moveNumber==1) {
                    score=-negamax(child,d-1,-beta,-localAlpha,1);
                } else {
                    score=-negamax(child,d-1,-localAlpha-1,-localAlpha,1);
                    if(score>localAlpha && score<beta)
                        score=-negamax(child,d-1,-beta,-localAlpha,1);
                }
                if(score>best) { best=score; iterationBest=m; }
                if(score>localAlpha) localAlpha=score;
            }
            if(best<=alpha && alpha>-INF) {
                window=std::min(INF,window*2);
                alpha=std::max(-INF,previousScore-window);
                continue;
            }
            if(best>=beta && beta<INF) {
                window=std::min(INF,window*2);
                beta=std::min(INF,previousScore+window);
                continue;
            }
            break;
        }
        result.bestMove=iterationBest;
        result.score=best;
        result.completedDepth=d;
        previousScore=best;
    }
    result.nodes=nodes;
    return result;
}
}
