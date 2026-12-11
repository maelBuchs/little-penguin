// SPDX-License-Identifier: GPL-2.0
/*
 * ft_debug.c - Ex07: debugfs interface in /sys/kernel/debug/fortytwo
 *
 *   id      (0666): same behavior as the misc device of ex05
 *   jiffies (0444): current value of the kernel jiffies counter
 *   foo     (0644): data stored by root (up to one page), readable by all
 */

#include <linux/debugfs.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/jiffies.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/uaccess.h>

#define LOGIN		"mbuchs"
#define LOGIN_SIZE	(sizeof(LOGIN) - 1)

static struct dentry *fortytwo_dir;

static DEFINE_MUTEX(foo_lock);
static char *foo_buffer;
static size_t foo_len;

static ssize_t id_read(struct file *filp, char __user *ubuf, size_t count,
		       loff_t *off)
{
	return simple_read_from_buffer(ubuf, count, off, LOGIN "\n",
				       LOGIN_SIZE + 1);
}

static ssize_t id_write(struct file *filp, const char __user *ubuf,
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

static ssize_t jiffies_read(struct file *filp, char __user *ubuf,
			    size_t count, loff_t *off)
{
	char buffer[32];
	int len;

	len = scnprintf(buffer, sizeof(buffer), "%llu\n", get_jiffies_64());
	return simple_read_from_buffer(ubuf, count, off, buffer, len);
}

static ssize_t foo_read(struct file *filp, char __user *ubuf, size_t count,
			loff_t *off)
{
	ssize_t ret;

	mutex_lock(&foo_lock);
	ret = simple_read_from_buffer(ubuf, count, off, foo_buffer, foo_len);
	mutex_unlock(&foo_lock);
	return ret;
}

static ssize_t foo_write(struct file *filp, const char __user *ubuf,
			 size_t count, loff_t *off)
{
	if (count > PAGE_SIZE)
		return -EINVAL;

	mutex_lock(&foo_lock);
	if (copy_from_user(foo_buffer, ubuf, count)) {
		foo_len = 0;
		mutex_unlock(&foo_lock);
		return -EFAULT;
	}
	foo_len = count;
	mutex_unlock(&foo_lock);
	return count;
}

static const struct file_operations id_fops = {
	.owner = THIS_MODULE,
	.read = id_read,
	.write = id_write,
};

static const struct file_operations jiffies_fops = {
	.owner = THIS_MODULE,
	.read = jiffies_read,
};

static const struct file_operations foo_fops = {
	.owner = THIS_MODULE,
	.read = foo_read,
	.write = foo_write,
};

static int __init ft_debug_init(void)
{
	struct dentry *file;
	int ret;

	/* Everything the handlers use must exist before the files do. */
	foo_buffer = kmalloc(PAGE_SIZE, GFP_KERNEL);
	if (!foo_buffer)
		return -ENOMEM;

	fortytwo_dir = debugfs_create_dir("fortytwo", NULL);
	if (IS_ERR(fortytwo_dir)) {
		ret = PTR_ERR(fortytwo_dir);
		pr_err("unable to create fortytwo directory: %d\n", ret);
		goto err_free;
	}

	file = debugfs_create_file("id", 0666, fortytwo_dir, NULL, &id_fops);
	if (IS_ERR(file)) {
		ret = PTR_ERR(file);
		pr_err("unable to create id file: %d\n", ret);
		goto err_remove;
	}

	file = debugfs_create_file("jiffies", 0444, fortytwo_dir, NULL,
				   &jiffies_fops);
	if (IS_ERR(file)) {
		ret = PTR_ERR(file);
		pr_err("unable to create jiffies file: %d\n", ret);
		goto err_remove;
	}

	file = debugfs_create_file("foo", 0644, fortytwo_dir, NULL, &foo_fops);
	if (IS_ERR(file)) {
		ret = PTR_ERR(file);
		pr_err("unable to create foo file: %d\n", ret);
		goto err_remove;
	}

	pr_info("/sys/kernel/debug/fortytwo created\n");
	return 0;

err_remove:
	debugfs_remove_recursive(fortytwo_dir);
err_free:
	kfree(foo_buffer);
	return ret;
}

static void __exit ft_debug_exit(void)
{
	/* Remove the files first: it waits for in-flight reads/writes. */
	debugfs_remove_recursive(fortytwo_dir);
	kfree(foo_buffer);
	pr_info("Cleaning up module.\n");
}

module_init(ft_debug_init);
module_exit(ft_debug_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Ex07: debugfs");
