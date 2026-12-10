#include <SDL3/SDL.h>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#include "third_party/stb_image.h"
#include <SDL3/SDL_main.h>
#include "engine/world.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif
using namespace engine;
namespace {
constexpr float W=1280,H=720,T=40;
SDL_Texture* loadPng(SDL_Renderer*r,const std::filesystem::path&p){int w,h,n;auto pixels=stbi_load(p.string().c_str(),&w,&h,&n,4);if(!pixels)return nullptr;auto surface=SDL_CreateSurfaceFrom(w,h,SDL_PIXELFORMAT_RGBA32,pixels,w*4);auto texture=surface?SDL_CreateTextureFromSurface(r,surface):nullptr;SDL_DestroySurface(surface);stbi_image_free(pixels);if(texture)SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_LINEAR);return texture;}
void imageFit(SDL_Renderer*r,SDL_Texture*t,float x,float y,float w,float h){float tw,th;SDL_GetTextureSize(t,&tw,&th);float scale=std::min(w/tw,h/th);SDL_FRect dst{x+(w-tw*scale)/2,y+(h-th*scale)/2,tw*scale,th*scale};SDL_RenderTexture(r,t,nullptr,&dst);}
void color(SDL_Renderer*r,Uint8 a,Uint8 b,Uint8 c,Uint8 d=255){SDL_SetRenderDrawColor(r,a,b,c,d);}
void rect(SDL_Renderer*r,float x,float y,float w,float h){SDL_FRect q{x,y,w,h};SDL_RenderFillRect(r,&q);}
void text(SDL_Renderer*r,float x,float y,const std::string&s,float scale=2){SDL_SetRenderScale(r,scale,scale);SDL_RenderDebugText(r,x/scale,y/scale,s.c_str());SDL_SetRenderScale(r,1,1);}
void panel(SDL_Renderer*r,float x,float y,float w,float h){color(r,18,31,56,235);rect(r,x,y,w,h);color(r,103,198,193);SDL_FRect q{x,y,w,h};SDL_RenderRect(r,&q);}
#ifdef _WIN32
void checkForUpdates(const std::filesystem::path& directory) {
 const auto script = directory / "Check-for-updates.ps1";
 std::error_code error;
 if (!std::filesystem::is_regular_file(script, error) ||
     !std::filesystem::is_regular_file(directory / "installed-version.txt", error)) return;

 wchar_t systemDirectory[MAX_PATH];
 const auto length = GetSystemDirectoryW(systemDirectory, MAX_PATH);
 if (length == 0 || length >= MAX_PATH) return;
 const auto powershell = std::filesystem::path(systemDirectory) /
                         L"WindowsPowerShell/v1.0/powershell.exe";
 auto command = L"\"" + powershell.wstring() + L"\" -NoProfile -NonInteractive -ExecutionPolicy Bypass -File \"" +
                script.wstring() + L"\" -Automatic -GameProcessId " +
                std::to_wstring(GetCurrentProcessId());
 STARTUPINFOW startup{};
 startup.cb = sizeof(startup);
 PROCESS_INFORMATION process{};
 if (CreateProcessW(powershell.c_str(), command.data(), nullptr, nullptr, FALSE,
                    CREATE_NO_WINDOW, nullptr, directory.c_str(), &startup, &process)) {
  CloseHandle(process.hThread);
  CloseHandle(process.hProcess);
 }
}
#endif

