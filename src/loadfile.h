#ifndef _LOADFILE_H_
#define _LOADFILE_H_
BOOL DoesFileExist(const char*);
void InitFileLoader(const char*,const char*);
BOOL LoadFile(const char*);
BOOL LoadRootFile(const char*);
#endif
