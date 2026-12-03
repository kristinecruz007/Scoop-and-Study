#pragma once
#include <algorithm>
#include <array>
#include <cctype>
#include <deque>
#include <fstream>
#include <iomanip>
#include <random>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace scoop {
inline std::string trim(std::string s) {
    auto ws=[](unsigned char c){return std::isspace(c);};
    while(!s.empty() && ws(s.front())) s.erase(s.begin());
    while(!s.empty() && ws(s.back())) s.pop_back();
    return s;
}
inline std::string normalized(std::string s) {
    s=trim(s); for(char& c:s) c=char(std::tolower(static_cast<unsigned char>(c))); return s;
}
struct Question {
    std::string prompt;
    std::array<std::string,4> answers;
    int correct=0;
    std::string explanation;
    int attempts=0;
    size_t lastSeen=0;
};
inline std::string validate(const Question& q) {
    if(trim(q.prompt).empty()) return "Please add a question.";
    if(q.correct<0 || q.correct>3) return "Select one correct answer.";
    std::set<std::string> unique;
    for(const auto& a:q.answers) {
        if(trim(a).empty()) return "All four answer choices need text.";
        if(!unique.insert(normalized(a)).second) return "Answer choices must be different.";
    }
    return {};
}
inline std::vector<std::string> splitTabs(const std::string& row) {
    std::vector<std::string> out; size_t start=0;
    while(true) {
        auto end=row.find('\t',start);
        out.push_back(trim(row.substr(start,end==std::string::npos ? end : end-start)));
        if(end==std::string::npos) return out;
        start=end+1;
    }
}
// Imports are transactional: any malformed row rejects the entire import.
inline std::vector<Question> importText(std::string text) {
    if(text.compare(0,3,"\xEF\xBB\xBF")==0) text.erase(0,3);
    std::vector<Question> result;
    std::istringstream input(text); std::string row; int line=0;
    while(std::getline(input,row)) {
        ++line; if(trim(row).empty()) continue;
        auto cols=splitTabs(row);
        auto bad=[&](const std::string& msg){throw std::runtime_error("Line "+std::to_string(line)+": "+msg);};
        if(result.empty() && cols.size()>=6 && normalized(cols[0])=="question" && normalized(cols[5])=="correct") continue;
        if(cols.size()!=6 && cols.size()!=7) bad("expected question, A, B, C, D, correct letter, and optional explanation, separated by TABs.");
        if(cols[5].size()!=1 || std::toupper(static_cast<unsigned char>(cols[5][0]))<'A' || std::toupper(static_cast<unsigned char>(cols[5][0]))>'D') bad("the correct answer must be A, B, C, or D.");
        Question q{cols[0],{cols[1],cols[2],cols[3],cols[4]},std::toupper(static_cast<unsigned char>(cols[5][0]))-'A',cols.size()==7?cols[6]:""};
        auto err=validate(q); if(!err.empty()) bad(err); result.push_back(q);
    }
    if(result.empty()) throw std::runtime_error("No questions found. Paste a study set first.");
    return result;
}
inline std::vector<Question> sampleDeck() {
    return {
        {"What is log10(1000)?",{"2","3","10","100"},1,"10 to the third power is 1,000."},
        {"Which identity is true for every angle x?",{"sin(x) + cos(x) = 1","tan(x) = cos(x) / sin(x)","sin^2(x) + cos^2(x) = 1","sin^2(x) - cos^2(x) = 1"},2,"This is the Pythagorean trigonometric identity."},
        {"What is the domain of ln(x)?",{"All real numbers","x >= 0","x < 0","x > 0"},3,"The real natural logarithm is defined only for positive inputs."},
        {"What is the reference angle of 150 degrees?",{"30 degrees","60 degrees","90 degrees","150 degrees"},0,"In quadrant II, subtract the angle from 180 degrees."},
        {"What is the derivative of e^x?",{"x * e^(x-1)","e^x","1 / x","e^(x+1)"},1,"The natural exponential function is its own derivative."},
        {"What is the range of y = x^2 for real x?",{"All real numbers","y > 0","y >= 0","y <= 0"},2,"A real square is nonnegative, and every nonnegative value is attained."}
    };
}
struct Upgrade { std::string name,detail; int price; };
// Keep the first six slots stable for older saves.
inline const std::array<Upgrade,14> upgrades{{
    {"Raspberries","Tart red berries.",35},{"Blueberries","Sweet blue berries.",50},
    {"Strawberry","A pink berry scoop.",65},{"Mint Chocolate Chip","Mint with dark chocolate flecks.",80},
    {"Double-scoop stand","Unlock two-scoop orders.",110},{"Hot Fudge","Rich chocolate drizzle.",140},
    {"Chocolate Chips","Little morsels of chocolate.",55},{"Cookies and Cream","Cream with cookie crumbs.",90},
    {"Cookie Monster","Bright blue with cookie pieces.",100},{"Condensed Milk","A creamy milk drizzle.",120},
    {"Honey","A golden drizzle.",100},
    {"Waffle Cones","Serve ice cream in a waffle cone.",45},{"Ice Cream Cups","Serve ice cream in a striped cup.",30},
    {"Triple-scoop stand","Unlock three-scoop orders.",150}
}};
inline const std::array<std::string,6> flavors{{"Vanilla","Chocolate","Strawberry","Mint Chocolate Chip","Cookies and Cream","Cookie Monster"}};
inline const std::array<std::string,4> toppings{{"Sprinkles","Raspberries","Blueberries","Chocolate Chips"}};
inline const std::array<std::string,4> sauces{{"","Hot Fudge","Condensed Milk","Honey"}};
constexpr int flavorSlot[]={-1,-1,2,3,7,8}, toppingSlot[]={-1,0,1,6}, sauceSlot[]={-1,5,9,10};
constexpr double defaultRareChance=.10;
struct Progress {
    double rareChance=defaultRareChance;
    float musicVolume=.45f, sfxVolume=1.f;
    int coins=25, days=0, served=0, correct=0, attempted=0;
    std::array<bool,14> owned{};
};
// Topping bits: 1=sprinkles, 2=raspberries, 4=blueberries, 8=chips; 0=plain.
struct Order { int animal=0, flavor=0, second=-1, topping=0; int drizzle=0, vessel=0, third=-1; };
inline int orderPrice(const Order& order,bool perfect){
    int price=10;
    if(order.second>=0)price+=3;
    if(order.third>=0)price+=3;
    for(int i=0;i<4;++i)if(order.topping&(1<<i))price+=2;
    if(order.drizzle)price+=perfect?3:2;
    return std::min(price,25);
}
enum class Stage { Closed, Quiz, Build, Feedback, Summary };
class Game {
    std::mt19937 rng;
    size_t sequence=0;
    bool resetCycle=false;
    void reduceRareChance() { progress.rareChance*=.80; }
    void chooseQuestion() {
        size_t attempts=0;
        for(const auto& card:deck)attempts+=card.attempts;
        resetCycle=attempts==deck.size()*2;
        if(resetCycle)attempts=0;
        // After the first twelve introductions, alternate oldest reviews
        // with introductions. Prefer distinct cards in the current shift.
        const bool review=attempts>=12 && (attempts%2==0);
        int best=100,ties=0;
        size_t oldest=0;
        for(size_t i=0;i<deck.size();++i){
            const auto& q=deck[i];
            int count=resetCycle?0:q.attempts;
            if(count==2)continue;
            bool alreadyToday=q.lastSeen && q.lastSeen>sequence-size_t(customers);
            int rank=(alreadyToday?4:0)+(count==int(review)?0:1);
            if(rank<best || (rank==best && q.lastSeen<oldest)){
                best=rank;oldest=q.lastSeen;ties=1;questionIndex=int(i);
            }else if(rank==best && q.lastSeen==oldest){
                if(std::uniform_int_distribution<int>(1,++ties)(rng)==1)questionIndex=int(i);
            }
        }
        choices={0,1,2,3}; std::shuffle(choices.begin(),choices.end(),rng);
    }
    void nextOrder() {
        std::vector<int> fs{0,1}, ts{0,1};
        for(int i=2;i<6;++i)if(progress.owned[flavorSlot[i]])fs.push_back(i);
        std::vector<int> available;
        for(int i=1;i<4;++i){
            if(progress.owned[toppingSlot[i]]){auto existing=ts;for(int mask:existing)ts.push_back(mask|(1<<i));}
            if(progress.owned[sauceSlot[i]])available.push_back(i);
        }
        bool rare=std::bernoulli_distribution(progress.rareChance)(rng);
        int animal=rare?std::uniform_int_distribution<int>(6,7)(rng):std::uniform_int_distribution<int>(0,5)(rng);
        if(rare) progress.rareChance=defaultRareChance;
        order={animal,fs[rng()%fs.size()],-1,ts[rng()%ts.size()],false};
        if(progress.owned[4] && rng()%2==0) order.second=fs[rng()%fs.size()];
        if(progress.owned[13] && rng()%3==0){order.second=fs[rng()%fs.size()];order.third=fs[rng()%fs.size()];}
        order.drizzle=order.topping && !available.empty() && rng()%2==0 ? available[rng()%available.size()] : 0;
        std::vector<int> vessels{0};
        if(progress.owned[11])vessels.push_back(1);
        if(progress.owned[12])vessels.push_back(2);
        order.vessel=vessels[rng()%vessels.size()];
        chooseQuestion();stage=Stage::Quiz;message.clear();good=false;
    }
public:
    Progress progress;
    std::vector<Question> deck;
    Stage stage=Stage::Closed;
    Order order;
    std::array<int,4> choices{0,1,2,3};
    int questionIndex=0, customers=0, dayCorrect=0, dayServed=0, dayDelta=0;
    bool good=false;
    std::string message;
    explicit Game(unsigned seed=std::random_device{}()):rng(seed){}
    bool start(const std::vector<Question>& questions) {
        if(stage!=Stage::Closed && stage!=Stage::Summary) return false;
        if(progress.coins<0 || questions.empty()) return false;
        for(const auto& q:questions) if(!validate(q).empty()) return false;
        deck=questions;sequence=0;for(const auto& q:deck)sequence=std::max(sequence,q.lastSeen);
        customers=0;dayCorrect=0;dayServed=0;dayDelta=0;nextOrder();return true;
    }
    const Question& question() const {return deck.at(questionIndex);}
    bool rareCustomer() const { return order.animal >= 6; }
    int applyPenalty(int amount) {
        const int loss = amount;
        progress.coins -= loss;
        dayDelta -= loss;
        return loss;
    }
    bool answer(int displayedIndex) {
        if(stage!=Stage::Quiz || displayedIndex<0 || displayedIndex>3) return false;
        if(resetCycle)for(auto& card:deck)card.attempts=0;
        ++deck[questionIndex].attempts;
        deck[questionIndex].lastSeen=++sequence;
        ++progress.attempted;
        if(choices[displayedIndex]==question().correct) {
            ++progress.correct;++dayCorrect;stage=Stage::Build;return true;
        }
        reduceRareChance();
        int loss=applyPenalty(rareCustomer()?30:5);

        message="That one needs another look. Lost "+std::to_string(loss)+" coins.";
        good=false;stage=Stage::Feedback;return false;
    }
    bool serve(int first,int second,int topping,int appliedSauce,bool perfectDrizzle,int vessel=0,int third=-1) {
        if(stage!=Stage::Build) return false;
        std::array<int,3> requested{order.flavor,order.second,order.third};
        std::array<int,3> served{first,second,third};
        std::sort(requested.begin(),requested.end());
        std::sort(served.begin(),served.end());
        bool match=served==requested && topping==order.topping && order.drizzle==appliedSauce && vessel==order.vessel;
        if(match) {
            progress.rareChance=std::min(1.0,progress.rareChance*1.10);
            int gain=orderPrice(order,perfectDrizzle);
            if(rareCustomer())gain+=50;
            progress.coins+=gain;dayDelta+=gain;++progress.served;++dayServed;
            message="Made with love! Earned "+std::to_string(gain)+" coins.";if(rareCustomer())message+=" Includes a 50-coin rare customer tip!";good=true;
        } else {
            reduceRareChance();
            int loss=applyPenalty(rareCustomer()?30:3);
            message="The ingredients didn't match. Lost "+std::to_string(loss)+" coins.";good=false;
        }
        stage=Stage::Feedback;return match;
    }
    bool leaveOnTimeout() {
        if(stage!=Stage::Build) return false;
        reduceRareChance();
        message="Time ran out before the sundae was served.";
        good=false;
        stage=Stage::Feedback;
        return true;
    }
    bool next() {
        if(stage!=Stage::Feedback || progress.coins<0) return false;
        if(++customers>=6) {stage=Stage::Summary;++progress.days;}
        else nextOrder();
        return true;
    }
    bool buy(size_t index) {
        if(index>=upgrades.size() || (stage!=Stage::Closed && stage!=Stage::Summary) || progress.owned[index] || progress.coins<upgrades[index].price) return false;
        progress.coins-=upgrades[index].price;progress.owned[index]=true;return true;
    }
};
// Versioned text format uses quoted strings, preserving spaces, tabs and newlines.
struct StudySet {std::string name;std::vector<Question> questions;};
inline void writeDeck(std::ostream& out,const std::string& title,const std::vector<Question>& deck){
    out<<std::quoted(title)<<'\n'<<deck.size()<<'\n';
    for(const auto& q:deck){out<<q.attempts<<' '<<q.lastSeen<<' '<<std::quoted(q.prompt)<<' '<<q.correct<<' '<<std::quoted(q.explanation);
        for(const auto& a:q.answers)out<<' '<<std::quoted(a);
        out<<'\n';}
}
inline bool readDeck(std::istream& in,std::string& title,std::vector<Question>& deck,int version){
    size_t count;
    if(!(in>>std::quoted(title)>>count))return false;
    for(size_t i=0;i<count;++i){
        Question q;if(version>=4 && (!(in>>q.attempts>>q.lastSeen)||q.attempts<0||q.attempts>2))return false;
        if(!(in>>std::quoted(q.prompt)>>q.correct>>std::quoted(q.explanation)))return false;
        for(auto& a:q.answers)if(!(in>>std::quoted(a)))return false;
        if(!validate(q).empty())return false;
        deck.push_back(std::move(q));
    }
    return true;
}
struct Notebook {
    std::string player,shop;
    std::vector<StudySet> others;
    unsigned seen=0;
};
inline void writeSave(std::ostream& out,const Progress& p,const std::string& title,const std::vector<Question>& deck,const Notebook& book={}){
    out<<"SCOOP_STUDY 6\n"<<p.coins<<' '<<p.days<<' '<<p.served<<' '<<p.correct<<' '<<p.attempted<<' '<<std::setprecision(17)<<p.rareChance<<' '<<p.musicVolume<<' '<<p.sfxVolume<<'\n';
    for(bool b:p.owned)out<<b<<' ';
    writeDeck(out,title,deck);
    out<<std::quoted(book.player)<<' '<<std::quoted(book.shop)<<' '<<book.seen<<' '<<book.others.size()<<'\n';
    for(const auto& set:book.others)writeDeck(out,set.name,set.questions);
}
inline bool readSave(std::istream& in,Progress& p,std::string& title,std::vector<Question>& deck,Notebook* profile=nullptr){
    std::string magic;int version;Progress candidate;Notebook book;StudySet active;
    if(!(in>>magic>>version)||magic!="SCOOP_STUDY"||version<1||version>6)return false;
    if(!(in>>candidate.coins>>candidate.days>>candidate.served>>candidate.correct>>candidate.attempted))return false;
    if(candidate.coins < (version>=5?-30:0)||candidate.days<0||candidate.served<0||candidate.correct<0||candidate.attempted<candidate.correct)return false;
    if(version>=5 && (!(in>>candidate.rareChance) || !(candidate.rareChance>=0 && candidate.rareChance<=1))) return false;
    if(version>=6 && (!(in>>candidate.musicVolume>>candidate.sfxVolume) ||
        !(candidate.musicVolume>=0 && candidate.musicVolume<=1 && candidate.sfxVolume>=0 && candidate.sfxVolume<=1))) return false;
    int slots=version==1?6:version==2?11:version==3?13:14;
    for(int i=0;i<slots;++i){int flag;if(!(in>>flag)||(flag!=0&&flag!=1))return false;candidate.owned[i]=flag!=0;}
    if(!readDeck(in,active.name,active.questions,version))return false;
    if(version>=3){
        size_t count;if(!(in>>std::quoted(book.player)>>std::quoted(book.shop)>>book.seen>>count)||count>9)return false;
        for(size_t i=0;i<count;++i){StudySet set;if(!readDeck(in,set.name,set.questions,version))return false;book.others.push_back(std::move(set));}
    }
    if(profile)*profile=std::move(book);
    title=std::move(active.name);deck=std::move(active.questions);p=candidate;return true;
}
}
