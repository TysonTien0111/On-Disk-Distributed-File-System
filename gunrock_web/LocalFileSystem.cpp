#include <assert.h>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

#include "LocalFileSystem.h"
#include "ufs.h"

using namespace std;

void saveNewInode(LocalFileSystem *fs, int inodeNumber, inode_t *inode);
int allocateInode(LocalFileSystem *fs);
int allocateDataBlock(LocalFileSystem *fs);

LocalFileSystem::LocalFileSystem(Disk *disk) { this->disk = disk; }

void LocalFileSystem::readSuperBlock(super_t *super)
{
  char buffer[UFS_BLOCK_SIZE];
  disk->readBlock(0, buffer);
  memcpy(super, buffer, sizeof(super_t));
}

void LocalFileSystem::readInodeBitmap(super_t *super,
                                      unsigned char *inodeBitmap)
{
  for (size_t idx = 0; idx < (size_t)super->inode_bitmap_len; idx++)
  {
    disk->readBlock((super->inode_bitmap_addr + idx),
                    (inodeBitmap + (idx * UFS_BLOCK_SIZE)));
  }
}

void LocalFileSystem::writeInodeBitmap(super_t *super,
                                       unsigned char *inodeBitmap)
{
  for (size_t idx = 0; idx < (size_t)super->inode_bitmap_len; idx++)
  {
    disk->writeBlock((super->inode_bitmap_addr + idx),
                     (inodeBitmap + (idx * UFS_BLOCK_SIZE)));
  }
}

void LocalFileSystem::readDataBitmap(super_t *super, unsigned char *dataBitmap)
{
  for (size_t idx = 0; idx < (size_t)super->data_bitmap_len; idx++)
  {
    disk->readBlock((super->data_bitmap_addr + idx),
                    (dataBitmap + (idx * UFS_BLOCK_SIZE)));
  }
}

void LocalFileSystem::writeDataBitmap(super_t *super, unsigned char *dataBitmap)
{
  for (size_t idx = 0; idx < (size_t)super->data_bitmap_len; idx++)
  {
    disk->writeBlock((super->data_bitmap_addr + idx),
                     (dataBitmap + (idx * UFS_BLOCK_SIZE)));
  }
}

void LocalFileSystem::readInodeRegion(super_t *super, inode_t *inodes)
{
  for (size_t idx = 0; idx < (size_t)(super->inode_region_len); idx++)
  {
    disk->readBlock((super->inode_region_addr + idx),
                    ((char *)inodes + (idx * UFS_BLOCK_SIZE)));
  }
}

void LocalFileSystem::writeInodeRegion(super_t *super, inode_t *inodes)
{
  for (size_t idx = 0; idx < (size_t)super->inode_region_len; idx++)
  {
    disk->writeBlock((super->inode_region_addr + idx),
                     ((char *)inodes + (idx * UFS_BLOCK_SIZE)));
  }
}

int LocalFileSystem::lookup(int parentInodeNumber, string name)
{
  if (name.length() > 28 || name.length() == 0 || name.find('/') != std::string::npos)
  {
    return -EINVALIDNAME;
  }

  inode_t parentInode;
  int statReturnCode = stat(parentInodeNumber, &parentInode);

  if (statReturnCode == -EINVALIDINODE || parentInode.type != UFS_DIRECTORY)
  {
    return -EINVALIDINODE;
  }

  int size = parentInode.size;
  char *buffer = new char[size];

  read(parentInodeNumber, buffer, size);

  dir_ent_t *entries = (dir_ent_t *)buffer;
  int numOfEntries = size / sizeof(dir_ent_t);

  for (size_t idx = 0; idx < (size_t)numOfEntries; idx++)
  {
    if (entries[idx].name == name)
    {
      int result = entries[idx].inum;
      delete[] buffer;
      return result;
    }
  }

  delete[] buffer;
  return -ENOTFOUND;
}

int LocalFileSystem::stat(int inodeNumber, inode_t *inode)
{
  super_t superBlock;
  readSuperBlock(&superBlock);

  if ((inodeNumber >= superBlock.num_inodes) || (inodeNumber < 0))
  {
    return -EINVALIDINODE;
  }

  unsigned char *inodeBitmap = new unsigned char[superBlock.inode_bitmap_len * UFS_BLOCK_SIZE];
  readInodeBitmap(&superBlock, inodeBitmap);
  int byte = inodeNumber / 8;
  int bit = inodeNumber % 8;
  if ((inodeBitmap[byte] & (1 << bit)) == 0) {
    delete[] inodeBitmap;
    return -EINVALIDINODE;
  }
  delete[] inodeBitmap;

  inode_t *inodesArray = new inode_t[superBlock.num_inodes];
  readInodeRegion(&superBlock, inodesArray);

  *inode = inodesArray[inodeNumber];

  delete[] inodesArray;

  return 0;
}

