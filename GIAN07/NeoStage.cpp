#include "GIAN.h"
#include "Neo.h"

// A timed reconstruction for the 560 by 400 arena. Units in the engine are 1/64 px.
int NeoTick, NeoClear;
namespace {
struct Path { int origin, speed, swing, phase, kind, maxHp; };
Path paths[ENEMY_MAX];
int beamX,beamY,beamAngle,beamWidth;
int bossAt(){ return GameStage==1 ? 86*60 : 128*60; }
void spawn(int kind,int x,int velocity,int swing,int phase){
    if(EnemyNow>=ENEMY_MAX) return;
    int id=EnemyInd[EnemyNow++];
    ENEMY_DATA& e=Enemy[id];
    e={};
    e.flag=EF_HITSB|EF_DAMAGE;
    e.x=x*64; e.y=40*64;
    e.hp=kind==3 ? (GameStage==1?1400:3900) : 10+kind*9;
    e.score=kind==3 ? 100000 : 1000*(kind+1);
    e.g_width=(kind==3?31:13)*64;
    e.g_height=(kind==3?22:12)*64;
    paths[id]={x,velocity,swing,phase,kind,int(e.hp)};
}
void shot(ENEMY_DATA& e,int direction,int count,int gap,int speed,int color){
    TamaCmd={};
    TamaSTDForm(BYTE(color));
    TamaSetXY(e.x,e.y);
    TamaSetDeg(BYTE(direction),BYTE(gap));
    TamaSetNum(BYTE(count),1);
    TamaSetSpd(BYTE(speed),0);
    tama_setEX();
    SndPlayEX(SOUND_ID_ENEMYSHOT,e.x,0);
}
void waves(){
    const int t=NeoTick, until=bossAt()-t;
    if(until==0){spawn(3,320,0,0,0); NeoPlayTrack(GameStage==1?1:2);return;}
    if(until==180) SndPlay(SOUND_ID_WARNING);
    if(until<300 || t<112) return;
    int age=t-112, pattern=(age/480)%5, k=(age%480);
    int side=((age/240)&1)?-1:1;
    if(pattern==0 && k%35==0){
        for(int sign=-1;sign<=1;sign+=2)
            spawn(0,320+sign*(130+sinl(k/2,48)),118,-sign*82,0);
    }else if(pattern==1 && k%120==0){
        for(int i=-3;i<=3;i++) spawn(1,320+i*66,88+abs(i)*8,42,k);
    }else if(pattern==2 && k%17==0){
        spawn(2,320+side*172,112,-side*164,0);
    }else if(pattern==3 && k%70==0){
        for(int i=0;i<4;i++) spawn(0,114+i*132,142,60,i*52);
    }else if(pattern==4 && k%56==0){
        spawn(1,320+cosl(k,176),84,92,k);
        spawn(2,320-cosl(k,176),104,-92,k);
    }
}
void boss(ENEMY_DATA& e){
    int t=e.count;
    e.x=(320+sinl(t/3,125))*64;
    e.y=(min(100,40+t)+sinl(t/2,16))*64;
    if(t<75) return;
    int phase=(t/360)%3;
    if(GameStage==1 && phase==2){
        if(t%5==0) shot(e,64+sinl(t*2,22),5,51,7,0x12);
        return;
    }
    if(t%(GameStage==1?34:23)==0)
        shot(e,t*3,16,16,7+phase,phase==0?3:phase==1?1:0x12);
    if(t%68==0) shot(e,atan8(Viv.x-e.x,Viv.y-e.y),7,6,12,4);
    if(GameStage==2 && phase!=0){
        int pulse=t%180;
        if(pulse==20) SndPlay(SOUND_ID_LASER);
        if(pulse>=20 && pulse<159){
            beamX=e.x/64; beamY=e.y/64;
            beamAngle=64+sinl(t/2,22);
            beamWidth=pulse<55?1:min(14,159-pulse);
            int dx=Viv.x/64-beamX,dy=Viv.y/64-beamY;
            if(!Viv.muteki && beamWidth>2 && dy>0 &&
               abs(sinl(beamAngle,dx)-cosl(beamAngle,dy))<beamWidth-1) MaidDead();
        }
    }
}
void moveEnemies(){
    HomingFlag=HOMING_DUMMY;
    beamWidth=0;
    for(int i=0;i<EnemyNow;){
        int id=EnemyInd[i];
        auto& e=Enemy[id]; auto& path=paths[id];
        if(e.flag==EF_BOMB || !e.hp || e.y>460*64){
            if(!e.hp){
                fragment_set(e.x,e.y,FRG_FATCIRCLE);
                for(int k=0;k<8;k++) fragment_set(e.x,e.y,FRG_STAR1);
                if(path.kind==3){
                    SndPlay(SOUND_ID_BOSSBOMB); tama_clear(); NeoClear=1;
                }
            }
            EnemyInd[i]=EnemyInd[--EnemyNow]; EnemyInd[EnemyNow]=id;
            continue;
        }
        e.count++;
        if(path.kind==3) boss(e);
        else {
            e.x=(path.origin+sinl(path.phase+e.count/2,path.swing))*64;
            e.y+=path.speed;
            if(e.count==40 || (e.count==106 && path.kind!=0)){
                int n=1+2*path.kind;
                if(ConfigDat.GameLevel==GAME_EASY) n=max(1,n-2);
                if(ConfigDat.GameLevel==GAME_LUNATIC) n+=2;
                shot(e,atan8(Viv.x-e.x,Viv.y-e.y),n,8,7+ConfigDat.GameLevel,GameStage==1?0:3);
            }
        }
        if(!Viv.muteki && abs(e.x-Viv.x)<e.g_width && abs(e.y-Viv.y)<e.g_height) MaidDead();
        UpdateHoming(&e); ++i;
    }
}
void backdrop(){
    // Scrolling industrial panels and rails, with the centre left open.
    if(NeoTick>=bossAt()-(GameStage==1?170:2500)){
        GrpLock();
        for(int k=0;k<155;k++){
            int x=40+((k*107+k*k)%560),y=40+((k*173+NeoTick/(1+k%3))%400);
            GrpSetColor(1,1,1+k%2); GrpLine(x,y,x+1,y);
        }
        GrpUnlock();
        return;
    }
    GrpLock();
    for(int y=40;y<440;y++){
        int u=(y+8192-NeoTick/2)&511;
        for(int side=0;side<2;side++){
            int p=(u+side*173)&511;
            if(GameStage==2){
                int start=side?599:40, dir=side?-1:1;
                int m=abs(p-232);
                int size=34+min(60,max(0,141-m));
                if(m<8){
                    GrpSetColor(3,0,1); GrpLine(start,y,start+dir*235,y);
                    if(m<2){GrpSetColor(5,2,3);GrpLine(start,y,start+dir*235,y);}
                }
                GrpSetColor(4,4,5);
                GrpLine(start,y,start+dir*size,y);
                if(m<38){
                    int bevel=max(0,m-23);
                    GrpLine(start+dir*(185+bevel),y,start+dir*(266-bevel),y);
                }
                continue;
            }
            int edge=44+min(78,max(0,147-abs(226-p)));

            int x=side?599:40, d=side?-1:1;
            GrpSetColor(0,0,2);
            GrpLine(x,y,x+d*edge,y);
            GrpSetColor(3,3,3); GrpLine(x+d*edge,y,x+d*(edge+5),y);
            GrpSetColor(5,5,5); GrpLine(x+d*(edge+3),y,x+d*(edge+4),y);
            if(p>188 && p<249){
                int inset=max(0,6-min(p-188,249-p));
                GrpSetColor(2,0,0);GrpLine(x+d*(14+inset),y,x+d*(92-inset),y);
            }
            if(p>=96 && p<=104){
                GrpSetColor(5,4,2);GrpLine(x+d*edge,y,x+d*(edge+60),y);
            }
        }
    }
    GrpUnlock();
}
void drawEnemies(){
    for(int i=0;i<EnemyNow;i++){
        auto& e=Enemy[EnemyInd[i]];
        int kind=paths[EnemyInd[i]].kind;
        RECT r;
        if(kind==3){
            if(GameStage==1) BltSetRect(&r,((e.count/6)&1)*72,0,72,56);
            else if(e.count%1080<360) BltSetRect(&r,0,160,112,48);
            else BltSetRect(&r,288,160,64,48);
        }
        else BltSetRect(&r,((e.count/5)%16)*32,(GameStage==1?56:0)+kind*32,32,32);
        GrpBlt(&r,e.x/64-(r.right-r.left)/2,e.y/64-(r.bottom-r.top)/2,GrEnemy);
    }
    if(beamWidth){
        GrpLock();
        for(int i=-beamWidth;i<=beamWidth;i++){
            int a=abs(i);
            GrpSetColor(5,a<beamWidth/3?5:1,a<beamWidth/2?4:1);
            GrpLine(beamX+i,beamY,beamX+i+cosl(beamAngle,650),beamY+sinl(beamAngle,650));
        }
        GrpUnlock();
    }
}
}

