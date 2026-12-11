#include "chess.hpp"
#include <cctype>
#include <sstream>

namespace gg {
namespace {
constexpr int knightDirs[8] = {-33,-31,-18,-14,14,18,31,33};
constexpr int bishopDirs[4] = {-17,-15,15,17};
constexpr int rookDirs[4] = {-16,-1,1,16};
constexpr int kingDirs[8] = {-17,-16,-15,-1,1,15,16,17};
bool whitePiece(char p) { return p >= 'A' && p <= 'Z'; }
bool blackPiece(char p) { return p >= 'a' && p <= 'z'; }
bool own(char p, bool white) { return white ? whitePiece(p) : blackPiece(p); }
char lower(char p) { return static_cast<char>(std::tolower(static_cast<unsigned char>(p))); }
char upper(char p) { return static_cast<char>(std::toupper(static_cast<unsigned char>(p))); }
void add(std::vector<Move>& v, int from, int to, char promo = 0) { v.push_back({from,to,promo}); }
}

Position::Position() { loadFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"); }

int squareFromString(const std::string& s) {
    if (s.size() != 2 || s[0] < 'a' || s[0] > 'h' || s[1] < '1' || s[1] > '8') return -1;
    return (s[1]-'1')*16 + (s[0]-'a');
}
std::string squareToString(int sq) {
    if (sq < 0 || (sq & 0x88)) return "-";
    return std::string{static_cast<char>('a'+(sq&7)), static_cast<char>('1'+(sq>>4))};
}
std::string moveToUci(const Move& m) {
    std::string s = squareToString(m.from) + squareToString(m.to);
    if (m.promotion) s += static_cast<char>(std::tolower(static_cast<unsigned char>(m.promotion)));
    return s;
}
bool Position::loadFEN(const std::string& fen) {
    std::istringstream in(fen);
    std::string placement, side, castle, ep, half, full, extra;
    if (!(in >> placement >> side >> castle >> ep >> half >> full) || (in >> extra))
        return false;
    char parsedBoard[128];
    for (char& p : parsedBoard) p='.';
    int rank=7, file=0;
    for (char c : placement) {
        if (c=='/') { if (file!=8 || rank==0) return false; --rank; file=0; }
        else if (c>='1' && c<='8') { file += c-'0'; if (file>8) return false; }
        else if (std::string("pnbrqkPNBRQK").find(c)!=std::string::npos) {
            if (file>=8) return false;
            parsedBoard[rank*16+file]=c; ++file;
        } else return false;
    }
    if (rank!=0 || file!=8 || (side!="w" && side!="b")) return false;
    int parsedCastling=0;
    if (castle!="-") for(char c:castle) {
        int bit=c=='K'?1:c=='Q'?2:c=='k'?4:c=='q'?8:0;
        if(!bit || (parsedCastling&bit)) return false;
        parsedCastling|=bit;
    }
    const int parsedEp=ep=="-"?-1:squareFromString(ep);
    if(ep!="-" && parsedEp<0) return false;
    int parsedHalf=0, parsedFull=0;
    try {
        std::size_t usedHalf=0, usedFull=0;
        parsedHalf=std::stoi(half,&usedHalf); parsedFull=std::stoi(full,&usedFull);
        if(usedHalf!=half.size() || usedFull!=full.size() || parsedHalf<0 || parsedFull<1) return false;
    } catch (...) { return false; }
    int whiteKings=0, blackKings=0;
    for(int sq=0;sq<128;++sq) if(!(sq&0x88)) {
        if(parsedBoard[sq]=='K') ++whiteKings;
        if(parsedBoard[sq]=='k') ++blackKings;
    }
    if(whiteKings!=1 || blackKings!=1) return false;
    for(int i=0;i<128;++i) board[i]=parsedBoard[i];
    whiteToMove=side=="w"; castling=parsedCastling; epSquare=parsedEp;
    halfmove=parsedHalf; fullmove=parsedFull;
    return true;
}
std::string Position::toFEN() const {
    std::string s;
    for(int r=7;r>=0;--r) {
        int empty=0;
        for(int f=0;f<8;++f) {
            char p=board[r*16+f];
            if(p=='.') ++empty;
            else { if(empty) { s+=char('0'+empty); empty=0; } s+=p; }
        }
        if(empty) s+=char('0'+empty);
        if(r) s+='/';
    }
    s += whiteToMove ? " w " : " b ";
    std::string c;
    if(castling&1)c+='K'; if(castling&2)c+='Q'; if(castling&4)c+='k'; if(castling&8)c+='q';
    s += c.empty()?"-":c;
    s += " " + (epSquare<0?std::string("-"):squareToString(epSquare));
    s += " " + std::to_string(halfmove) + " " + std::to_string(fullmove);
    return s;
}
bool Position::isAttacked(int sq, bool byWhite) const {
    int pawnFrom = byWhite ? -16 : 16;
    for(int df : {-1,1}) { int x=sq+pawnFrom+df; if(!(x&0x88) && board[x]==(byWhite?'P':'p')) return true; }
    for(int d:knightDirs) { int x=sq+d; if(!(x&0x88) && board[x]==(byWhite?'N':'n')) return true; }
    for(int d:kingDirs) { int x=sq+d; if(!(x&0x88) && board[x]==(byWhite?'K':'k')) return true; }
    for(int d:bishopDirs) {
        for(int x=sq+d;!(x&0x88);x+=d) {
            char p=board[x]; if(p!='.') { if(own(p,byWhite) && (lower(p)=='b'||lower(p)=='q')) return true; break; }
        }
    }
    for(int d:rookDirs) {
        for(int x=sq+d;!(x&0x88);x+=d) {
            char p=board[x]; if(p!='.') { if(own(p,byWhite) && (lower(p)=='r'||lower(p)=='q')) return true; break; }
        }
    }
    return false;
}
bool Position::inCheck(bool white) const {
    char king=white?'K':'k';
    for(int sq=0;sq<128;++sq) if(!(sq&0x88) && board[sq]==king) return isAttacked(sq,!white);
    return true;
}
bool Position::makeMove(const Move& m) {
    if(m.from<0||m.to<0||(m.from&0x88)||(m.to&0x88)) return false;
    char p=board[m.from]; if(p=='.'||!own(p,whiteToMove)) return false;
    char captured=board[m.to];
    int oldEp=epSquare;
    board[m.to]=p; board[m.from]='.';
    if(lower(p)=='p' && m.to==oldEp && captured=='.' && (m.from&7)!=(m.to&7)) {
        int capSq=m.to+(whiteToMove?-16:16); captured=board[capSq]; board[capSq]='.';
    }
    if(m.promotion) board[m.to]=whiteToMove?upper(m.promotion):lower(m.promotion);
    if(lower(p)=='k' && (m.to-m.from==2 || m.from-m.to==2)) {
        int rookFrom=m.to>m.from?m.from+3:m.from-4;
        int rookTo=m.to>m.from?m.from+1:m.from-1;
        board[rookTo]=board[rookFrom]; board[rookFrom]='.';
    }
    if(p=='K') castling&=~3; if(p=='k') castling&=~12;
    if(m.from==0||m.to==0) castling&=~2; if(m.from==7||m.to==7) castling&=~1;
    if(m.from==112||m.to==112) castling&=~8; if(m.from==119||m.to==119) castling&=~4;
    epSquare=-1;
    if(lower(p)=='p' && (m.to-m.from==32 || m.from-m.to==32)) epSquare=(m.from+m.to)/2;
    halfmove=(lower(p)=='p'||captured!='.')?0:halfmove+1;
    if(!whiteToMove) ++fullmove;
    whiteToMove=!whiteToMove;
    return true;
}
std::vector<Move> Position::legalMoves() {
    std::vector<Move> pseudo, legal;
    bool w=whiteToMove;
    for(int from=0;from<128;++from) {
        if(from&0x88) { from+=7; continue; }
        char p=board[from]; if(p=='.'||!own(p,w)) continue;
        char t=lower(p);
        if(t=='p') {
            int dir=w?16:-16, start=w?1:6, promo=w?7:0;
            int one=from+dir;
            if(!(one&0x88)&&board[one]=='.') {
                if((one>>4)==promo) for(char q:std::string("qrbn")) add(pseudo,from,one,q);
                else { add(pseudo,from,one); int two=from+2*dir; if((from>>4)==start&&board[two]=='.') add(pseudo,from,two); }
            }
            for(int df:{-1,1}) { int to=from+dir+df; if(to&0x88) continue;
                if(board[to]!='.'&&!own(board[to],w)) { if((to>>4)==promo) for(char q:std::string("qrbn")) add(pseudo,from,to,q); else add(pseudo,from,to); }
                else if(to==epSquare) add(pseudo,from,to);
            }
        } else if(t=='n') {
            for(int d:knightDirs){int to=from+d;if(!(to&0x88)&&!own(board[to],w))add(pseudo,from,to);}
        } else if(t=='k') {
            for(int d:kingDirs){int to=from+d;if(!(to&0x88)&&!own(board[to],w))add(pseudo,from,to);}
            if(w && from==4 && !inCheck(true)) {
                if((castling&1)&&board[5]=='.'&&board[6]=='.'&&board[7]=='R'&&!isAttacked(5,false)&&!isAttacked(6,false)) add(pseudo,4,6);
                if((castling&2)&&board[3]=='.'&&board[2]=='.'&&board[1]=='.'&&board[0]=='R'&&!isAttacked(3,false)&&!isAttacked(2,false)) add(pseudo,4,2);
            }
            if(!w && from==116 && !inCheck(false)) {
                if((castling&4)&&board[117]=='.'&&board[118]=='.'&&board[119]=='r'&&!isAttacked(117,true)&&!isAttacked(118,true)) add(pseudo,116,118);
                if((castling&8)&&board[115]=='.'&&board[114]=='.'&&board[113]=='.'&&board[112]=='r'&&!isAttacked(115,true)&&!isAttacked(114,true)) add(pseudo,116,114);
            }
        } else {
            const int* dirs=t=='b'?bishopDirs:t=='r'?rookDirs:kingDirs;
            int count=t=='b'||t=='r'?4:8;
            for(int i=0;i<count;++i) { int d=dirs[i]; for(int to=from+d;!(to&0x88);to+=d) { if(own(board[to],w)) break; add(pseudo,from,to); if(board[to]!='.') break; if(t=='q' && i>=4) {} } }
        }
    }
    for(const Move& m:pseudo) { Position next=*this; next.makeMove(m); if(!next.inCheck(w)) legal.push_back(m); }
    return legal;
}
bool parseUciMove(Position& pos,const std::string& text,Move& out) {
    if(text.size()<4) return false;
    int from=squareFromString(text.substr(0,2)),to=squareFromString(text.substr(2,2));
    if(from<0||to<0)return false;
    char promo=text.size()>4?static_cast<char>(std::tolower(static_cast<unsigned char>(text[4]))):0;
    for(const Move& m:pos.legalMoves()) if(m.from==from&&m.to==to&&m.promotion==promo){out=m;return true;}
    return false;
}
long long perft(Position& pos,int depth) {
    if(depth==0)return 1;
    auto moves=pos.legalMoves(); long long nodes=0;
    for(const auto& m:moves){Position child=pos;child.makeMove(m);nodes+=perft(child,depth-1);}
    return nodes;
}
}
