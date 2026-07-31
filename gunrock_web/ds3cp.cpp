#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

#include <fcntl.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/uio.h>
#include <unistd.h>

#include "Disk.h"
#include "LocalFileSystem.h"
#include "ufs.h"

using namespace std;

int main(int argc, char *argv[])
{
  if (argc != 4)
  {
    cerr << argv[0] << ": diskImageFile src_file dst_inode" << endl;
    cerr << "For example:" << endl;
    cerr << "    $ " << argv[0] << " tests/disk_images/a.img dthread.cpp 3"
         << endl;
    return 1;
  }

  Disk disk(argv[1], UFS_BLOCK_SIZE);
  LocalFileSystem fileSystem(&disk);
  string srcFile = string(argv[2]);
  int dstInode = stoi(argv[3]);

  ifstream file(srcFile, ios::binary);
  if (!file)
  {
    cerr << "Could not write to dst_file" << endl;
    return 1;
  }
  vector<char> srcFileText((istreambuf_iterator<char>(file)),
                           istreambuf_iterator<char>());

  inode_t fileInode;
  int statReturnCode = fileSystem.stat(dstInode, &fileInode);
  if (statReturnCode == -EINVALIDINODE || fileInode.type != UFS_REGULAR_FILE)
  {
    cerr << "Could not write to dst_file" << endl;
    return 1;
  }

  int writeReturnCode =
      fileSystem.write(dstInode, srcFileText.data(), srcFileText.size());
  if (writeReturnCode < 0)
  {
    cerr << "Could not write to dst_file" << endl;
    return 1;
  }

  return 0;
}
