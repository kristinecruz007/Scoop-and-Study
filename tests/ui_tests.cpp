// Integration test: exercise real screen handlers in an isolated in-memory profile.
// Run on a desktop with a display. It never reads or changes the player's save.
#include "raylib.h"
// A virtual sink may finish short effects before the frame is presented.
static Sound lastPlayed{};
static void recordPlay(Sound sound){ lastPlayed=sound; PlaySound(sound); }
#define PlaySound recordPlay
#define main scoop_game_entry
#include "../src/main.cpp"
#undef main
#undef PlaySound
#include <iostream>

int main(int argc,char** argv) {
    SetTraceLogLevel(LOG_WARNING);InitWindow(1280,800,"Scoop & Study UI tests");
    if(!IsWindowReady())return 2;
    regular=LoadFontEx("assets/Regular.ttf",32,nullptr,0);bold=LoadFontEx("assets/Bold.ttf",40,nullptr,0);
    loadArt("assets");
    auto target=LoadRenderTexture(1280,800);int checks=0;
    auto require=[&](bool condition,const char* label){++checks;if(!condition)throw std::runtime_error(label);};
    try {
        for(auto tex:scoopTex) require(tex.id && tex.width==260 && tex.height==220,"supplied scoop texture loads");
        // Opt in on a host with a real or virtual audio output.
        bool testAudio=argc>1 && std::string(argv[1])=="--audio";
        if(testAudio){
            loadSounds("assets");
            require(IsMusicValid(backgroundMusic) && backgroundMusic.looping && IsMusicStreamPlaying(backgroundMusic) && GetMusicTimeLength(backgroundMusic)>2700,"complete looping music stream starts");
            for(auto sound:sounds) require(IsSoundValid(sound),"supplied clip loads as a playable sound");
            dialogueAudio(true,false);
            require(IsSoundPlaying(sounds[0]) && !IsSoundPlaying(sounds[1]),"regular customer speaks with Temmie");
            dialogueAudio(true,true);
            require(!IsSoundPlaying(sounds[0]) && IsSoundPlaying(sounds[1]),"rare customer speaks with Toriel");
            dialogueAudio(false,true);
            require(!IsSoundPlaying(sounds[1]),"completed speech stops voice");
        }
        App app(true);
        auto click=[&](float x,float y){mouse={x,y};clicked=true;BeginTextureMode(target);app.frame();EndTextureMode();clicked=false;};
        require(app.screen==Screen::Naming,"first launch naming");app.book.shop="Test shop";app.book.player="Test player";click(360,575);
        click(920,600);require(app.screen==Screen::Collection,"open study sets");
        for(int i=1;i<10;++i){click(1100,130);require(app.screen==Screen::Study,"create study set");click(110,130);click(920,600);}
        click(1100,130);require(app.screen==Screen::Collection&&app.book.others.size()==9,"eleventh set blocked");
        app.book.others[0].name="Biology";
        app.book.others[0].questions={sampleDeck().front()};
        app.book.others[0].questions.front().prompt="Which organ pumps blood?";
        click(972,218);
        require(app.screen==Screen::Home && app.title=="Biology","select chooses the order set and returns home");
        click(920,600);click(1058,218);
        require(app.screen==Screen::Study && app.editorIndex==0,"separate edit opens another set");
        app.draft=sampleDeck().back();
        click(480,697);
        require(app.book.others[0].questions.size()==1 && app.deck.front().prompt=="Which organ pumps blood?","editing another set preserves selected questions");
        click(110,130);click(1000,535);
        require(app.game.question().prompt=="Which organ pumps blood?","next order asks from selected set");
        // Restore an empty selected set for the editor and import flow below.
        app.game.stage=Stage::Closed;app.deck.clear();app.screen=Screen::Collection;
        click(110,130);click(1000,535);require(app.screen==Screen::Study,"create set opens editor");
        click(480,697);require(app.deck.empty()&&!app.notice.empty(),"blank question cannot be saved");
        app.draft=sampleDeck()[0];click(480,697);require(app.deck.size()==1&&!app.dirty(),"save question stores valid card");
        app.draft.prompt="Unsaved change";click(100,130);require(app.screen==Screen::Study,"dirty editor cannot silently discard changes");
        click(680,697);require(!app.dirty(),"discard restores saved card");
        click(1100,130);require(app.screen==Screen::Import,"import screen opens");
        app.imported="France\tParis\tRome\tMadrid\tLisbon\tA\nItaly\tParis\tRome\tMadrid\tLisbon\tB\nSpain\tParis\tRome\tMadrid\tLisbon\tC\nPortugal\tParis\tRome\tMadrid\tLisbon\tD";
        click(1080,694);require(app.previewImport&&app.pendingImport.size()==4,"TSV import opens review");
        click(1070,684);require(app.screen==Screen::Study&&app.deck.size()==5,"reviewed import adds cards");
        click(100,130);click(1000,535);require(app.game.stage==Stage::Quiz&&app.screen==Screen::Play,"open shop starts question");
        auto visitor=app.game.order.animal;
        auto question=app.game.questionIndex;
        click(725,48);
        require(app.screen==Screen::Home && app.pausedAt>=0,"Home pauses incoming order");
        click(1010,535);
        require(app.screen==Screen::Play && app.takingOrder && app.game.order.animal==visitor && app.game.questionIndex==question,"resume restores same customer and question");
        auto finishOrder=[&](){app.orderStart-=20;click(1000,690);};
        app.game.order.animal=0;
        app.orderStart=GetTime();
        clicked=false;
        BeginTextureMode(target);app.frame();EndTextureMode();
        if(testAudio) require(IsSoundPlaying(sounds[0]),"order reveal starts voice");
        click(1000,690);
        require(app.takingOrder && app.writingProgress()==1 && app.game.progress.attempted==0,"one click reveals order without opening quiz");
        if(testAudio) require(!IsSoundPlaying(sounds[0]),"skip cuts off voice");
        click(1000,690);
        if(testAudio) require(lastPlayed.stream.buffer==sounds[3].stream.buffer,"quiz button plays Blip Bleep");
        require(!app.takingOrder && app.game.stage==Stage::Quiz,"next click opens quiz");
        int old=app.game.progress.coins;
        auto answer=[&](bool correct){int idx=0;while((app.game.choices[idx]==app.game.question().correct)!=correct)++idx;click(820,408.f+idx*66.f);};
        answer(false);require(app.game.stage==Stage::Feedback&&app.game.progress.coins==old-5&&app.wasWrong,"wrong answer feedback costs coins");
        if(testAudio) require(lastPlayed.stream.buffer==sounds[static_cast<size_t>(Cue::Whistle)].stream.buffer,"wrong answer whistles");
        click(1050,690);
        for(int customer=1;customer<6;++customer){require(!app.orderRevealed,"new customer starts fresh dialogue");finishOrder();answer(true);require(app.game.stage==Stage::Build,"correct answer opens scoop station");
            mouse={120,250};app.dragInput(true,false);mouse={1080,200};app.dragInput(false,true);require(app.ticketDocked,"receipt drop opens station");
            if(customer==1){
                click(725,48);float remaining=app.patience;
                click(1010,535);
                require(app.screen==Screen::Play && app.ticketDocked && app.patience==remaining && app.game.stage==Stage::Build,"home visit preserves docked receipt and patience");
            }
            click(app.game.order.flavor==0?530:750,340);if(app.game.order.topping!=0){click(510,510);click(1080,490);click(1060,607);}require(app.first==app.game.order.flavor&&app.top==app.game.order.topping,"ingredient buttons build recipe");
            mouse={1080,480};app.dragInput(true,false);mouse={216,550};app.dragInput(false,true);require(app.game.good&&app.game.stage==Stage::Feedback,"serve pays correct order");click(1050,690);
        }
        require(app.game.stage==Stage::Summary&&app.game.dayServed==5,"complete day reaches summary");
        click(460,604);require(app.screen==Screen::Shop,"summary opens upgrades");old=app.game.progress.coins;click(210,385);require(app.game.progress.owned[0]&&app.game.progress.coins==old-35,"purchase unlocks ingredient");
        App dragTest(true);dragTest.deck=sampleDeck();dragTest.openDay();
        require(dragTest.showIntro(),"intro visible before first answer");
        mouse={1080,480};dragTest.dragInput(true,false);require(!dragTest.dragging,"quiz blocks drag");
        int answerSlot=0;while(dragTest.game.choices[answerSlot]!=dragTest.game.question().correct)++answerSlot;
        dragTest.game.answer(answerSlot);require(!dragTest.showIntro(),"intro removed after first answer");
        dragTest.dragInput(true,false);require(!dragTest.dragging,"incomplete sundae cannot drag");
        dragTest.takingOrder=false;mouse={120,250};dragTest.dragInput(true,false);mouse={1080,200};dragTest.dragInput(false,true);require(dragTest.ticketDocked,"test receipt docks");mouse={1080,480};
        dragTest.first=dragTest.game.order.flavor;dragTest.second=dragTest.game.order.second;dragTest.top=dragTest.game.order.topping;
        dragTest.dragInput(true,false);require(dragTest.dragging,"finished sundae can be picked up");
        mouse={800,700};dragTest.dragInput(false,true);require(!dragTest.dragging&&dragTest.game.stage==Stage::Build,"outside drop returns sundae");
        mouse={1080,480};dragTest.dragInput(true,false);mouse={216,550};dragTest.dragInput(false,true);
        require(dragTest.game.good&&dragTest.game.stage==Stage::Feedback,"customer drop serves order");
        require(dragTest.bounce(dragTest.celebrationStart+.2)<0&&dragTest.bounce(dragTest.celebrationStart+2)==0,"happy bounce ends cleanly");
        if(testAudio){
            require(lastPlayed.stream.buffer==sounds[static_cast<size_t>(Cue::Yay)].stream.buffer,"correct delivery cheers");
            dragTest.game.stage=Stage::Build;
            dragTest.first=99;
            dragTest.serveRecipe();
            require(!dragTest.game.good && lastPlayed.stream.buffer==sounds[static_cast<size_t>(Cue::Whistle)].stream.buffer,"wrong delivery whistles");
        }
        require(tw(std::string(42,'W')+"!!",12,true)<=540,"maximum-width shop name fits welcome sign");
        App toppingTest(true);toppingTest.game.progress.owned.fill(true);toppingTest.deck=sampleDeck();toppingTest.openDay();toppingTest.takingOrder=false;toppingTest.game.stage=Stage::Build;
        mouse={120,250};toppingTest.dragInput(true,false);mouse={800,450};toppingTest.dragInput(false,true);require(!toppingTest.ticketDocked,"preparation area does not accept receipt");
        mouse={120,250};toppingTest.dragInput(true,false);mouse={1080,200};toppingTest.dragInput(false,true);require(toppingTest.ticketDocked,"separate holder accepts receipt");
        require(toppingTest.top==0,"sundae starts plain");toppingTest.first=0;toppingTest.game.order.second=-1;toppingTest.game.order.drizzle=false;
        require(toppingTest.recipeComplete(),"plain sundae needs no topping selection");
        auto stationClick=[&](float x,float y){
            mouse={x,y}; clicked=true;
            BeginTextureMode(target); toppingTest.frame(); EndTextureMode(); clicked=false;
        };
        for(int tool:{0,1,2,1}){
            stationClick(480+117*tool,510);
            require(toppingTest.toppingTool==tool,"click selects tool");
            if(tool==0) require(toppingTest.top==0 && toppingTest.marks.empty(),"selection alone adds nothing");
            stationClick(1078,495);
        }
        require(toppingTest.top==7 && toppingTest.marks.size()==4,"repeated placements keep every topping");
        require(toppingTest.marks.back().position.x==-2 && toppingTest.marks.back().position.y==-7,"placement follows click");
        stationClick(715,510); // Blueberry on a separate spot for the render check.
        stationClick(1060,499);
        BeginTextureMode(target);
        ClearBackground(WHITE);
        toppingTest.drawTreat(400,350,.90f);
        EndTextureMode();
        Image servedImage=LoadImageFromTexture(target.texture);
        ImageFlipVertical(&servedImage);
        Color berryPixel=GetImageColor(servedImage,380,347);
        UnloadImage(servedImage);
        require(berryPixel.r==77 && berryPixel.g==84 && berryPixel.b==150,"placed blueberry moves with sundae");
        stationClick(495,590);
        require(toppingTest.chosenSauce==1,"brush available on plain order");
        stationClick(1080,482);
        require(toppingTest.strokes.empty() && !toppingTest.drizzled,"untimed brush blocked");
        toppingTest.stopSpoon(.61f);
        require(!toppingTest.brushReady(),"outside green keeps brush locked");
        toppingTest.stopSpoon(.5f);
        require(toppingTest.brushReady(),"green unlocks brush");
        stationClick(1080,482);
        mouse={1090,488}; toppingTest.decorateInput(false,true);
        require(toppingTest.strokes.size()==1 && toppingTest.strokes[0].size()==2 && toppingTest.drizzled==1,"brush records stroke");
        stationClick(515,337);stationClick(750,337);stationClick(750,337);
        require(toppingTest.first==1 && toppingTest.second==0 && toppingTest.third==1,"owned stand stacks any flavors then replaces base");
        stationClick(1100,650);
        require(toppingTest.top==0 && toppingTest.first==-1 && toppingTest.second==-1 && toppingTest.third==-1 &&
                toppingTest.marks.empty() && toppingTest.strokes.empty() && !toppingTest.chosenSauce &&
                toppingTest.toppingTool==-1 && !toppingTest.drizzled && !toppingTest.timedSauce,"clear resets entire sundae");
        toppingTest.resetBuild();
        toppingTest.game.stage=Stage::Quiz;
        toppingTest.updatePatience(40);
        require(toppingTest.patience==1,"no patience cost while taking order");
        toppingTest.takingOrder=false;
        float paused=toppingTest.patience; toppingTest.updatePatience(50);
        require(toppingTest.patience==paused,"quiz pauses patience");
        toppingTest.game.stage=Stage::Build;
        toppingTest.updatePatience(60);
        require(toppingTest.patience==1,"waiting for receipt is untimed");
        mouse={110,250}; toppingTest.dragInput(true,false);
        mouse={1080,200}; toppingTest.dragInput(false,true);
        toppingTest.updatePatience(40);
        require(toppingTest.sad() && toppingTest.patience>.19f && toppingTest.patience<.21f,"docking starts 50-second countdown");
        toppingTest.updatePatience(10.1f);
        require(toppingTest.patience==0 && toppingTest.game.stage==Stage::Feedback,"customer leaves on timeout");
        double reduced=toppingTest.game.progress.rareChance;
        toppingTest.updatePatience(10);
        require(reduced==toppingTest.game.progress.rareChance,"timeout applies once");
        toppingTest.game.order={7,3,3,15,2,1,3};
        for(bool docked:{false,true}){
            const float width=docked?290:318,height=docked?242:187;
            float font=22;
            while(font>12 && (wrapLines(toppingTest.orderText(),width-30,font,true).size()*1.32f-.32f)*font>height-54) --font;
            require((wrapLines(toppingTest.orderText(),width-30,font,true).size()*1.32f-.32f)*font<=height-54,"full ticket fits");
        }
        // A long card scrolls without changing the answer mapping.
        click(110,130);app.deck[0].prompt=std::string(900,'x');app.deck.resize(1);click(1000,535);
        app.takingOrder=false;app.questionScroll=100;clicked=false;BeginTextureMode(target);app.frame();EndTextureMode();require(app.game.stage==Stage::Quiz,"long-card layout renders");
        app.game.progress.coins=-3;
        auto questions=app.deck.size();
        app.book.shop="Clover Cove";
        click(640,725);
        require(app.screen==Screen::Home && app.game.progress.coins==25 && app.deck.size()==questions &&
                app.book.shop=="Clover Cove","reopen keeps shop name and study cards");
        for(auto page:{Screen::Home,Screen::Shop,Screen::Collection,Screen::Study,Screen::Import,Screen::Naming,Screen::Play}){
            app.screen=page;
            click(850,48);
            require(app.volumeOpen,"volume opens on every page");
            click(872,216);
            require(app.game.progress.musicVolume==0 && app.game.progress.sfxVolume==1,"music slider independent");
            click(1010,291);
            require(app.game.progress.sfxVolume>.45f && app.game.progress.sfxVolume<.5f,"effects slider responds");
            click(1170,291);
            click(1170,135);
            require(!app.volumeOpen && app.screen==page,"closing volume retains screen");
        }
        app.screen=Screen::Shop;app.musicMix=1;app.updateAudio(.2f);
        require(app.musicMix<1 && app.musicMix>.48f,"shop fades down gradually");
        float quiet=app.musicMix;
        app.screen=Screen::Home;app.updateAudio(.2f);
        require(app.musicMix>quiet && app.musicMix<1,"leaving shop fades back");
        std::stringstream volumeSave;app.game.progress.sfxVolume=.27f;
        writeSave(volumeSave,app.game.progress,app.title,app.deck,app.book);
        Progress loaded;std::string title;std::vector<Question> cards;
        require(readSave(volumeSave,loaded,title,cards) && loaded.musicVolume==0 && loaded.sfxVolume==.27f,"volume settings persist");
        std::cout<<"PASS: "<<checks<<" UI checks, including study import, quiz, serving, purchase, and long-card layout.\n";
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';CloseWindow();return 1;}
    unloadSounds();unloadArt();UnloadRenderTexture(target);UnloadFont(regular);UnloadFont(bold);CloseWindow();return 0;
}