int LocalFileSystem::read(int inodeNumber, void *buffer, int size)
{
  if (size < 0)
  {
    return -EINVALIDSIZE;
  }

  inode_t fileInode;
  int statOutputCode = stat(inodeNumber, &fileInode);

  if (statOutputCode == -EINVALIDINODE)
  {
    return statOutputCode;
  }

  int bytesToRead = std::min(size, fileInode.size);
  int numOfBlocks = bytesToRead / UFS_BLOCK_SIZE;

  if ((bytesToRead % UFS_BLOCK_SIZE) != 0)
  {
    numOfBlocks++;
  }

  for (size_t idx = 0; idx < (size_t)numOfBlocks; idx++)
  {
    char blockData[UFS_BLOCK_SIZE];

    disk->readBlock(fileInode.direct[idx], blockData);

    if ((idx == (size_t)(numOfBlocks - 1)) &&
        ((bytesToRead % UFS_BLOCK_SIZE) != 0))
    {
      memcpy((static_cast<char *>(buffer) + (idx * UFS_BLOCK_SIZE)), blockData,
             (bytesToRead % UFS_BLOCK_SIZE));
    }
    else
    {
      memcpy((static_cast<char *>(buffer) + (idx * UFS_BLOCK_SIZE)), blockData,
             UFS_BLOCK_SIZE);
    }
  }

  return bytesToRead;
}

int LocalFileSystem::create(int parentInodeNumber, int type, string name)
{
  if (name.length() > 28 || name.length() == 0 || name.find('/') != std::string::npos)
  {
    return -EINVALIDNAME;
  }

  int lookupInode = lookup(parentInodeNumber, name);

  if (lookupInode >= 0)
  {
    inode_t fileInode;
    int statReturnCode = stat(lookupInode, &fileInode);

    if (statReturnCode != -EINVALIDINODE)
    {
      if (fileInode.type == type)
      {
        return lookupInode;
      }
      else
      {
        return -EINVALIDTYPE;
      }
    }
  }
  else if (lookupInode == -EINVALIDINODE)
  {
    return -EINVALIDINODE;
  }

  int newInodeNum = allocateInode(this);
  if (newInodeNum == -ENOTENOUGHSPACE)
  {
    return -ENOTENOUGHSPACE;
  }

  inode_t newInode;
  newInode.size = 0;
  newInode.type = type;
  saveNewInode(this, newInodeNum, &newInode);

  if (type == UFS_DIRECTORY) {
    dir_ent_t initEntries[2];
    strncpy(initEntries[0].name, ".", DIR_ENT_NAME_SIZE);
    initEntries[0].inum = newInodeNum;
    strncpy(initEntries[1].name, "..", DIR_ENT_NAME_SIZE);
    initEntries[1].inum = parentInodeNumber;
    int dirWriteRet = write(newInodeNum, initEntries, 2 * sizeof(dir_ent_t));
    if (dirWriteRet != 2 * sizeof(dir_ent_t)) {
      super_t superBlock;
      readSuperBlock(&superBlock);
      unsigned char *inodeBitmap = new unsigned char[superBlock.inode_bitmap_len * UFS_BLOCK_SIZE];
      readInodeBitmap(&superBlock, inodeBitmap);
      int byte = newInodeNum / 8;
      int bit = newInodeNum % 8;
      inodeBitmap[byte] &= ~(1 << bit);
      writeInodeBitmap(&superBlock, inodeBitmap);
      delete[] inodeBitmap;
      return -ENOTENOUGHSPACE;
    }
  }

  inode_t parentInode;
  stat(parentInodeNumber, &parentInode);

  char *buffer = new char[parentInode.size + sizeof(dir_ent_t)];
  read(parentInodeNumber, buffer, parentInode.size);

  dir_ent_t newEntry;
  newEntry.inum = newInodeNum;
  strncpy(newEntry.name, name.c_str(), DIR_ENT_NAME_SIZE);
  memcpy((buffer + parentInode.size), &newEntry, sizeof(dir_ent_t));

  int writeRet = write(parentInodeNumber, buffer, (parentInode.size + sizeof(dir_ent_t)));
  delete[] buffer;
  
  if (writeRet != (int)(parentInode.size + sizeof(dir_ent_t))) {
    super_t superBlock;
    readSuperBlock(&superBlock);
    
    if (type == UFS_DIRECTORY) {
      unsigned char *dataBitmap = new unsigned char[superBlock.data_bitmap_len * UFS_BLOCK_SIZE];
      readDataBitmap(&superBlock, dataBitmap);
      inode_t newInodeObj;
      stat(newInodeNum, &newInodeObj);
      if (newInodeObj.size > 0) {
        int relativePos = newInodeObj.direct[0] - superBlock.data_region_addr;
        int byteData = relativePos / 8;
        int bitData = relativePos % 8;
        dataBitmap[byteData] &= ~(1 << bitData);
        writeDataBitmap(&superBlock, dataBitmap);
      }
      delete[] dataBitmap;
    }
    
    unsigned char *inodeBitmap = new unsigned char[superBlock.inode_bitmap_len * UFS_BLOCK_SIZE];
    readInodeBitmap(&superBlock, inodeBitmap);
    int byte = newInodeNum / 8;
    int bit = newInodeNum % 8;
    inodeBitmap[byte] &= ~(1 << bit);
    writeInodeBitmap(&superBlock, inodeBitmap);
    delete[] inodeBitmap;
    return -ENOTENOUGHSPACE;
  }
  
  return newInodeNum;
}

