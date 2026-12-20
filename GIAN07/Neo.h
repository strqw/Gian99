#pragma once
// Only the reconstructed run uses these bounds. The release scripts retain their coordinates.
extern bool NeoWide;
constexpr int NeoLeft=40, NeoRight=599, NeoTop=40, NeoBottom=439;
#define SHOT_LEFT   (NeoWide ? NeoLeft*64   : GX_MIN)
#define SHOT_RIGHT  (NeoWide ? NeoRight*64  : GX_MAX)
#define SHOT_TOP    (NeoWide ? NeoTop*64    : GY_MIN)
#define SHOT_BOTTOM (NeoWide ? NeoBottom*64 : GY_MAX)
void NeoTitle();
void NeoPaint(HDC dc);
bool NeoVisible();
void NeoDrawCactus(int x, int y, bool miniature);
void NeoPlayTrack(int track);
void NeoStartStage(int number);
void NeoMoveStage();
void NeoDrawStage();
void NeoDrawHud(HDC dc);
extern int NeoTick;
extern int NeoClear;
extern bool NeoDebug;
void NeoAudioFocus(bool active);
void NeoSprite(HDC dc,int x,int y,int sx,int sy,int w,int h,bool font=false);
