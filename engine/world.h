#pragma once
#include <string>
#include <vector>
#include <filesystem>
namespace engine {
struct Rect { float x{},y{},w{},h{}; };
bool overlaps(const Rect&, const Rect&);
struct Character { std::string id,name,description; float speed=250, sprint=360, jump=600; int health=3; };
std::vector<Character> loadCharacters(const std::filesystem::path& root);
struct Level { std::string name; int width=80, height=18; float spawnX=100,spawnY=400; std::vector<std::string> rows; };
Level loadLevel(const std::filesystem::path& path);
struct Save { std::string character="character_01"; int unlocked=1, coins=0, bestScore=0; };
Save loadSave(const std::filesystem::path& path);
void saveAtomic(const std::filesystem::path& path,const Save& save);
struct Player { Rect box{100,400,32,48}; float vx=0,vy=0,coyote=0,buffer=0; bool grounded=false; int jumpsUsed=0; int health=3; };
struct Input { int horizontal=0; bool jumpPressed=false,jumpHeld=false,sprint=false; };
void step(Player&,const Level&,const Input&,float dt,const Character&);
}
