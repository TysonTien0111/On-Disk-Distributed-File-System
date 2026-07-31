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
  if (argc != 2)
  {
    cerr << argv[0] << ": diskImageFile" << endl;
    return 1;
  }

  Disk disk(argv[1], UFS_BLOCK_SIZE);
  LocalFileSystem fileSystem(&disk);

  super_t superBlock;
  fileSystem.readSuperBlock(&superBlock);
  cout << "Super" << endl;
  cout << "inode_region_addr " << superBlock.inode_region_addr << endl;
  cout << "inode_region_len " << superBlock.inode_region_len << endl;
  cout << "num_inodes " << superBlock.num_inodes << endl;
  cout << "data_region_addr " << superBlock.data_region_addr << endl;
  cout << "data_region_len " << superBlock.data_region_len << endl;
  cout << "num_data " << superBlock.num_data << endl;
  cout << endl;

  unsigned char *inodeBitmap =
      new unsigned char[(superBlock.inode_bitmap_len * UFS_BLOCK_SIZE)];
  fileSystem.readInodeBitmap(&superBlock, inodeBitmap);
  cout << "Inode bitmap" << endl;

  for (size_t idx = 0;
       idx < (size_t)(superBlock.num_inodes / 8); idx++)
  {
    cout << static_cast<unsigned int>(inodeBitmap[idx]) << " ";
  }
  cout << '\n' << endl;

  delete[] inodeBitmap;

  unsigned char *dataBitmap =
      new unsigned char[(superBlock.data_bitmap_len * UFS_BLOCK_SIZE)];
  fileSystem.readDataBitmap(&superBlock, dataBitmap);
  cout << "Data bitmap" << endl;

  for (size_t idx = 0;
       idx < (size_t)(superBlock.num_data / 8); idx++)
  {
    cout << static_cast<unsigned int>(dataBitmap[idx]) << " ";
  }
  cout << endl;

  delete[] dataBitmap;
  return 0;
}
