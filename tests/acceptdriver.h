#ifndef _ACCEPTDRIVER_H_
#define _ACCEPTDRIVER_H_
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

//All that the acceptance scripts and reference matches need from the game. Only
//the drivers know how the game is made: the port replaces them, not the scripts
//and references.
//
// script -> bomber_accept.cpp ---+   +-> acceptdriver.cpp -> Windows game
//                                +---+                        |
// match  -> referencematch.cpp --+   +-> coredriver.cpp ----> src/core, src/ui
//
//Pictures are in picturedriver.h
//
//Players, columns and rows count from 1, from the top left corner. Impossible
//requests throw std::runtime_error.

typedef std::pair<int,int> Cell; //Column, row

enum class Key {Up,Down,Left,Right,Bomb,Detonator,FakeBomb};
enum class KeyState {Released,Held};
enum class Team {None,Red,Blue};

//The things a cell can hold, in the words of the scripts
const char* const WALL="a wall";
const char* const CRATE="a crate";
const char* const BOMB="a bomb"; //Fake ones look the same
const char* const MINE="a mine";
const char* const BLAST="a blast";

//In the order of the manual
const char* const BONUSES[]={
	"longer blast",
	"one more bomb",
	"longest blast",
	"short fuse",
	"normal fuse",
	"long fuse",
	"fake bombs",
	"remote bombs",
	"nuclear blast",
	"blow up all bombs",
	"teleport",
	"one more mine",
	"reversed keys"
};

struct Placed
{
	std::string Thing; //WALL, CRATE, or empty for a bonus alone
	std::string Bonus; //One of BONUSES, or empty
};

//What is not set here is as in a new game
struct Match
{
	int NbPlayers=2;
	unsigned int Seed=1;
	std::string Map; //Empty for the default one
	bool HasCrates=true;
	std::optional<int> NbBombs;
	std::optional<int> Reach;
	int NbMines=0;
	int SuddenDeathMs=0; //0 for never
	bool NormalFuseEndsReversed=false;
	std::optional<int> BotLevel; //0 to 3. When set, all players are bots
	std::map<Cell,Placed> Board; //For the first round only
	std::map<int,Cell> Starts;   //For the first round only
	std::map<int,Team> Teams;
};

struct Player
{
	double Column,Row; //Whole numbers are the middle of a cell
	bool IsAlive;
	int Points,Kills,Suicides;
};

void StartMatch(const struct Match& M);
void SetKey(int NumPlayer,Key K,KeyState State);
void RunFrame(int Ms);
struct Player GetPlayer(int NumPlayer);
int GetTeamPoints(Team T);
int GetRound(void); //From 1
int CountCrates(void);
std::vector<std::string> LookAt(Cell C); //All it holds

//All that a replayed match must give again: see reference/README.md. The names
//are always the same ones. Positions keep every bit
std::map<std::string,std::string> DescribeAll(void);
#endif