int LocalFileSystem::write(int inodeNumber, const void *buffer, int size)
{
  if (size < 0)
  {
    return -EINVALIDSIZE;
  }

  inode_t fileInode;
  int statReturnCode = stat(inodeNumber, &fileInode);

  if (statReturnCode == -EINVALIDINODE)
  {
    return -EINVALIDINODE;
  }

  int currentBlocks = fileInode.size / UFS_BLOCK_SIZE;
  if ((fileInode.size % UFS_BLOCK_SIZE) != 0)
  {
    currentBlocks++;
  }

  int requiredAmountOfBlocks = size / UFS_BLOCK_SIZE;
  if ((size % UFS_BLOCK_SIZE) != 0)
  {
    requiredAmountOfBlocks++;
  }

  if (requiredAmountOfBlocks > DIRECT_PTRS)
  {
    requiredAmountOfBlocks = DIRECT_PTRS;
    size = DIRECT_PTRS * UFS_BLOCK_SIZE;
  }

  if (requiredAmountOfBlocks < currentBlocks)
  {
    super_t superBlock;
    readSuperBlock(&superBlock);
    unsigned char *dataBitmap = new unsigned char[superBlock.data_bitmap_len * UFS_BLOCK_SIZE];
    readDataBitmap(&superBlock, dataBitmap);
    
    for (int idx = requiredAmountOfBlocks; idx < currentBlocks; idx++)
    {
      int relativePosOfBlock = fileInode.direct[idx] - superBlock.data_region_addr;
      int byte = relativePosOfBlock / 8;
      int bit = relativePosOfBlock % 8;
      dataBitmap[byte] &= ~(1 << bit);
    }
    
    writeDataBitmap(&superBlock, dataBitmap);
    delete[] dataBitmap;
  }

  for (int idx = currentBlocks; idx < requiredAmountOfBlocks; idx++)
  {
    int newBlock = allocateDataBlock(this);

    if (newBlock == -ENOTENOUGHSPACE)
    {
      requiredAmountOfBlocks = idx;
      size = idx * UFS_BLOCK_SIZE;
      break;
    }

    fileInode.direct[idx] = newBlock;
  }

  for (int idx = 0; idx < requiredAmountOfBlocks; idx++)
  {
    char blockData[UFS_BLOCK_SIZE] = {0};

    if ((idx == (requiredAmountOfBlocks - 1)) &&
        ((size % UFS_BLOCK_SIZE) != 0))
    {
      memcpy(blockData, ((char *)buffer + (idx * UFS_BLOCK_SIZE)),
             (size % UFS_BLOCK_SIZE));
    }
    else
    {
      memcpy(blockData, ((char *)buffer + (idx * UFS_BLOCK_SIZE)),
             UFS_BLOCK_SIZE);
    }

    disk->writeBlock(fileInode.direct[idx], blockData);
  }

  fileInode.size = size;
  saveNewInode(this, inodeNumber, &fileInode);

  return size;
}

