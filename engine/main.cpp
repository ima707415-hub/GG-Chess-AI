#include "chess.hpp"
#include <algorithm>
#include <cctype>
#include <iostream>
#include <sstream>
#include <string>

namespace {
int pieceValue(char p) {
    switch (static_cast<char>(std::tolower(static_cast<unsigned char>(p)))) {
        case 'p': return 100; case 'n': return 320; case 'b': return 330;
        case 'r': return 500; case 'q': return 900; default: return 0;
    }
}
int evaluate(const gg::Position& p) {
    int score=0;
    for(int sq=0;sq<128;++sq) if(!(sq&0x88)&&p.board[sq]!='.') {
        int v=pieceValue(p.board[sq]); score += (p.board[sq]>='A'&&p.board[sq]<='Z')?v:-v;
    }
    return p.whiteToMove?score:-score;
}
int negamax(gg::Position& p,int depth,int alpha,int beta) {
    if(depth==0)return evaluate(p);
    auto moves=p.legalMoves();
    if(moves.empty()) return p.inCheck(p.whiteToMove)?-100000-depth:0;
    int best=-1000000;
    for(const auto& m:moves) {
        gg::Position child=p; child.makeMove(m);
        int score=-negamax(child,depth-1,-beta,-alpha);
        best=std::max(best,score); alpha=std::max(alpha,score);
        if(alpha>=beta)break;
    }
    return best;
}
gg::Move search(gg::Position& p,int depth) {
    auto moves=p.legalMoves(); gg::Move best=moves.empty()?gg::Move{}:moves.front();
    int alpha=-1000000;
    for(const auto& m:moves) {
        gg::Position child=p; child.makeMove(m);
        int score=-negamax(child,depth-1,-1000000,-alpha);
        if(score>alpha){alpha=score;best=m;}
    }
    return best;
}
void setPosition(gg::Position& p,const std::string& line) {
    std::istringstream in(line); std::string token; in>>token; in>>token;
    if(token=="startpos") p=gg::Position();
    else if(token=="fen") {
        std::string fen,part;
        for(int i=0;i<6&&in>>part;++i){if(i)fen+=' ';fen+=part;}
        p.loadFEN(fen);
    }
    if(in>>token && token=="moves") while(in>>token) {
        gg::Move m; if(gg::parseUciMove(p,token,m)) p.makeMove(m); else break;
    }
}
}
int main(int argc,char** argv) {
    if(argc==2 && std::string(argv[1])=="--perft") {
        gg::Position p; std::cout<<gg::perft(p,1)<<"\n"; return 0;
    }
    if(argc==3 && std::string(argv[1])=="--perft") {
        gg::Position p; int d=std::stoi(argv[2]); auto n=gg::perft(p,d); std::cout<<n<<"\n"; return 0;
    }
    gg::Position pos;
    std::string line;
    while(std::getline(std::cin,line)) {
        std::istringstream in(line); std::string cmd; in>>cmd;
        if(cmd=="uci") { std::cout<<"id name GG Chess AI 0.1.0\nid author 777GDONLINE\nuciok\n"<<std::flush; }
        else if(cmd=="isready") std::cout<<"readyok\n"<<std::flush;
        else if(cmd=="ucinewgame") pos=gg::Position();
        else if(cmd=="position") setPosition(pos,line);
        else if(cmd=="go") {
            int depth=5; std::string t;
            while(in>>t) if(t=="depth" && in>>depth) break;
            depth=std::clamp(depth,1,10);
            auto moves=pos.legalMoves();
            if(moves.empty()) std::cout<<"bestmove 0000\n"<<std::flush;
            else std::cout<<"bestmove "<<gg::moveToUci(search(pos,depth))<<"\n"<<std::flush;
        }
        else if(cmd=="quit") break;
        else if(cmd=="stop") {}
    }
    return 0;
}
