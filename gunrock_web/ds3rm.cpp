#include <algorithm>
#include <cstring>
#include <iostream>
#include <string>

#include "Disk.h"
#include "LocalFileSystem.h"
#include "ufs.h"

using namespace std;

int main(int argc, char *argv[])
{
  if (argc != 4)
  {
    cerr << argv[0] << ": diskImageFile parentInode entryName" << endl;
    return 1;
  }

  Disk disk(argv[1], UFS_BLOCK_SIZE);
  LocalFileSystem fileSystem(&disk);
  int parentInode = stoi(argv[2]);
  string entryName = string(argv[3]);

  int unlinkReturnCode = fileSystem.unlink(parentInode, entryName);
  if (unlinkReturnCode < 0)
  {
    cerr << "Error removing entry" << endl;
    return 1;
  }

  return 0;
}
