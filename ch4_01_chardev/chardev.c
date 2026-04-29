#include <linux/module.h>
#include <linux/fs.h>	   /* alloc_chrdev_region, file_operations */
#include <linux/cdev.h>	   /* struct cdev, cdev_init, cdev_add */
#include <linux/uaccess.h> /* copy_to_user, copy_from_user */

#define DEVICE_NAME "chardev"
#define BUF_SIZE 256

static dev_t dev_num; // major 12bit. minor 20bit.
static struct cdev my_cdev;

static char kbuf[BUF_SIZE];
static int kbuf_len; // current valid data length in kbuf

// design ...
static int chardev_open(struct inode *inode, struct file *filp)
{
	pr_info("%s: opened\n", DEVICE_NAME);
	return 0;
}

static int chardev_release(struct inode *inode, struct file *filp)
{
	pr_info("%s: closed\n", DEVICE_NAME);
	return 0;
}

// count -> user input data byte
static ssize_t chardev_read(struct file *filp, char __user *buf, size_t count, loff_t *ppos)
{
	int bytes_to_read;

	if (*ppos >= kbuf_len)
		return 0;

	bytes_to_read = min((int)count, kbuf_len - (int)*ppos);
	if (copy_to_user(buf, (kbuf + *ppos), bytes_to_read))
		return -EFAULT;

	*ppos += bytes_to_read;
	pr_info("%s: read %d bytes\n", DEVICE_NAME, bytes_to_read);
	return bytes_to_read;
}

static ssize_t chardev_write(struct file *filp, const char __user *buf, size_t count, loff_t *ppos)
{
	int bytes_to_write;
	bytes_to_write = min((int)count, BUF_SIZE - 1);

	if (copy_from_user(kbuf, buf, bytes_to_write))
		return -EFAULT;

	kbuf[bytes_to_write] = '\0';
	kbuf_len = bytes_to_write;
	*ppos += bytes_to_write;

	pr_info("%s: wrote %d bytes: \"%s\"\n", DEVICE_NAME, bytes_to_write, kbuf);
	return bytes_to_write;
}

static const struct file_operations chardev_fops = {
	.owner = THIS_MODULE,
	.open = chardev_open,
	.release = chardev_release,
	.read = chardev_read,
	.write = chardev_write,
};

static int __init chardev_init(void)
{
	int ret;

	// distribute major and minor number
	ret = alloc_chrdev_region(&dev_num, 0, 1, DEVICE_NAME);
	if (ret < 0)
	{
		pr_err("%s: alloc_chrdev_region failed: %d\n", DEVICE_NAME, ret);
		return ret;
	}
	pr_info("%s: registered with major=%d minor=%d\n", DEVICE_NAME, MAJOR(dev_num), MINOR(dev_num));

	// initial cdev to binding dev_num and file_operations
	cdev_init(&my_cdev, &chardev_fops);
	my_cdev.owner = THIS_MODULE;

	// register in kernel
	ret = cdev_add(&my_cdev, dev_num, 1);
	if (ret < 0)
	{
		pr_err("%s: cdev_add failed: %d\n", DEVICE_NAME, ret);
		unregister_chrdev_region(dev_num, 1);
		return ret;
	}

	pr_info("%s: driver loaded\n", DEVICE_NAME);
	return 0;
}

static void __exit chardev_exit(void)
{
	/* 順序跟 init 相反：先拔 cdev，再還 major number */
	cdev_del(&my_cdev);
	unregister_chrdev_region(dev_num, 1);
	pr_info("%s: driver unloaded\n", DEVICE_NAME);
}

module_init(chardev_init);
module_exit(chardev_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Learning LDD");
MODULE_DESCRIPTION("Chapter 4 - Character Device Driver");