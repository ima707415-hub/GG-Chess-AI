#include "chess.hpp"
#include "search.hpp"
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
        auto checkPerft=[&](const std::string& name,const std::string& fen,
                            const long long* expected,int maxDepth) {
            if(!p.loadFEN(fen)) {
                std::cerr<<name<<": invalid test FEN\\n";
                return false;
            }
            for(int d=1;d<=maxDepth;++d) {
                const auto actual=gg::perft(p,d);
                std::cout<<name<<" perft "<<d<<": "<<actual
                         <<" (expected "<<expected[d-1]<<")\\n";
                if(actual!=expected[d-1]) return false;
            }
            return true;
        };
        const long long startExpected[]={20,400,8902,197281};
        p=gg::Position();
        for(int d=1;d<=4;++d) {
            const auto actual=gg::perft(p,d);
            std::cout<<"startpos perft "<<d<<": "<<actual
                     <<" (expected "<<startExpected[d-1]<<")\\n";
            if(actual!=startExpected[d-1]) return 1;
        }
        const long long kiwiExpected[]={48,2039,97862};
        if(!checkPerft("kiwipete",
            "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
            kiwiExpected,3)) return 2;
        const long long position3Expected[]={14,191,2812};
        if(!checkPerft("position3",
            "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
            position3Expected,3)) return 3;
        const long long position4Expected[]={6,264,9467};
        if(!checkPerft("position4",
            "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
            position4Expected,3)) return 4;
        const long long position5Expected[]={44,1486,62379};
        if(!checkPerft("position5",
            "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8",
            position5Expected,3)) return 5;
        const std::string before=p.toFEN();
        if(p.loadFEN("this is not a FEN") || p.toFEN()!=before) return 6;

        // A fifty-move draw can be claimed at the root before choosing a move.
        gg::Position drawPosition;
        if(!drawPosition.loadFEN("4k3/8/8/8/8/8/8/4K2R w - - 100 1")) return 7;
        const auto drawResult=gg::search(drawPosition,3);
        if(drawResult.score!=0 || drawResult.completedDepth!=0 ||
           drawResult.bestMove.from<0) return 8;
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
