#ifndef _PLATFORM_FILES_H_
#define _PLATFORM_FILES_H_
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

//All names are in UTF-8. Folders end with a slash, or are empty for the working directory
struct GameFolders
{
	std::string Data; //Holds the default files, skins/ and maps/
	std::string Saves; //For settings and scores
	std::string Skin; //Its files come before the default ones. Empty for the default skin
};

std::string FolderOf(const std::string& Path); //With a slash at the end
std::string FindSkinFile(const GameFolders& Folders,const std::string& Name); //Empty if there is none
//The folder of the game, else the one of the user if the game may not write into its own
std::string ChooseSaveFolder(const std::string& Game,const std::string& User);

//In the order of the names, without looking at capitals. Empty if the folder does not exist.
//A name that is not in UTF-8, on another system than Windows, is left out
std::vector<std::string> ListFolders(const std::string& Folder,const std::string& Needed=""); //Only those that hold this file
std::vector<std::string> ListFiles(const std::string& Folder,const std::string& Extension="");
const char RECEIVED_SKIN[]="~recv"; //In the place of a name: the one from another player that is not complete
std::string SkinFolder(const GameFolders& Folders,const std::string& Skin); //Empty for the default skin, which has no name
bool CanBeSkin(const std::string& Name); //False for the one above, and for a name that is too long for the game
std::string MapPath(const GameFolders& Folders,const std::string& Map); //Without a name: the default map
std::string ConfigPath(const GameFolders& Folders,const std::string& Config); //Without a name: the last settings
//What the player can choose, as it is on the disk now. A name that is too long for the game is left out
std::vector<std::string> ListSkins(const GameFolders& Folders);
std::vector<std::string> ListMaps(const GameFolders& Folders);
std::vector<std::string> ListConfigs(const GameFolders& Folders); //Without ".txt"

bool DoesFileExist(const std::string& Path);
bool IsNameFree(const std::string& Path); //No file, no folder and no link, also to nowhere
bool IsSameFile(const std::string& A,const std::string& B); //Windows has more than one way to write a name
FILE* OpenFile(const std::string& Path,const char* szMode); //As fopen
bool RenameFile(const std::string& From,const std::string& To); //Replaces To
void RemoveFile(const std::string& Path);
bool MakeFolder(const std::string& Path); //False if it was there before, or can not be
void RemoveFolder(const std::string& Path); //With all that is in it. Of a link, only the link

bool LoadFileData(const std::string& Path,std::string& Data,size_t MaxSize=SIZE_MAX); //False for a longer file
//The old file stays whole until the new one is complete
bool SaveFileData(const std::string& Path,const std::string& Data);
#endif
