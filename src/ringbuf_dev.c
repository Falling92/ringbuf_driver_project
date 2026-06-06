#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include <linux/mutex.h>
#include <linux/wait.h>
#include <linux/sched.h>

#define DEVICE_NAME "ringbuf_dev"
#define CLASS_NAME  "ringbuf_class"
#define BUF_SIZE 4096

static dev_t dev_num;
static struct cdev ringbuf_cdev;
static struct class *ringbuf_class;
static struct device *ringbuf_device;

static char ring_buffer[BUF_SIZE];
static int head = 0;
static int tail = 0;
static int count = 0;

static DEFINE_MUTEX(ringbuf_mutex);
static DECLARE_WAIT_QUEUE_HEAD(read_queue);

static int ringbuf_open(struct inode *inode, struct file *file)
{
    printk(KERN_INFO "ringbuf_dev: device opened\n");
    return 0;
}

static int ringbuf_release(struct inode *inode, struct file *file)
{
    printk(KERN_INFO "ringbuf_dev: device closed\n");
    return 0;
}

static ssize_t ringbuf_write(struct file *file, const char __user *buf, size_t len, loff_t *offset)
{
    size_t i;
    char kbuf[256];
    size_t write_len;
    size_t written = 0;

    write_len = len > sizeof(kbuf) ? sizeof(kbuf) : len;

    if (copy_from_user(kbuf, buf, write_len)) {
        return -EFAULT;
    }

    mutex_lock(&ringbuf_mutex);

    for (i = 0; i < write_len; i++) {
        if (count == BUF_SIZE) {
            break;
        }

        ring_buffer[tail] = kbuf[i];
        tail = (tail + 1) % BUF_SIZE;
        count++;
        written++;
    }

    mutex_unlock(&ringbuf_mutex);

    wake_up_interruptible(&read_queue);

    printk(KERN_INFO "ringbuf_dev: written %zu bytes\n", written);

    return written;
}

static ssize_t ringbuf_read(struct file *file, char __user *buf, size_t len, loff_t *offset)
{
    size_t i;
    char kbuf[256];
    size_t read_len;
    size_t read_count = 0;

    if (wait_event_interruptible(read_queue, count > 0)) {
        return -ERESTARTSYS;
    }

    mutex_lock(&ringbuf_mutex);

    read_len = len > sizeof(kbuf) ? sizeof(kbuf) : len;

    for (i = 0; i < read_len; i++) {
        if (count == 0) {
            break;
        }

        kbuf[i] = ring_buffer[head];
        head = (head + 1) % BUF_SIZE;
        count--;
        read_count++;
    }

    mutex_unlock(&ringbuf_mutex);

    if (copy_to_user(buf, kbuf, read_count)) {
        return -EFAULT;
    }

    printk(KERN_INFO "ringbuf_dev: read %zu bytes\n", read_count);

    return read_count;
}

static struct file_operations ringbuf_fops = {
    .owner = THIS_MODULE,
    .open = ringbuf_open,
    .release = ringbuf_release,
    .read = ringbuf_read,
    .write = ringbuf_write,
};

static int __init ringbuf_init(void)
{
    int ret;

    ret = alloc_chrdev_region(&dev_num, 0, 1, DEVICE_NAME);
    if (ret < 0) {
        printk(KERN_ERR "ringbuf_dev: failed to allocate device number\n");
        return ret;
    }

    cdev_init(&ringbuf_cdev, &ringbuf_fops);
    ringbuf_cdev.owner = THIS_MODULE;

    ret = cdev_add(&ringbuf_cdev, dev_num, 1);
    if (ret < 0) {
        unregister_chrdev_region(dev_num, 1);
        printk(KERN_ERR "ringbuf_dev: failed to add cdev\n");
        return ret;
    }

    ringbuf_class = class_create(CLASS_NAME);
    if (IS_ERR(ringbuf_class)) {
        cdev_del(&ringbuf_cdev);
        unregister_chrdev_region(dev_num, 1);
        printk(KERN_ERR "ringbuf_dev: failed to create class\n");
        return PTR_ERR(ringbuf_class);
    }

    ringbuf_device = device_create(ringbuf_class, NULL, dev_num, NULL, DEVICE_NAME);
    if (IS_ERR(ringbuf_device)) {
        class_destroy(ringbuf_class);
        cdev_del(&ringbuf_cdev);
        unregister_chrdev_region(dev_num, 1);
        printk(KERN_ERR "ringbuf_dev: failed to create device\n");
        return PTR_ERR(ringbuf_device);
    }

    head = 0;
    tail = 0;
    count = 0;

    printk(KERN_INFO "ringbuf_dev: module loaded successfully\n");
    printk(KERN_INFO "ringbuf_dev: major=%d minor=%d\n", MAJOR(dev_num), MINOR(dev_num));

    return 0;
}

static void __exit ringbuf_exit(void)
{
    device_destroy(ringbuf_class, dev_num);
    class_destroy(ringbuf_class);
    cdev_del(&ringbuf_cdev);
    unregister_chrdev_region(dev_num, 1);

    printk(KERN_INFO "ringbuf_dev: module unloaded successfully\n");
}

module_init(ringbuf_init);
module_exit(ringbuf_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("yulujie");
MODULE_DESCRIPTION("Linux character device driver with ring buffer");