// SPDX-License-Identifier: GPL-2.0
/*
 * mymounts.c - Ex09: /proc/mymounts
 *
 * Lists every mount point visible from the reading process, one per line:
 *	<name> <mount point>
 */

#include <linux/fs.h>
#include <linux/fs_struct.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/path.h>
#include <linux/proc_fs.h>
#include <linux/sched.h>
#include <linux/seq_file.h>

/* Private kernel header (fs/mount.h), see -I$(srctree)/fs in the Makefile */
#include "mount.h"

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Ex09: list mount points in /proc/mymounts");

/*
 * Depth-first walk of the mount tree below @root (same logic as the
 * kernel's own next_mnt(), which is not exported).
 */
static struct mount *next_mount(struct mount *p, struct mount *root)
{
	struct list_head *next = p->mnt_mounts.next;

	if (next == &p->mnt_mounts) {
		while (1) {
			if (p == root)
				return NULL;
			next = p->mnt_child.next;
			if (next != &p->mnt_parent->mnt_mounts)
				break;
			p = p->mnt_parent;
		}
	}
	return list_entry(next, struct mount, mnt_child);
}

static int mymounts_show(struct seq_file *m, void *v)
{
	struct path root;
	struct mount *top;
	struct mount *mnt;

	get_fs_root(current->fs, &root);
	top = real_mount(root.mnt);

	for (mnt = top; mnt; mnt = next_mount(mnt, top)) {
		struct path mnt_path = {
			.mnt = &mnt->mnt,
			.dentry = mnt->mnt.mnt_root,
		};

		seq_escape(m, mnt->mnt_devname ? mnt->mnt_devname : "none",
			   " \t\n\\");
		seq_putc(m, ' ');
		seq_path(m, &mnt_path, " \t\n\\");
		seq_putc(m, '\n');
	}

	path_put(&root);
	return 0;
}

static int __init mymounts_init(void)
{
	if (!proc_create_single("mymounts", 0444, NULL, mymounts_show))
		return -ENOMEM;
	pr_info("/proc/mymounts created\n");
	return 0;
}

static void __exit mymounts_exit(void)
{
	remove_proc_entry("mymounts", NULL);
	pr_info("/proc/mymounts removed\n");
}

module_init(mymounts_init);
module_exit(mymounts_exit);
