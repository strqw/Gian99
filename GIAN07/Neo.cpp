#include "GIAN.h"
#include "Neo.h"

extern HWND hWndMain;
FVOID GameSTD_Init(void);
static FVOID NeoFrame(void);
bool NeoWide=false, NeoDebug=false;
enum Page { Main, Settings, Records, Music, Select, Flight, Paused, Lost, Clear };
static Page page=Main;
static int cursor, mainRow, ticks, repeat, track=-1, spectrum[144];
static WORD held;

static const char* menu[]={"Start","Config","Score","Music","Exit"};
static const char* weapons[]={"Wide","Homing","Laser","??????","Wide(Debug)","Homing(Debug)","Laser(Debug)"};
static const char* music[]={"- Plastic Space -","- Frontal Attack -","- Inventive City -"};

static const int rows[]={5,5,1,4,7,0,2,2,1};
static unsigned long long scores[5];
static const COLORREF green=RGB(64,236,126), white=RGB(230,230,243);

bool NeoVisible(){return GameMain==NeoFrame;}
static void change(Page next,int row=0){
    if(next==Main || next==Clear || next==Lost) NeoPlayTrack(-1);
    page=next; cursor=row; repeat=0; held=Key_Data;
}

void NeoAudioFocus(bool active){
    if(track==1) mciSendStringW(active?L"play neoBoss repeat":L"pause neoBoss",nullptr,0,nullptr);
    else if(track>=0){
        if(active) Mid_Play();
        else Mid_Stop();
    }
}
void NeoPlayTrack(int n){
    if(track==1) mciSendStringW(L"close neoBoss",nullptr,0,nullptr);
    Mid_Stop(); Mid_TableInit();
    track=-1;
    if(n<0 || n>2 || !(ConfigDat.SoundFlags&SNDF_MIDI_ENABLE)) return;
    if(n==1){
        if(mciSendStringW(L"open \"Music\\Frontal Attack.mp3\" type mpegvideo alias neoBoss",nullptr,0,nullptr)) return;
    }else{
        char name[64];
        strcpy_s(name,n==0?"Music\\Plastic Space.mid":"Music\\Inventive City.mid");
        if(!Mid_Load(name)) return;
    }
    track=n;
    NeoAudioFocus(true);
}

void NeoTitle(){
    NeoWide=false; NeoDebug=false; GameStage=0;
    GrpSetClip(0,0,639,479);
    MWinForceClose();
    if(FILE* f=fopen("NeoScores.dat","rb")){
        fread(scores,sizeof scores,1,f); fclose(f);
    }
    GameMain=NeoFrame;
    change(Main,mainRow);

}
static void finish(Page result){
    if(!NeoDebug){
        for(int i=0;i<5;i++) if((unsigned long long)Viv.score>scores[i]){
            for(int j=4;j>i;j--) scores[j]=scores[j-1];
            scores[i]=Viv.score;
            if(FILE* f=fopen("NeoScores.dat","wb")){
                fwrite(scores,sizeof scores,1,f); fclose(f);
            }
            break;
        }
    }
    change(result);
}
static void launch(int choice){
    if(choice==3){ SndPlay(SOUND_ID_CANCEL); return; }
    NeoWide=true; NeoDebug=choice>=4;
    GameSTD_Init(); PlayRankReset(); MaidSet();
    Viv.weapon=choice%4;
    Viv.exp=NeoDebug ? 255 : 0;
    Viv.y=Viv.opy=380*64; Viv.muteki=NeoDebug?2:0;
    SclInfo.MsgFlag=FALSE;
    change(Flight); NeoStartStage(1);
}
static void settings(int dir){
    switch(cursor){
        case 0: ConfigDat.GameLevel=(ConfigDat.GameLevel+dir+4)%4; break;
        case 1: ConfigDat.PlayerStock=(ConfigDat.PlayerStock+dir+7)%7; break;
        case 2: ConfigDat.BombStock=(ConfigDat.BombStock+dir+4)%4; break;
        case 3: ConfigDat.DrawMode=(ConfigDat.DrawMode+dir+4)%4; break;
        default: change(Main,1);break;
    }
}
static void action(){
    SndPlay(SOUND_ID_SELECT);
    switch(page){
        case Main:
            mainRow=cursor;
            if(cursor==4) PostMessage(hWndMain,WM_SYSCOMMAND,SC_CLOSE,0);
            else change(cursor==0?Select:cursor==1?Settings:cursor==2?Records:Music);
            break;
        case Settings: settings(1); break;
        case Records: change(Main,2); break;
        case Music:
            if(cursor==3) change(Main,3);
            else NeoPlayTrack(cursor);
            break;
        case Select: launch(cursor);break;
        case Paused: if(cursor) NeoTitle(); else change(Flight);break;
        case Lost: if(cursor) NeoTitle(); else {NeoWide=false;change(Select);}break;
        case Clear: NeoTitle();break;
        default:break;
    }
}
static FVOID NeoFrame(){
    Key_Read();
    WORD edge=Key_Data&~held;
    if(held==Key_Data && (held==KEY_UP||held==KEY_DOWN||held==KEY_LEFT||held==KEY_RIGHT)){
        if(++repeat>=20 && repeat%5==0) edge=held;
    } else repeat=0;
    held=Key_Data; ++ticks;
    if(page==Flight){
        if(edge&KEY_ESC) change(Paused);
        else {
            NeoMoveStage();
            if(Viv.bGameOver) finish(Lost);
            else if(NeoClear>=150){
                if(GameStage==1) NeoStartStage(2);
                else finish(Clear);
            }
        }
    } else if(edge&(KEY_ESC|KEY_BOMB)){
        SndPlay(SOUND_ID_CANCEL);
        if(page==Main) cursor=4;
        else if(page==Paused) change(Flight);
        else if(NeoWide) NeoTitle();
        else change(Main,mainRow);
    } else if(edge&(KEY_UP|KEY_DOWN)){
        cursor=(cursor+rows[page]+((edge&KEY_UP)?-1:1))%rows[page];
        SndPlay(SOUND_ID_SELECT);
    } else if(page==Settings && cursor<4 && (edge&(KEY_LEFT|KEY_RIGHT))) {
        settings((edge&KEY_LEFT)?-1:1); SndPlay(SOUND_ID_SELECT);
    } else if(edge&(KEY_TAMA|KEY_RETURN)) action();

    if(page==Music){
        for(int i=0;i<144;i++){
            int peak=0;
            for(int j=max(0,i-14);j<=min(127,i-2);j++)
                for(int ch=0;ch<16;ch++)
                    peak=max(peak,int(Mid_PlayTable[ch][j])/2-abs(i-8-j)*6);
            spectrum[i]=max(peak,spectrum[i]-2);
        }
        for(auto& channel:Mid_PlayTable) for(auto& v:channel) if(v) v-=(v>>3)+1;
    }
    if(ConfigDat.DrawMode>1 && ticks%ConfigDat.DrawMode) return;
    GrpCls();
    if(NeoWide) NeoDrawStage();
    GrpFlip();
}

