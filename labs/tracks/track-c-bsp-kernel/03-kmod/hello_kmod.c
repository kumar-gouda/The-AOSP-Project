/**
 * @file hello_kmod.c
 * @brief Phase 10: Out-of-tree Linux Kernel Module with miscdevice interface.
 */

#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/slab.h>
#include <linux/spinlock.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("AOSP Mastery Student");
MODULE_DESCRIPTION("Sample AOSP Kernel Module with Misc Device");
MODULE_VERSION("1.1");

static DEFINE_SPINLOCK(kmod_lock);
static int read_count = 0;

struct kmod_session {
    char message[64];
    size_t len;
};

static int kmod_open(struct inode *inode, struct file *file) {
    struct kmod_session *session;
    unsigned long flags;
    int count_snapshot;
    int len;

    session = kmalloc(sizeof(*session), GFP_KERNEL);
    if (!session)
        return -ENOMEM;

    spin_lock_irqsave(&kmod_lock, flags);
    count_snapshot = ++read_count;
    spin_unlock_irqrestore(&kmod_lock, flags);

    len = snprintf(session->message, sizeof(session->message),
                   "AOSP kmod alive! Read count: %d\n", count_snapshot);

    /* Guard against snprintf truncation returning >= sizeof(message). */
    session->len = (len > 0) ? min_t(size_t, (size_t)len, sizeof(session->message) - 1) : 0;
    file->private_data = session;
    return 0;
}

static ssize_t kmod_read(struct file *file, char __user *buf, size_t count, loff_t *ppos) {
    struct kmod_session *session = file->private_data;

    if (!session)
        return -EINVAL;

    return simple_read_from_buffer(buf, count, ppos, session->message, session->len);
}

static int kmod_release(struct inode *inode, struct file *file) {
    kfree(file->private_data);
    file->private_data = NULL;
    return 0;
}

static const struct file_operations kmod_fops = {
    .owner   = THIS_MODULE,
    .open    = kmod_open,
    .read    = kmod_read,
    .release = kmod_release,
};

static struct miscdevice kmod_device = {
    .minor = MISC_DYNAMIC_MINOR,
    .name  = "hello_kmod",
    .fops  = &kmod_fops,
    .mode  = 0444,
};

static int __init hello_kmod_init(void) {
    int ret = misc_register(&kmod_device);
    if (ret) {
        pr_err("hello_kmod: Failed to register misc device: %d\n", ret);
        return ret;
    }
    pr_info("hello_kmod: Registered /dev/hello_kmod (minor: %d)\n", kmod_device.minor);
    return 0;
}

static void __exit hello_kmod_exit(void) {
    misc_deregister(&kmod_device);
    pr_info("hello_kmod: Deregistered /dev/hello_kmod. Goodbye!\n");
}

module_init(hello_kmod_init);
module_exit(hello_kmod_exit);
