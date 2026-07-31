#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "Disk.h"
#include "LocalFileSystem.h"
#include "ufs.h"

using namespace std;

int main(int argc, char *argv[])
{
  if (argc != 4)
  {
    cerr << argv[0] << ": diskImageFile parentInode directory" << endl;
    cerr << "For example:" << endl;
    cerr << "    $ " << argv[0] << " a.img 0 a" << endl;
    return 1;
  }

  Disk disk(argv[1], UFS_BLOCK_SIZE);
  LocalFileSystem fileSystem(&disk);
  int parentInode = stoi(argv[2]);
  string directory = string(argv[3]);

  int createReturnCode =
      fileSystem.create(parentInode, UFS_DIRECTORY, directory);
  if (createReturnCode < 0)
  {
    cerr << "Error creating directory" << endl;
    return 1;
  }

  return 0;
}