void drawCup(SDL_Renderer* renderer, const Cup& cup, float camera) {
 const float x = cup.box.x - camera;
 const float y = cup.box.y;
 color(renderer, 91, 61, 52);
 rect(renderer, x + 23, y + 7, 9, 14);
 color(renderer, 255, 248, 236);
 rect(renderer, x + 24, y + 9, 6, 10);
 color(renderer, 94, 58, 44);
 rect(renderer, x + 24, y + 11, 3, 5);
 color(renderer, 255, 250, 239);
 rect(renderer, x, y + 2, 24, 21);
 rect(renderer, x + 3, y + 23, 18, 3);
 color(renderer, 110, 67, 45);
 rect(renderer, x + 2, y + 3, 20, 4);
 rect(renderer, x + 5, y + 12, 3, 4);
 rect(renderer, x + 15, y + 12, 3, 4);
 color(renderer, 205, 190, 172);
 const float stride = static_cast<int>(cup.box.x / 6) % 2 ? 3.f : 0.f;
 rect(renderer, x + 4, y + 26, 6, 4 - stride);
 rect(renderer, x + 14, y + 26, 6, 1 + stride);
}

}
int main(int argc,char**argv){
 bool smoke=argc>1&&std::string(argv[1])=="--smoke";
 if(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMEPAD)){std::cerr<<SDL_GetError()<<'\n';return 1;}
 SDL_Window* window=SDL_CreateWindow("KMSC Adventure",1280,720,SDL_WINDOW_RESIZABLE);if(!window){SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"KMSC Adventure",SDL_GetError(),nullptr);SDL_Quit();return 1;}
 SDL_Renderer*r=SDL_CreateRenderer(window,nullptr);if(!r){SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"KMSC Adventure",SDL_GetError(),window);SDL_DestroyWindow(window);SDL_Quit();return 1;}
 SDL_SetRenderLogicalPresentation(r,1280,720,SDL_LOGICAL_PRESENTATION_LETTERBOX);SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
 const std::filesystem::path directory(SDL_GetBasePath());
 const auto assets = directory / "assets";
#ifdef _WIN32
 if (!smoke) checkForUpdates(directory);