void NeoDrawCactus(int x,int y,bool miniature){
    RECT src=miniature ? RECT{480,8,496,24} : RECT{496,0,520,24};
    int half=miniature?8:12;
    GrpBlt(&src,x-half,y-half,GrTama);
}
void NeoStartStage(int number){
    GameStage=BYTE(number); GameCount=NeoTick=NeoClear=beamWidth=0;
    enemyind_set(); tamaind_set(600); MaidTamaIndSet(); ItemIndSet();
    HomingFlag=HOMING_DUMMY;
    if(!LoadGraph(number)){ErrInsert("Cannot load stage graphics");NeoTitle();return;}
    LoadPaletteFromEnemy();
    GrpSetClip(NeoLeft,NeoTop,NeoRight,NeoBottom);
    NeoPlayTrack(number==1?0:2);
}
void NeoMoveStage(){
    ++NeoTick; ++GameCount;
    if(NeoClear) { ++NeoClear; beamWidth=0; }
    else {waves();moveEnemies();}
    tama_move(); ItemMove(); fragment_move(); SEffectMove(); ExBombEfcMove();
    if(!Viv.bGameOver){
        if(NeoDebug && !Viv.bomb_time) Viv.muteki=2;
        MaidMove(); MaidTamaMove();
        if(Viv.bomb_time) beamWidth=0;
    }
}
void NeoDrawStage(){
    GrpSetClip(NeoLeft,NeoTop,NeoRight,NeoBottom);
    backdrop();drawEnemies();ExBombEfcDraw();MaidTamaDraw();MaidDraw();
    fragment_draw();ItemDraw();tama_draw();SEffectDraw();
    for(int i=0;i<Viv.left;i++) NeoDrawCactus(48+i*16,84,true);
}