static void fill(HDC dc,int x,int y,int w,int h,COLORREF c){
    RECT r={x,y,x+w,y+h}; SetDCBrushColor(dc,c);
    FillRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));
}
static void text(HDC dc,int x,int y,const char* str,COLORREF col=white){
    SetTextColor(dc,col); TextOutA(dc,x,y,str,(int)strlen(str));
}
static void panel(HDC dc,int x,int y,int w,int n,int selection){
    int h=16*n+6;
    fill(dc,x,y,w,h,RGB(68,68,78));
    fill(dc,x+1,y+1,w-2,h-2,RGB(194,194,194));
    fill(dc,x+2,y+2,w-4,h-4,RGB(95,95,106));
    fill(dc,x+3,y+3,w-6,h-6,RGB(0,0,65));
    if(selection>=0) fill(dc,x+3,y+3+16*selection,w-6,16,RGB(174,0,62));
}
// Recover the light brush strokes from the retail title bitmap. No external artwork.
static void logo(HDC dc){
    static DWORD ink[80][256];
    static bool loaded=false;
    if(!loaded){
        loaded=true;
        BIT_DEVICE* f=FilStartR("GRAPH.DAT",BD_FILE_READ);
        BYTE* data=f?MemExpand(f,24):NULL;
        if(f) FilEnd(f);
        if(data){
            auto header=(BITMAPFILEHEADER*)data;
            RGBQUAD* palette=(RGBQUAD*)(data+54);
            for(int y=0;y<80;y++) for(int x=0;x<256;x++){
                RGBQUAD q=palette[data[header->bfOffBits+(395-134-y)*640+62+x]];
                if(q.rgbBlue>60 && q.rgbRed>52)
                    ink[y][x]=RGB(q.rgbRed/2,q.rgbGreen/2,q.rgbBlue);
            }
            LocalFree(data);
        }
    }
    for(int y=0;y<80;y++) for(int x=0;x<256;x++){
        if(!ink[y][x]) continue;
        int k=55+sinl(x*2+y+ticks*2,40);
        DWORD v=ink[y][x];
        SetPixelV(dc,174+x,282+y,RGB(GetRValue(v)*k/100,GetGValue(v)*k/100,GetBValue(v)*k/100));
    }
    TextOutW(dc,416,330,L"仮",1);
}
// Indexed system sheet and debugger alphabet. Index zero is the colour key.
void NeoSprite(HDC dc,int x,int y,int sx,int sy,int w,int h,bool font){
    struct Sheet {
        BYTE* data;
        Sheet(int entry){
            BIT_DEVICE* f=FilStartR("GRAPH.DAT",BD_FILE_READ);
            data=f?MemExpand(f,entry):nullptr;
            if(f) FilEnd(f);
            if(data){
                auto info=(BITMAPINFOHEADER*)(data+14);
                if(info->biWidth!=640 || info->biHeight!=480 || info->biBitCount!=8){
                    LocalFree(data);data=nullptr;
                }
            }
        }
        ~Sheet(){if(data) LocalFree(data);}
    };
    static Sheet systemSheet(0), letters(12);
    BYTE* data=font?letters.data:systemSheet.data;
    if(!data) return;
    auto palette=(RGBQUAD*)(data+54);
    auto bits=data+((BITMAPFILEHEADER*)data)->bfOffBits;
    for(int j=0;j<h;j++) for(int i=0;i<w;i++){
        BYTE id=bits[(479-sy-j)*640+sx+i];
        if(id){
            auto c=palette[id];
            SetPixelV(dc,x+i,y+j,RGB(c.rgbRed,c.rgbGreen,c.rgbBlue));
        }
    }
}
static void title(HDC dc){
    for(int i=0;i<18;i++){
        int age=(ticks+i*17)%306, d=(ticks-age)/3+i*71;
        int x=320+cosl(d,age), y=300+sinl(d,age);
        if(y<8||y>472) continue;
        int intensity=140+sinl(age*2,65);
        fill(dc,x-2,y-2,5,5,RGB(intensity/5,0,12));
        fill(dc,x-1,y-1,3,3,RGB(intensity,0,42));
        SetPixelV(dc,x,y,RGB(255,intensity/2,104));
    }
    SetTextColor(dc,white); logo(dc);
    panel(dc,156,46,358,1,-1);
    SetTextCharacterExtra(dc,1);
    text(dc,169,49,"Project B.G. MultiWindowSystem  Mk-II");
    SetTextCharacterExtra(dc,0);
    panel(dc,76,166,98,5,page==Main?cursor:mainRow);
    for(int i=0;i<5;i++) text(dc,97,169+i*16,menu[i]);
}
void NeoPaint(HDC dc){
    auto old=SelectObject(dc,WinGrpInfo.NormalFont); SetBkMode(dc,TRANSPARENT);
    char buf[96];
    if(NeoWide) NeoDrawHud(dc);
    else if(page==Select){
        panel(dc,76,166,160,7,cursor);
        for(int i=0;i<7;i++) text(dc,97,169+i*16,weapons[i]);
    } else title(dc);
    if(page==Music){
        panel(dc,86,176,368,4,cursor);
        for(int i=0;i<3;i++){
            int y=179+16*i;
            text(dc,107,y,"#");sprintf_s(buf,"%02d",i);text(dc,115,y,buf,green);
            text(dc,138,y,":");text(dc,154,y,music[i]);
        }
        text(dc,107,227,"Exit");
        fill(dc,460,439,145,1,white);
        for(int i=0;i<144;i++){
            if(i%10==0) fill(dc,460+i,440,1,5,white);
            for(int k=0;k<spectrum[i];k++) SetPixelV(dc,460+i,438-k,RGB(255,max(0,244-k*10),max(0,200-k*17)));
        }
    } else if(page==Settings){
        const char* labels[]={"Difficulty","Player","Bomb","Draw skip","Exit"};
        const char* levels[]={"Easy","Normal","Hard","Lunatic"};
        int val[]={0,ConfigDat.PlayerStock+1,ConfigDat.BombStock,ConfigDat.DrawMode};
        panel(dc,86,176,240,5,cursor);
        for(int i=0;i<5;i++){
            text(dc,107,179+i*16,labels[i]);
            if(i<4){
                sprintf_s(buf,"%d",val[i]);text(dc,239,179+i*16,i?buf:levels[ConfigDat.GameLevel],green);
            }
        }
    } else if(page==Records){
        panel(dc,86,176,240,6,5);
        for(int i=0;i<5;i++){sprintf_s(buf,"%02d   %013llu",i+1,scores[i]);text(dc,107,179+i*16,buf,green);}
        text(dc,107,259,"Exit");
    } else if(page==Paused||page==Lost||page==Clear){
        panel(dc,237,206,166,page==Clear?2:3,cursor+1);
        text(dc,252,209,page==Paused?"Pause":page==Lost?"Game Over":"Stage Clear");
        text(dc,252,225,page==Paused?"Resume":page==Lost?"Retry":"Title");
        if(page!=Clear) text(dc,252,241,"Title");
    }
    if(!NeoWide && page!=Select){
        sprintf_s(buf,"AUTO : %d",ConfigDat.DrawMode);text(dc,540,462,buf);
    }
    SelectObject(dc,old);
}
