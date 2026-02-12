// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/miscdevice.h>
#include <linux/fs.h>
#include <linux/slab.h>

MODULE_AUTHOR("Louis Solofrizzo <louis@ne02ptzero.me>");
MODULE_DESCRIPTION("Useless module");
MODULE_LICENSE("GPL");

static ssize_t myfd_read(struct file *fp, char __user *user, size_t size, loff_t *offs);
static ssize_t myfd_write(struct file *fp, const char __user *user, size_t size, loff_t *offs);

static const struct file_operations myfd_fops = {
	.owner = THIS_MODULE,
	.read = &myfd_read,
	.write = &myfd_write
};

static struct miscdevice myfd_device = {
	.minor = MISC_DYNAMIC_MINOR,
	.name = "reverse",
	.fops = &myfd_fops
};

char str[PAGE_SIZE] = {0};

static int __init myfd_init(void)
{
	return misc_register(&myfd_device);
}

static void __exit myfd_cleanup(void)
{
	misc_deregister(&myfd_device);
}

ssize_t myfd_read(struct file *fp, char __user *user, size_t size, loff_t *offs)
{
	size_t t, i;
	int retvalue;
	char *tmp;
	/*
	 * Malloc like a boss
	 */
	tmp = kmalloc(sizeof(char) * PAGE_SIZE, GFP_KERNEL);
	if (!tmp)
		return -ENOMEM;
	t = strlen(str);
	for (i = 0; i < t; i++)
		tmp[i] = str[t - 1 - i];
	tmp[i] = '\n';
	tmp[i+1] = '\0';

	retvalue = simple_read_from_buffer(user, size, offs, tmp, i + 1);
	kfree(tmp);
	return retvalue;
}

ssize_t myfd_write(struct file *fp, const char __user *user, size_t size, loff_t *offs)
{
	if (size > PAGE_SIZE || copy_from_user(str, user, size))
	{
		return -EFAULT;
	}
	str[size - 1] = 0;
	return size;
}

module_init(myfd_init);
module_exit(myfd_cleanup);
