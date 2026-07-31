#include <algorithm>
#include <cstring>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "Disk.h"
#include "LocalFileSystem.h"
#include "StringUtils.h"
#include "ufs.h"

using namespace std;

bool compareByName(const dir_ent_t &a, const dir_ent_t &b)
{
  return std::strcmp(a.name, b.name) < 0;
}

int main(int argc, char *argv[])
{
  if (argc != 3)
  {
    cerr << argv[0] << ": diskImageFile directory" << endl;
    cerr << "For example:" << endl;
    cerr << "    $ " << argv[0] << " tests/disk_images/a.img /a/b" << endl;
    return 1;
  }

  Disk disk(argv[1], UFS_BLOCK_SIZE);
  LocalFileSystem fileSystem(&disk);
  string directory = string(argv[2]);

  vector<string> targetPath;
  stringstream ss(directory);
  string element;

  while (getline(ss, element, '/'))
  {
    if (!element.empty())
    {
      targetPath.push_back(element);
    }
  }

  int inodeNumber = 0;

  for (size_t idx = 0; idx < targetPath.size(); idx++)
  {
    inodeNumber = fileSystem.lookup(inodeNumber, targetPath[idx]);

    if ((inodeNumber == -ENOTFOUND) || (inodeNumber == -EINVALIDINODE))
    {
      cerr << "Directory not found" << endl;
      return 1;
    }
  }

  inode_t targetInode;
  int statReturnCode = fileSystem.stat(inodeNumber, &targetInode);

  if (statReturnCode == -EINVALIDINODE)
  {
    cerr << "Directory not found" << endl;
    return -1;
  }

  if (targetInode.type == UFS_DIRECTORY)
  {
    char *buffer = new char[targetInode.size];
    dir_ent_t *entries = (dir_ent_t *)buffer;
    int numOfEntries = (targetInode.size) / sizeof(dir_ent_t);

    fileSystem.read(inodeNumber, buffer, targetInode.size);

    sort(entries, entries + numOfEntries,
         [](const dir_ent_t &a, const dir_ent_t &b)
         { return string(a.name) < string(b.name); });

    for (size_t idx = 0; idx < (size_t)numOfEntries; idx++)
    {
      cout << entries[idx].inum << '\t' << entries[idx].name << endl;
    }

    delete[] buffer;
  }
  else
  {
    cout << inodeNumber << '\t' << targetPath[(targetPath.size() - 1)] << endl;
  }

  return 0;
}
