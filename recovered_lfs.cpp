  if (name.length() > 27)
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