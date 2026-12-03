#include "game.hpp"
#include <iostream>
#include <stdexcept>
using namespace scoop;
int checked=0;
void check(bool condition,const char* label){++checked;if(!condition)throw std::runtime_error(label);}
template<class F>void rejects(F f,const char* label){bool threw=false;try{f();}catch(const std::exception&){threw=true;}check(threw,label);}
int answerIndex(const Game& g,bool correct=true){int index=0;while((g.choices[index]==g.question().correct)!=correct)++index;return index;}
int main(){try{
    auto deck=sampleDeck();for(const auto& q:deck)check(validate(q).empty(),"sample questions validate");
    Question invalid=deck[0];invalid.answers[1]=" 2 ";check(!validate(invalid).empty(),"duplicate choices rejected");invalid=deck[0];invalid.prompt=" \n ";check(!validate(invalid).empty(),"empty prompt rejected");invalid=deck[0];invalid.correct=7;check(!validate(invalid).empty(),"invalid answer rejected");
    auto tsv=importText("\xEF\xBB\xBFquestion\tA\tB\tC\tD\tcorrect\texplanation\r\nWhat is 2+2?\t3\t4\t5\t6\tB\tTwo pairs.\r\n");
    check(tsv.size()==1&&tsv[0].correct==1&&tsv[0].explanation=="Two pairs.","TSV, BOM, CRLF, header, explanation");
    rejects([]{importText("q\ta\tb\tc\td\tZ");},"invalid answer key rejected");
    rejects([]{importText("q\ta\tb\tc\td\tA\nbroken");},"partial import rejected");
    rejects([]{importText("q\ta\tb\tc\t\tA");},"empty final choice rejected");
    rejects([]{importText("");},"empty imports rejected");
    rejects([]{importText("France\tParis");},"two-column import rejected");
    Game game(42);check(!game.start({}),"empty deck cannot start");check(game.start(deck),"valid deck starts");
    check(!game.start(deck),"cannot reset live day");check(!game.serve(0,-1,0,false,false),"cannot serve before passing question");check(!game.buy(0),"cannot buy in active day");
    game.order.animal=0;int before=game.progress.coins;int missed=game.questionIndex;check(!game.answer(answerIndex(game,false)),"wrong answer fails");check(game.stage==Stage::Feedback,"wrong answer blocks building");check(game.progress.coins==before-5,"wrong answer costs five");check(!game.answer(answerIndex(game)),"cannot answer twice");check(!game.serve(game.order.flavor,game.order.second,game.order.topping,game.order.drizzle,true),"wrong answer cannot serve matching order");game.next();check(game.questionIndex!=missed,"new question follows missed answer");
    check(game.answer(answerIndex(game)),"correct answer unlocks build");check(game.stage==Stage::Build,"build stage opened");before=game.progress.coins;check(game.serve(game.order.flavor,game.order.second,game.order.topping,game.order.drizzle,true),"matching order succeeds");check(game.progress.coins==before+orderPrice(game.order,true)+(game.order.animal>=6?50:0),"order payout matches pricing formula");check(!game.serve(0,-1,0,false,false),"duplicate serve rejected");game.next();game.answer(answerIndex(game));game.order.animal=0;before=game.progress.coins;check(!game.serve((game.order.flavor+1)%2,game.order.second,game.order.topping,false,false),"wrong recipe rejected");check(game.progress.coins==before-3,"wrong recipe costs three");game.next();
    while(game.stage!=Stage::Summary){game.answer(answerIndex(game));game.serve(game.order.flavor,game.order.second,game.order.topping,game.order.drizzle,true);game.next();}
    check(game.customers==6&&game.progress.days==1,"six customers complete day");check(game.dayCorrect==5&&game.dayServed==4,"summary distinguishes knowledge from serving");check(!game.next(),"summary cannot be counted twice");
    game.progress.coins=500;check(game.buy(0),"upgrade purchase");check(game.progress.coins==465&&game.progress.owned[0],"upgrade charged and owned");check(!game.buy(0),"duplicate purchase rejected");check(!game.buy(99),"unknown upgrade rejected");game.progress.coins=0;check(!game.buy(1),"unaffordable purchase rejected");
    Game zero(1);zero.progress.coins=2;zero.start(deck);zero.order.animal=0;zero.answer(answerIndex(zero,false));check(zero.progress.coins==-3&&zero.dayDelta==-5&&!zero.next(),"negative balance closes shop");
    bool seenMultiple=false;bool seenPlain=false;bool seenDouble=false,seenDrizzle=false,seenBerry=false;for(int mode=0;mode<2;++mode){Game sim(2026);sim.progress.owned.fill(mode==1);for(int day=0;day<40;++day){check(sim.start(deck),"simulation starts");while(sim.stage!=Stage::Summary){auto o=sim.order;seenMultiple|=(o.topping&(o.topping-1))!=0;if(o.topping==0){seenPlain=true;check(!o.drizzle,"plain order has no drizzle");}if(!mode)check(o.flavor<2&&o.second==-1&&o.topping<=1&&!o.drizzle,"orders respect inventory");else{seenDouble|=o.second>=0;seenDrizzle|=o.drizzle;seenBerry|=(o.topping&6)!=0;}sim.answer(answerIndex(sim));check(sim.serve(o.flavor,o.second,o.topping,o.drizzle,true,o.vessel,o.third),"unlocked recipes are fulfillable");sim.next();}}}
    check(seenPlain,"plain orders appear");check(seenMultiple,"multiple-topping orders appear");check(seenDouble&&seenDrizzle&&seenBerry,"unlocks introduce extra mechanics");
    auto special=deck;special[0].prompt="A question with \"quotes\", tabs\tand\nnewlines";special[1].explanation="é, π, √";
    std::stringstream saved;writeSave(saved,game.progress,"My \"set\"",special);Progress restored;std::string title;std::vector<Question> loaded;
    check(readSave(saved,restored,title,loaded),"save roundtrip loads");check(restored.owned==game.progress.owned&&loaded[0].prompt==special[0].prompt&&loaded[1].explanation==special[1].explanation&&title=="My \"set\"","save preserves progress and unicode");
    std::stringstream shutdownSave;
    writeSave(shutdownSave,zero.progress,"Review",deck);
    check(readSave(shutdownSave,restored,title,loaded) && restored.coins==-3,"closed shop survives reload");
    Game boundary(5);boundary.progress.coins=5;boundary.start(deck);boundary.order.animal=0;
    boundary.answer(answerIndex(boundary,false));
    check(boundary.progress.coins==0 && boundary.next(),"zero balance stays open");
    std::stringstream broken("SCOOP_STUDY 1\n-7 0 0 0 0\n");auto old=restored.coins;check(!readSave(broken,restored,title,loaded)&&restored.coins==old,"bad save rejected transactionally");
    std::stringstream legacy("SCOOP_STUDY 1 75 2 6 7 10 1 1 1 1 1 1 Math 0");
    check(readSave(legacy,restored,title,loaded)&&restored.coins==75&&restored.owned[5]&&!restored.owned[6],"legacy station becomes fudge");
    Game sauceTest(4);sauceTest.start(deck);sauceTest.answer(answerIndex(sauceTest));
    sauceTest.order={0,5,4,15,2};check(!sauceTest.serve(5,4,15,1,true),"wrong drizzle rejected");
    Notebook notebook;notebook.player="Test player";notebook.shop="Maple Cafe";notebook.seen=128;
    notebook.others.resize(9,StudySet{"Trig",deck});
    std::vector<Question> big(2501,deck.front());std::stringstream persisted;
    writeSave(persisted,game.progress,"Big set",big,notebook);Notebook result;
    check(readSave(persisted,restored,title,loaded,&result)&&loaded.size()==2501&&result.others.size()==9&&result.shop==notebook.shop&&result.player==notebook.player&&result.seen==128,"ten sets and names round-trip above old limit");
    for(int who:{6,7}){Game rare(7);rare.start(deck);rare.answer(answerIndex(rare));rare.order={who,0,-1,0,0,1};
        int initial=rare.progress.coins;check(rare.serve(0,-1,0,0,false,1)&&rare.progress.coins==initial+60,"rare cone order gives exactly 50 extra");}
    for(int who:{6,7}) for(int coins:{0,8,30,75}) for(bool quiz:{false,true}) {
        Game visit(3);
        visit.start(deck);
        visit.order.animal=who;
        visit.progress.coins=coins;
        if(quiz) check(!visit.answer(answerIndex(visit,false)),"rare quiz mistake");
        else {
            visit.answer(answerIndex(visit));
            check(!visit.serve(99,-1,0,0,false),"rare recipe mistake");
        }
        const int loss=30;
        check(visit.progress.coins==coins-loss && visit.dayDelta==-loss,"rare penalty can overdraw wallet");
        check(visit.message.find("Lost "+std::to_string(loss)+" coins")!=std::string::npos,"feedback reports actual loss");
    }
    for(std::array<int,3> scoops:{std::array<int,3>{0,1,-1},{0,1,2},{0,0,2}}) {
        auto permutation=scoops;
        const int count=scoops[2]<0?2:3;
        do {
            Game visit(6);
            visit.start(deck);
            visit.answer(answerIndex(visit));
            visit.order={0,scoops[0],scoops[1],3,1,2,scoops[2]};
            check(visit.serve(permutation[0],permutation[1],3,1,false,2,permutation[2]),"all stack permutations accepted");
        } while(std::next_permutation(permutation.begin(),permutation.begin()+count));
    }
    Game duplicate(3);
    duplicate.start(deck);
    duplicate.answer(answerIndex(duplicate));
    duplicate.order={0,0,0,0,0,0,1};
    check(!duplicate.serve(1,0,0,0,false,0,1),"duplicate flavor counts must match");
    Game wrongCup(8);wrongCup.start(deck);wrongCup.answer(answerIndex(wrongCup));wrongCup.order={6,0,-1,0,0,2};
    check(!wrongCup.serve(0,-1,0,0,false,1)&&!wrongCup.good,"wrong vessel loses rare tip");
    std::vector<Question> rotation(24,deck[0]);
    std::vector<std::set<int>> shifts;
    for(int d=0;d<8;++d){
        Game shift(71+d);shift.progress.coins=500;check(shift.start(rotation),"resume saved rotation");std::set<int> ids;
        for(int slot=0;slot<6;++slot){
            ids.insert(shift.questionIndex);shift.answer(answerIndex(shift,false));shift.next();
        }
        check(ids.size()==6,"distinct six-question shift");
        shifts.push_back(ids);rotation=shift.deck;
        if(d==1)for(int id:ids)check(!shifts[0].count(id),"second day all new");
        if(d==2){int repeated=0;for(int id:ids){repeated+=shifts[0].count(id);check(!shifts[1].count(id),"day three excludes day two");}
            check(repeated==3,"three first-day reviews");}
        std::stringstream file;writeSave(file,shift.progress,"Rotation",rotation);
        check(readSave(file,restored,title,rotation),"schedule survives restart");
    }
    for(const auto& card:rotation)check(card.attempts==2,"whole cycle answered twice");
    Game visits(25);visits.progress.coins=500;
    visits.progress.rareChance=1;
    visits.start(deck);
    check(visits.rareCustomer() && visits.progress.rareChance==defaultRareChance,"rare arrival resets probability");
    visits.answer(answerIndex(visits,false));
    auto close=[](double a,double b){return std::abs(a-b)<1e-12;};
    check(close(visits.progress.rareChance,.08),"wrong quiz lowers odds once");
    for(int outcome=0;outcome<3;++outcome){
        visits.next();
        visits.progress.rareChance=.20;
        visits.answer(answerIndex(visits));
        const auto o=visits.order;
        if(outcome==2) visits.leaveOnTimeout();
        else visits.serve(outcome==0?o.flavor:99,o.second,o.topping,o.drizzle,false,o.vessel,o.third);
        check(close(visits.progress.rareChance,outcome==0?.22:.16),"relative order outcome odds");
    }
    std::stringstream visitSave;
    writeSave(visitSave,visits.progress,"Visits",deck);
    check(readSave(visitSave,restored,title,loaded) && restored.rareChance==visits.progress.rareChance,"visitor odds survive reload");
    Order complex{0,1,2,15,3,1,5};check(orderPrice(complex,true)==25&&orderPrice(Order{},false)==10,"order price boundaries");
    std::cout<<"PASS: "<<checked<<" checks, including 480 simulated orders.\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
