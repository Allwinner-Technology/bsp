/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
#ifndef _DI_FOPS_H_
#define _DI_FOPS_H_

#include <linux/fs.h>

long di_ioctl(struct file *file, unsigned int cmd, unsigned long arg);
int di_open(struct inode *inode, struct file *file);
int di_release(struct inode *inode, struct file *file);
int di_mmap(struct file *file, struct vm_area_struct *vma);

#endif /* #ifndef _DI_FOPS_H_ */