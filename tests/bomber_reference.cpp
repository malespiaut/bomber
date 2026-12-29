//Compares the game with a reference, or records it: see reference/README.md
#include "reference.h"
#include <cstdio>
#include <cstdlib>
#include <stdexcept>

static const int EXIT_DIFFERENT=1;
static const int EXIT_BROKEN=2;

//The game changes the current folder
static std::string FullPath(const std::string& Path)
{
	char Full[_MAX_PATH];
	if(_fullpath(Full,Path.c_str(),sizeof(Full))==NULL)
		throw std::runtime_error("not a path: "+Path);
	return Full;
}

int main(int argc,char** argv)
{
	if(argc!=3)
	{
		printf("usage: bomber_reference REFERENCE FOLDER      compare, and write to FOLDER what differs\n"
			"       bomber_reference --record REFERENCE    replace the reference\n"
			"The current folder must hold the data of the game.\n");
		return EXIT_BROKEN;
	}

	try
	{
		const bool bRecord=std::string(argv[1])=="--record";
		const std::string Reference=FullPath(argv[bRecord?2:1]);
		const std::string File=Reference.substr(Reference.rfind('\\')+1);
		const std::string Name=File.substr(0,File.rfind('.'));
		const std::string Expected=bRecord?"":Reference;
		const std::string Written=bRecord?Reference:FullPath(std::string(argv[2])+"\\actual_"+File);
		const bool bPicture=File.substr(Name.size())==".png";
		const bool bSame=bPicture?DoPicture(Name,Expected,Written):DoMatch(Name,Expected,Written);
		return bSame?EXIT_SUCCESS:EXIT_DIFFERENT;
	}
	catch(const std::exception& e)
	{
		printf("broken: %s\n",e.what());
		return EXIT_BROKEN;
	}
}
