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
  if (argc != 3)
  {
    cerr << argv[0] << ": diskImageFile inodeNumber" << endl;
    return 1;
  }

  Disk disk(argv[1], UFS_BLOCK_SIZE);
  LocalFileSystem fileSystem(&disk);
  int inodeNumber = stoi(argv[2]);

  inode_t fileInode;
  int statReturnCode = fileSystem.stat(inodeNumber, &fileInode);
  if ((statReturnCode == -EINVALIDINODE) || (fileInode.type == UFS_DIRECTORY))
  {
    cerr << "Error reading file" << endl;
    return 1;
  }

  int numOfBlocks = fileInode.size / UFS_BLOCK_SIZE;
  if ((fileInode.size % UFS_BLOCK_SIZE) != 0)
  {
    numOfBlocks++;
  }

  cout << "File blocks" << endl;
  for (size_t idx = 0; idx < (size_t)numOfBlocks; idx++)
  {
    cout << fileInode.direct[idx] << endl;
  }
  cout << endl;

  cout << "File data" << endl;
  char *buffer = new char[fileInode.size + 1];
  fileSystem.read(inodeNumber, buffer, fileInode.size);

  buffer[fileInode.size] = '\0';
  cout << buffer;
  delete[] buffer;

  return 0;
}
