// SPDX-License-Identifier: GPL-2.0
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/string.h>
#include <linux/uaccess.h>

#define LOGIN		"mbuchs"
#define LOGIN_SIZE	(sizeof(LOGIN) - 1)

static ssize_t ft_read(struct file *filp, char __user *ubuf, size_t count,
		       loff_t *off)
{
	return simple_read_from_buffer(ubuf, count, off, LOGIN "\n",
				       LOGIN_SIZE + 1);
}

static ssize_t ft_write(struct file *filp, const char __user *ubuf,
			size_t count, loff_t *off)
{
	char buffer[LOGIN_SIZE + 1];

	if (count != LOGIN_SIZE && count != LOGIN_SIZE + 1)
		return -EINVAL;
	if (copy_from_user(buffer, ubuf, count))
		return -EFAULT;
	if (count == LOGIN_SIZE + 1 && buffer[LOGIN_SIZE] != '\n')
		return -EINVAL;
	if (memcmp(buffer, LOGIN, LOGIN_SIZE))
		return -EINVAL;
	return count;
}

static const struct file_operations ft_fops = {
	.owner = THIS_MODULE,
	.read = ft_read,
	.write = ft_write,
};

static struct miscdevice ft_dev = {
	.minor = MISC_DYNAMIC_MINOR,
	.name = "fortytwo",
	.mode = 0666,
	.fops = &ft_fops,
};

static int __init ft_init(void)
{
	int ret;

	ret = misc_register(&ft_dev);
	if (ret)
		pr_err("misc device registration failed: %d\n", ret);
	else
		pr_info("/dev/fortytwo registered (minor %d)\n", ft_dev.minor);
	return ret;
}

static void __exit ft_exit(void)
{
	misc_deregister(&ft_dev);
	pr_info("Cleaning up module.\n");
}

module_init(ft_init);
module_exit(ft_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Ex05: misc character device /dev/fortytwo");
