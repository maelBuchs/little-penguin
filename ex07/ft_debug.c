


#include <linux/debugfs.h>
#include <linux/fs.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h> 
#include <linux/jiffies.h>
#include <linux/mutex.h>
#include <linux/delay.h>

#define LOGIN "mbuchs"
#define LOGIN_SIZE 6

static ssize_t id_read(struct file *filp, char __user *ubuf, size_t count, loff_t *off);
static ssize_t id_write(struct file *filp, const char __user *ubuf, size_t count, loff_t *off);

static ssize_t jiffies_read(struct file *filp, char __user *ubuf, size_t count, loff_t *off);

static ssize_t foo_read(struct file *filp, char __user *ubuf, size_t count, loff_t *off);
static ssize_t foo_write(struct file *filp, const char __user *ubuf, size_t count, loff_t *off);

const struct file_operations id_fops = {
	.read = id_read,
	.write = id_write
};

const struct file_operations jiffies_fops = {
	.read = jiffies_read,
};

const struct file_operations foo_fops = {
	.read = foo_read,
	.write = foo_write
};

struct foo_context {
	char *buffer;
	size_t data_len;
	struct mutex lock;
} foo_context = {0};


struct dentry *dirDentry;

static int __init ft_debug_init(void)
{
	struct dentry *fileDentry;
	
	printk(KERN_INFO "Trying to create /sys/kernel/debug/fortytwo...\n");


	dirDentry = debugfs_create_dir("fortytwo", NULL);
	if (IS_ERR(dirDentry)) {
		pr_err("Fail !\nUnable to create : %ld\n", PTR_ERR(dirDentry));
		return PTR_ERR(dirDentry);
	}
	
	fileDentry = debugfs_create_file("id", 0666, dirDentry, 0, &id_fops);
	if (IS_ERR(fileDentry)) {
		pr_err("Fail !\nUnable to create 'id' file: %ld\n", PTR_ERR(fileDentry));
		debugfs_remove_recursive(dirDentry);
		return PTR_ERR(fileDentry);
	}

	fileDentry = debugfs_create_file("jiffies", 0444, dirDentry, 0, &jiffies_fops);
	if (IS_ERR(fileDentry)) {
		pr_err("Fail !\nUnable to create 'jiffies' file: %ld\n", PTR_ERR(fileDentry));
		debugfs_remove_recursive(dirDentry);
		return PTR_ERR(fileDentry);
	}
	
	fileDentry = debugfs_create_file("foo", 0644, dirDentry, 0, &foo_fops);
	if (IS_ERR(fileDentry)) {
		pr_err("Fail !\nUnable to create 'foo' file: %ld\n", PTR_ERR(fileDentry));
		debugfs_remove_recursive(dirDentry);
		return PTR_ERR(fileDentry);
	}
	foo_context.buffer = kmalloc(PAGE_SIZE, GFP_KERNEL);
	if (!foo_context.buffer){
		debugfs_remove_recursive(dirDentry);
		return -ENOMEM;
	}
	
	mutex_init(&foo_context.lock);

	printk(KERN_INFO "Succes !\n");
	return 0;
}

static ssize_t id_read(struct file *filp, char __user *ubuf, size_t count, loff_t *off)
{
	char buffer[LOGIN_SIZE + 2] = {"mbuchs\n"} ;
	return simple_read_from_buffer(ubuf, count, off, buffer, strlen(buffer));
}

static ssize_t id_write(struct file *filp, const char __user *ubuf, size_t count, loff_t *off){
	char buffer[LOGIN_SIZE + 2];
		
	if(count != LOGIN_SIZE && count != LOGIN_SIZE + 1)
	{
		pr_err("invalid size\n");
		return -EINVAL;
	}
	if (copy_from_user(buffer, ubuf, count))
		return -EFAULT;
	if (count == 7 && buffer[LOGIN_SIZE] && buffer[LOGIN_SIZE] != '\n')
		return -EINVAL;
	buffer[LOGIN_SIZE] = 0;
	if (strcmp(LOGIN, buffer))
	{	
		pr_err("invalid content\n");
		return -EINVAL;
	}
	return count;
}


static ssize_t jiffies_read(struct file *filp, char __user *ubuf, size_t count, loff_t *off)
{
	pr_notice("Reading jiffies...");
	
	u64 jiffies = get_jiffies_64();

	char buffer[64];
	scnprintf(buffer, sizeof(buffer), "Current jiffies state: %lld\n", jiffies);
	return simple_read_from_buffer(ubuf, count, off, buffer, strlen(buffer));
}

static ssize_t foo_read(struct file *filp, char __user *ubuf, size_t count, loff_t *off)
{
	// Read stored data (foo_context.buffer)
	mutex_lock(&foo_context.lock);
	pr_notice("Reading foo...");
	ssize_t ret = simple_read_from_buffer(ubuf, count, off, foo_context.buffer, foo_context.data_len);
	mutex_unlock(&foo_context.lock);
	return ret;
}

static ssize_t foo_write(struct file *filp, const char __user *ubuf, size_t count, loff_t *off)
{
	// Write data to foo_context.buffer
	mutex_lock(&foo_context.lock);
	if (count > PAGE_SIZE || copy_from_user(foo_context.buffer, ubuf, count))
	{
		mutex_unlock(&foo_context.lock);
		return -EFAULT;
	}
	foo_context.data_len = count;
	mutex_unlock(&foo_context.lock);
	return count;
}

static void __exit ft_debug_exit(void)
{
	kfree(foo_context.buffer);
	mutex_destroy(&foo_context.lock);
	debugfs_remove_recursive(dirDentry);
	printk(KERN_INFO "Cleaning up module.\n");
}

module_init(ft_debug_init);
module_exit(ft_debug_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Ex07: debugfs");

