// SPDX-License-Identifier: GPL-2.0
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/uaccess.h>

MODULE_AUTHOR("Louis Solofrizzo <louis@ne02ptzero.me>");
MODULE_DESCRIPTION("Useless module");
MODULE_LICENSE("GPL");

static char str[PAGE_SIZE];
static DEFINE_MUTEX(str_lock);

static ssize_t myfd_read(struct file *fp, char __user *user, size_t size,
			 loff_t *offs)
{
	size_t len, i;
	ssize_t ret;
	char *tmp;

	/* Malloc like a boss */
	tmp = kmalloc(PAGE_SIZE, GFP_KERNEL);
	if (!tmp)
		return -ENOMEM;

	mutex_lock(&str_lock);
	len = strlen(str);
	for (i = 0; i < len; i++)
		tmp[i] = str[len - 1 - i];
	mutex_unlock(&str_lock);
	tmp[len] = '\n';

	ret = simple_read_from_buffer(user, size, offs, tmp, len + 1);
	kfree(tmp);
	return ret;
}

static ssize_t myfd_write(struct file *fp, const char __user *user,
			  size_t size, loff_t *offs)
{
	size_t len = size;

	if (size >= PAGE_SIZE)
		return -EINVAL;

	mutex_lock(&str_lock);
	if (copy_from_user(str, user, size)) {
		str[0] = '\0';
		mutex_unlock(&str_lock);
		return -EFAULT;
	}
	if (len && str[len - 1] == '\n')
		len--;
	str[len] = '\0';
	mutex_unlock(&str_lock);
	return size;
}

static const struct file_operations myfd_fops = {
	.owner = THIS_MODULE,
	.read = myfd_read,
	.write = myfd_write,
};

static struct miscdevice myfd_device = {
	.minor = MISC_DYNAMIC_MINOR,
	.name = "reverse",
	.fops = &myfd_fops,
};

static int __init myfd_init(void)
{
	return misc_register(&myfd_device);
}

static void __exit myfd_cleanup(void)
{
	misc_deregister(&myfd_device);
}

module_init(myfd_init);
module_exit(myfd_cleanup);