#endif
 auto chars=loadCharacters(assets/"characters");if(chars.empty()){SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"KMSC Adventure","No character configurations found in assets/characters.",window);SDL_DestroyRenderer(r);SDL_DestroyWindow(window);SDL_Quit();return 1;}
 std::vector<SDL_Texture*> portraits, sprites;for(const auto&c:chars){auto dir=assets/"characters"/c.id;auto idle=loadPng(r,dir/"idle.png");auto portrait=loadPng(r,dir/"portrait.png");sprites.push_back(idle);portraits.push_back(portrait);}
 char* pref=SDL_GetPrefPath("KMSC","Adventure");std::filesystem::path savePath=std::filesystem::path(pref?pref:".")/"save.json";SDL_free(pref);Save save=loadSave(savePath);int selected=0;for(int i=0;i<(int)chars.size();i++)if(chars[i].id==save.character)selected=i;
 SDL_Texture* capsule=loadPng(r,assets/"items"/"coffee-capsule.png");
 SDL_Texture* logo=loadPng(r,assets/"ui"/"logo.png");
 enum class Screen{Menu,Characters,Playing,Pause,Complete};Screen screen=Screen::Menu;int menu=0,levelIndex=1,score=0,levelCapsules=0;float timer=0,cam=0;Level level;Player player;std::vector<Cup> cups;bool running=true,jumpPressed=false,fullscreen=false;int frames=0;Uint64 previous=SDL_GetTicksNS();double accumulator=0;
 auto persist=[&](){try{saveAtomic(savePath,save);}catch(const std::exception&e){std::cerr<<"Save: "<<e.what()<<'\n';}};
 auto toggleFullscreen=[&](){if(SDL_SetWindowFullscreen(window,!fullscreen))fullscreen=!fullscreen;else SDL_Log("Fullscreen: %s",SDL_GetError());};
 auto start=[&](){try{level=loadLevel(assets/"levels"/levelFilename(levelIndex));cups=spawnCups(level);jumpPressed=false;player=Player{};player.box.x=level.spawnX;player.box.y=level.spawnY;player.health=chars[selected].health;score=0;levelCapsules=0;timer=0;cam=0;screen=Screen::Playing;}catch(const std::exception&e){std::cerr<<e.what()<<'\n';screen=Screen::Menu;}};
 auto activateMenu=[&](){if(menu==0){levelIndex=std::clamp(save.unlocked,1,levelCount);start();}else if(menu==1)screen=Screen::Characters;else if(menu==2)toggleFullscreen();else running=false;};
 auto damage=[&](){
  if (--player.health <= 0) { start(); return; }
  const int remainingHealth = player.health;
  player = Player{};
  player.box.x = level.spawnX;
  player.box.y = level.spawnY;
  player.health = remainingHealth;
  jumpPressed = false;
  cam = 0;
 };
 while(running){SDL_Event e;while(SDL_PollEvent(&e)){if(e.type==SDL_EVENT_QUIT)running=false;
 if(screen==Screen::Menu&&(e.type==SDL_EVENT_MOUSE_MOTION||e.type==SDL_EVENT_MOUSE_BUTTON_DOWN)){
  float x=0,y=0;float wx=e.type==SDL_EVENT_MOUSE_MOTION?e.motion.x:e.button.x;float wy=e.type==SDL_EVENT_MOUSE_MOTION?e.motion.y:e.button.y;
  if(SDL_RenderCoordinatesFromWindow(r,wx,wy,&x,&y)&&x>=756&&x<1164){for(int i=0;i<4;i++){float top=225+i*77;if(y>=top&&y<top+61){menu=i;if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&e.button.button==SDL_BUTTON_LEFT)activateMenu();break;}}}
 }
if(e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat){auto k=e.key.key;if(k==SDLK_F11){toggleFullscreen();continue;}if(screen==Screen::Menu){if(k==SDLK_UP||k==SDLK_W)menu=(menu+3)%4;if(k==SDLK_DOWN||k==SDLK_S)menu=(menu+1)%4;if(k==SDLK_RETURN||k==SDLK_SPACE){activateMenu();}}else if(screen==Screen::Characters){if(k==SDLK_LEFT||k==SDLK_A)selected=(selected+(int)chars.size()-1)%chars.size();if(k==SDLK_RIGHT||k==SDLK_D)selected=(selected+1)%chars.size();if(k==SDLK_RETURN||k==SDLK_SPACE){save.character=chars[selected].id;persist();screen=Screen::Menu;}if(k==SDLK_ESCAPE)screen=Screen::Menu;}else if(screen==Screen::Playing){if(k==SDLK_SPACE||k==SDLK_UP)jumpPressed=true;if(k==SDLK_ESCAPE)screen=Screen::Pause;}else if(screen==Screen::Pause){if(k==SDLK_ESCAPE||k==SDLK_RETURN)screen=Screen::Playing;if(k==SDLK_Q)screen=Screen::Menu;}else if(screen==Screen::Complete){if(k==SDLK_RETURN||k==SDLK_SPACE){if(levelIndex<levelCount){levelIndex++;start();}else screen=Screen::Menu;}}}}
 Uint64 now=SDL_GetTicksNS();double elapsed=std::min((now-previous)/1e9,0.1);previous=now;accumulator+=elapsed;const bool*keys=SDL_GetKeyboardState(nullptr);while(accumulator>=1.0/60){if(screen==Screen::Playing){Input in;in.horizontal=(keys[SDL_SCANCODE_D]||keys[SDL_SCANCODE_RIGHT])-(keys[SDL_SCANCODE_A]||keys[SDL_SCANCODE_LEFT]);in.jumpHeld=keys[SDL_SCANCODE_SPACE]||keys[SDL_SCANCODE_UP];in.jumpPressed=jumpPressed;in.sprint=keys[SDL_SCANCODE_LSHIFT]||keys[SDL_SCANCODE_RSHIFT];jumpPressed=false;const Rect previousBox=player.box;step(player,level,in,1.f/60,chars[selected]);timer+=1.f/60;cam+=((std::clamp(player.box.x-400.f,0.f,std::max(0.f,level.width*T-W)))-cam)*.09f;
 bool hit = player.box.y > level.height * T + 100;
 for (auto cup = cups.begin(); cup != cups.end() && !hit;) {
  patrol(*cup, level, 1.f / 60);
  const auto contact = contactCup(previousBox, player, *cup);
  if (contact == CupContact::Stomp) {
   player.box.y = cup->box.y - player.box.h;
   player.vy = -chars[selected].jump * 0.65f;
   player.grounded = false;
   player.jumpsUsed = 1;
   player.coyote = player.buffer = 0;
   score += 200;
   cup = cups.erase(cup);
  } else {
   hit = contact == CupContact::Hit;
   ++cup;
  }
 }
 bool goal = false;
 for (int y = 0; y < level.height && !hit; ++y) {
  for (int x = 0; x < level.width && !hit; ++x) {
   char& tile = level.rows[y][x];
   if ((tile != 'C' && tile != 'G' && tile != 'H') ||
       !overlaps(player.box, {x * T, y * T, T, T})) continue;
   if (tile == 'C') { tile = '.'; score += 100; ++levelCapsules; }
   else if (tile == 'G') goal = true;
   else hit = true;
  }
 }
 if (hit) damage();
 else if (goal) {
  save.unlocked = std::max(save.unlocked, std::min(levelCount, levelIndex + 1));
  save.coins += levelCapsules;
  save.bestScore = std::max(save.bestScore, score);
  persist();
  screen = Screen::Complete;
 }
 }
 accumulator-=1.0/60;}
 const bool cafeTheme = levelIndex > 1 &&
  (screen == Screen::Playing || screen == Screen::Pause || screen == Screen::Complete);
 const bool teaTheme = cafeTheme && (levelIndex == 3 || levelIndex == 5 || levelIndex == 7 || levelIndex == 9);
 if (teaTheme) color(r, 105, 150, 128);
 else if (cafeTheme) color(r, 145, 102, 90);
 else color(r,95,183,226);
 SDL_RenderClear(r);
 // Layered drifting clouds give the floating islands a sense of depth.
 for(int i=0;i<8;i++){float x=std::fmod(i*245.f-cam*.18f+4000,1960)-180;float y=125+(i%3)*110;if(cafeTheme)color(r,255,228,193,115);else color(r,205,238,244,125);rect(r,x,y+18,125,24);rect(r,x+22,y,65,34);rect(r,x+75,y+8,43,27);}
 if(cafeTheme)color(r,72,48,53,75);else color(r,112,193,222,140);for(int i=0;i<9;i++){float x=std::fmod(i*210.f-cam*.3f+4000,1890)-200;rect(r,x,530,155,190);}
 if(screen==Screen::Playing||screen==Screen::Pause||screen==Screen::Complete){for(int y=0;y<level.height;y++)for(int x=std::max(0,(int)(cam/T));x<std::min(level.width,(int)((cam+W)/T)+2);x++){char t=level.rows[y][x];float px=x*T-cam,py=y*T;if(t=='#'){color(r,152,91,58);rect(r,px,py,40,40);if(cafeTheme&&!teaTheme)color(r,158,103,63);else color(r,71,164,92);rect(r,px,py,40,9);if(cafeTheme&&!teaTheme)color(r,250,195,126);else color(r,125,211,113);rect(r,px,py,40,4);color(r,112,65,49);rect(r,px+6,py+20,10,5);rect(r,px+25,py+30,9,4);}else if(t=='C'){if(capsule)imageFit(r,capsule,px+3,py+3,34,34);else{color(r,224,156,56);rect(r,px+11,py+13,18,16);color(r,255,217,137);rect(r,px+8,py+8,24,7);}}else if(t=='H'){color(r,236,99,86);rect(r,px,py+25,40,15);}else if(t=='G'){color(r,230,240,217);rect(r,px+17,py-40,5,80);color(r,250,176,77);rect(r,px+22,py-40,35,24);}}
 for (const auto& cup : cups) drawCup(r, cup, cam);
 if(sprites[selected])imageFit(r,sprites[selected],player.box.x-cam-12,player.box.y-20,56,68);else{color(r,255,154,90);rect(r,player.box.x-cam,player.box.y,player.box.w,player.box.h);color(r,39,47,63);rect(r,player.box.x-cam+8,player.box.y+12,5,5);rect(r,player.box.x-cam+21,player.box.y+12,5,5);}
 panel(r,20,20,780,58);color(r,255,255,255);text(r,38,38,chars[selected].name+"  HP "+std::to_string(player.health)+"  CAPSULES "+std::to_string(levelCapsules)+"  SCORE "+std::to_string(score)+"  TIME "+std::to_string((int)timer),2);text(r,W-24-level.name.size()*16,38,level.name,2);color(r,255,255,255);text(r,20,675,"SPACE X2: DOUBLE JUMP   SHIFT: SPRINT",2);
 }else{if(logo)imageFit(r,logo,95,80,330,330);color(r,255,222,140);text(r,100,420,"KMSC",8);color(r,185,225,222);text(r,104,650,"A GAME BY SEADEVS",2);}
 if(screen==Screen::Menu){panel(r,720,70,480,590);color(r,255,255,255);text(r,760,147,"LET'S PLAY",4);const char*opts[]={"START ADVENTURE","CHARACTERS",fullscreen?"WINDOWED MODE":"FULLSCREEN","EXIT GAME"};for(int i=0;i<4;i++){float y=225+i*77;bool active=i==menu;color(r,active?248:38,active?187:61,active?102:79);rect(r,756,y,408,61);color(r,active?39:223,active?48:239,active?59:235);text(r,778,y+19,std::string(active?">  ":"   ")+opts[i],2);}}
 if (screen == Screen::Characters) {
  panel(r, 150, 70, 980, 580);
  color(r, 255, 255, 255);
  text(r, 200, 105, "CHOOSE YOUR CHARACTER", 3);
  constexpr int columns = 4;
  constexpr int pageSize = 8;
  const int pageStart = selected / pageSize * pageSize;
  const int pageEnd = std::min(static_cast<int>(chars.size()), pageStart + pageSize);
  for (int i = pageStart; i < pageEnd; ++i) {
   const int slot = i - pageStart;
   const float x = 200 + (slot % columns) * 225.f;
   const float y = 160 + (slot / columns) * 170.f;
   if (i == selected) color(r, 255, 204, 105);
   else color(r, 83, 130, 145);
   rect(r, x, y, 195, 150);
   if (portraits[i]) imageFit(r, portraits[i], x + 5, y + 5, 185, 140);
   else {
    color(r, 31, 48, 62);
    text(r, x + 12, y + 52, std::to_string(i + 1), 4);
   }
  }
  color(r, 255, 255, 255);
  text(r, 200, 515, chars[selected].name, 3);
  text(r, 200, 553, chars[selected].description, 2);
  text(r, 200, 606, "LEFT / RIGHT: SELECT     ENTER: CONFIRM", 2);
 }
 if(screen==Screen::Pause||screen==Screen::Complete){panel(r,380,220,520,260);color(r,255,255,255);text(r,430,270,screen==Screen::Pause?"PAUSED":"LEVEL COMPLETE!",4);text(r,430,350,screen==Screen::Pause?"ENTER: RESUME   Q: MENU":"ENTER: CONTINUE",2);}
 SDL_RenderPresent(r);if(smoke&&++frames>=10)running=false;SDL_Delay(1);
 }
 SDL_DestroyTexture(capsule);SDL_DestroyTexture(logo);for(auto t:portraits)SDL_DestroyTexture(t);for(auto t:sprites)SDL_DestroyTexture(t);SDL_DestroyRenderer(r);SDL_DestroyWindow(window);SDL_Quit();return 0;
}
