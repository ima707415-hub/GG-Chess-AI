#include "chess.hpp"
#include "search.hpp"
#include <algorithm>
#include <iostream>
#include <sstream>
#include <string>

namespace {
void setPosition(gg::Position& p,const std::string& line) {
    std::istringstream in(line); std::string token; in>>token>>token;
    if(token=="startpos") p=gg::Position();
    else if(token=="fen") {
        std::string fen,part;
        for(int i=0;i<6&&in>>part;++i){if(i)fen+=' ';fen+=part;}
        gg::Position candidate;
        if(candidate.loadFEN(fen)) p=candidate;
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
        gg::Position p; int d=std::stoi(argv[2]);
        if(d<0||d>8) return 2;
        std::cout<<gg::perft(p,d)<<"\n"; return 0;
    }
    if(argc==2 && std::string(argv[1])=="--selftest") {
        gg::Position p;
        const long long startExpected[]={1,20,400,8902,197281};
        for(int d=0;d<=4;++d) {
            const auto actual=gg::perft(p,d);
            std::cout<<"startpos perft "<<d<<": "<<actual<<" (expected "<<startExpected[d]<<")\\n";
            if(actual!=startExpected[d]) return 1;
        }
        const std::string kiwipete="r3k2r/p1ppqpb1/bn2pnp1/2pP4/1p2P3/2N2N2/PPQBBPPP/R3K2R w KQkq - 0 1";
        if(!p.loadFEN(kiwipete)) return 2;
        for(const auto& m:p.legalMoves()) std::cout<<"kiwi move: "<<gg::moveToUci(m)<<"\\n";
        const long long kiwiExpected[]={48,2039,97862};
        for(int d=1;d<=3;++d) {
            const auto actual=gg::perft(p,d);
            std::cout<<"kiwipete perft "<<d<<": "<<actual<<" (expected "<<kiwiExpected[d-1]<<")\\n";
            if(actual!=kiwiExpected[d-1]) return 3;
        }
        const std::string before=p.toFEN();
        if(p.loadFEN("this is not a FEN") || p.toFEN()!=before) return 4;
        return 0;
    }
    gg::Position pos;
    std::string line;
    while(std::getline(std::cin,line)) {
        std::istringstream in(line); std::string cmd; in>>cmd;
        if(cmd=="uci") {
            std::cout<<"id name GG Chess AI 0.2.0\nid author 777GDONLINE\nuciok\n"<<std::flush;
        } else if(cmd=="isready") std::cout<<"readyok\n"<<std::flush;
        else if(cmd=="ucinewgame") pos=gg::Position();
        else if(cmd=="position") setPosition(pos,line);
        else if(cmd=="go") {
            int depth=6; std::string t;
            while(in>>t) if(t=="depth" && in>>depth) break;
            depth=std::clamp(depth,1,20);
            auto legal=pos.legalMoves();
            if(legal.empty()) std::cout<<"bestmove 0000\n"<<std::flush;
            else {
                const auto result=gg::search(pos,depth);
                std::cout<<"info depth "<<result.completedDepth<<" score cp "<<result.score
                         <<" nodes "<<result.nodes<<"\nbestmove "<<gg::moveToUci(result.bestMove)
                         <<"\n"<<std::flush;
            }
        } else if(cmd=="quit") break;
        else if(cmd=="stop") {}
    }
    return 0;
}