int LocalFileSystem::unlink(int parentInodeNumber, string name)
{
  int lookupReturnCode = lookup(parentInodeNumber, name);

  if (lookupReturnCode == -EINVALIDNAME)
  {
    return -EINVALIDNAME;
  }

  if (lookupReturnCode == -ENOTFOUND)
  {
    return 0;
  }

  inode_t fileInode;
  int statReturnCode = stat(lookupReturnCode, &fileInode);

  if (lookupReturnCode == -EINVALIDINODE)
  {
    return -EINVALIDINODE;
  }

  if (name == "." || name == "..")
  {
    return -EUNLINKNOTALLOWED;
  }

  if (statReturnCode == -EINVALIDINODE)
  {
    return 0;
  }

  if (fileInode.type == UFS_DIRECTORY && fileInode.size > (int)(2 * sizeof(dir_ent_t)))
  {
    return -EDIRNOTEMPTY;
  }

  int numOfBlocks = fileInode.size / UFS_BLOCK_SIZE;
  if ((fileInode.size % UFS_BLOCK_SIZE) != 0)
  {
    numOfBlocks++;
  }

  super_t superBlock;
  readSuperBlock(&superBlock);

  unsigned char *dataBitmap =
      new unsigned char[superBlock.data_bitmap_len * UFS_BLOCK_SIZE];
  readDataBitmap(&superBlock, dataBitmap);

  for (int idx = 0; idx < numOfBlocks; idx++)
  {
    int relativePosOfBlock =
        fileInode.direct[idx] - superBlock.data_region_addr;
    int byte = relativePosOfBlock / 8;
    int bit = relativePosOfBlock % 8;

    dataBitmap[byte] = dataBitmap[byte] & ~(1 << bit);
  }

  writeDataBitmap(&superBlock, dataBitmap);
  delete[] dataBitmap;

  int byte = lookupReturnCode / 8;
  int bit = lookupReturnCode % 8;

  unsigned char *inodeBitmap =
      new unsigned char[superBlock.inode_bitmap_len * UFS_BLOCK_SIZE];
  readInodeBitmap(&superBlock, inodeBitmap);

  inodeBitmap[byte] = inodeBitmap[byte] & ~(1 << bit);
  writeInodeBitmap(&superBlock, inodeBitmap);
  delete[] inodeBitmap;

  inode_t parentInode;
  stat(parentInodeNumber, &parentInode);

  char *buffer = new char[parentInode.size];
  read(parentInodeNumber, buffer, parentInode.size);

  dir_ent_t *entries = (dir_ent_t *)buffer;
  int numOfEntries = parentInode.size / sizeof(dir_ent_t);

  for (size_t idx = 0; idx < (size_t)numOfEntries; idx++)
  {
    if (entries[idx].name == name)
    {
      entries[idx] = entries[numOfEntries - 1];
      write(parentInodeNumber, buffer, parentInode.size - sizeof(dir_ent_t));
      break;
    }
  }

  delete[] buffer;
  return 0;
}

void saveNewInode(LocalFileSystem *fs, int inodeNumber, inode_t *inode)
{
  super_t superBlock;
  fs->readSuperBlock(&superBlock);

  inode_t *inodesArray = new inode_t[superBlock.num_inodes];
  fs->readInodeRegion(&superBlock, inodesArray);

  inodesArray[inodeNumber] = *inode;
  fs->writeInodeRegion(&superBlock, inodesArray);

  delete[] inodesArray;
}

int allocateInode(LocalFileSystem *fs)
{
  super_t superBlock;
  fs->readSuperBlock(&superBlock);

  unsigned char *inodeBitmap =
      new unsigned char[(superBlock.inode_bitmap_len * UFS_BLOCK_SIZE)];
  fs->readInodeBitmap(&superBlock, inodeBitmap);

  for (int byte = 0; byte < (superBlock.inode_bitmap_len * UFS_BLOCK_SIZE);
       byte++)
  {
    for (int bit = 0; bit < 8; bit++)
    {
      if ((inodeBitmap[byte] & (1 << bit)) == 0)
      {
        if (((byte * 8) + bit) >= superBlock.num_inodes)
        {
          delete[] inodeBitmap;
          return -ENOTENOUGHSPACE;
        }
        inodeBitmap[byte] = inodeBitmap[byte] | (1 << bit);
        fs->writeInodeBitmap(&superBlock, inodeBitmap);
        delete[] inodeBitmap;
        return ((byte * 8) + bit);
      }
    }
  }

  delete[] inodeBitmap;
  return -ENOTENOUGHSPACE;
}

int allocateDataBlock(LocalFileSystem *fs)
{
  super_t superBlock;
  fs->readSuperBlock(&superBlock);

  unsigned char *dataBitmap =
      new unsigned char[(superBlock.data_bitmap_len * UFS_BLOCK_SIZE)];
  fs->readDataBitmap(&superBlock, dataBitmap);

  for (int byte = 0; byte < (superBlock.data_bitmap_len * UFS_BLOCK_SIZE);
       byte++)
  {
    for (int bit = 0; bit < 8; bit++)
    {
      if ((dataBitmap[byte] & (1 << bit)) == 0)
      {
        if (((byte * 8) + bit) >= superBlock.num_data)
        {
          delete[] dataBitmap;
          return -ENOTENOUGHSPACE;
        }
        dataBitmap[byte] = dataBitmap[byte] | (1 << bit);
        fs->writeDataBitmap(&superBlock, dataBitmap);
        delete[] dataBitmap;
        return (((byte * 8) + bit) + superBlock.data_region_addr);
      }
    }
  }

  delete[] dataBitmap;
  return -ENOTENOUGHSPACE;
}