void NeoDrawHud(HDC dc){
    static HFONT miniature=CreateFontA(10,6,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,NONANTIALIASED_QUALITY,FIXED_PITCH,"Terminal");
    const COLORREF green=RGB(75,224,120), gray=RGB(180,176,184);
    auto label=[&](int x,int y,const char* s,COLORREF color){
        SetTextColor(dc,color);TextOutA(dc,x,y,s,(int)strlen(s));
    };
    auto meter=[&](int x,int y,int value){
        RECT r={x,y,x+134,y+10};SetDCBrushColor(dc,gray);
        FrameRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));
        InflateRect(&r,-1,-1);
        SetDCBrushColor(dc,RGB(8,7,37));
        FillRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));
        int w=min(130,max(0,value*130/255));
        for(int i=0;i<w;i++){
            SetDCBrushColor(dc,RGB(min(255,i*3),min(255,515-i*3),54));
            RECT bar={x+2+i,y+2,x+3+i,y+8};FillRect(dc,&bar,(HBRUSH)GetStockObject(DC_BRUSH));
        }
    };
    char s[96];
    RECT scoreBox={40,40,174,56};
    SetDCBrushColor(dc,RGB(7,6,43));FillRect(dc,&scoreBox,(HBRUSH)GetStockObject(DC_BRUSH));
    sprintf_s(s,"%016lld",Viv.score); int first=0;while(first<15 && s[first]=='0') ++first;
    label(40,39,s,RGB(47,47,83));label(40+first*8,39,s+first,green);
    auto old=SelectObject(dc,miniature);
    meter(40,56,Viv.evade_c);
    if(Viv.evade_c){sprintf_s(s,"EVADE: %03d",Viv.evade);label(42,66,s,green);}
    sprintf_s(s,"POWER: %03d",Viv.exp);label(466,39,s,green);
    meter(465,49,Viv.exp);
    label(466,60,"BOMB",green);
    for(int i=0;i<Viv.bomb;i++) label(584-12*i,60,"<>",RGB(255,154,142));
    meter(465,70,Viv.bomb_time ? min(255,int(Viv.bomb_time)*255/240) : Viv.exp2);
    if(NeoClear) label(280,226,"STAGE CLEAR",green);
    else if(NeoTick<130){sprintf_s(s,"STAGE %d",GameStage);label(292,232,s,green);}
    else if(NeoTick>bossAt()-180 && NeoTick<bossAt()){
        label(291,200,"WARNING",green);label(225,220,"ENEMY ATTACK SHIP APPROACHING",green);
    }
    for(int i=0;i<EnemyNow;i++) if(paths[EnemyInd[i]].kind==3)
        meter(253,42,Enemy[EnemyInd[i]].hp*255/paths[EnemyInd[i]].maxHp);
    SelectObject(dc,old);
    sprintf_s(s,"1: %3d   t1: %3d   t2: %3d",EnemyNow,Tama1Now,Tama2Now);label(16,462,s,green);
    SYSTEMTIME now;GetLocalTime(&now);
    sprintf_s(s,"%02d:%02d:%02d",now.wHour,now.wMinute,now.wSecond);label(400,462,s,green);
    sprintf_s(s,"AUTO : %d",ConfigDat.DrawMode);label(541,462,s,gray);
}
