#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/printk.h>
#include <linux/proc_fs.h>
#include <linux/fs.h>
#include <linux/timekeeping.h>
#include <linux/version.h>
#include <linux/errno.h>
#include "tsulab_proc.h"

#define PROC_NAME "tsulab"
#define MESSAGE_SIZE 64
#define BIRTH_TIMESTAMP 1167980690LL
#define SECONDS_PER_DAY 86400LL
typedef unsigned long long ull;

static struct proc_dir_entry *proc_file = NULL;

static ssize_t procfile_read(struct file *file __maybe_unused, char __user *buffer,
			     size_t buffer_length, loff_t *offset) {
    char message[MESSAGE_SIZE];
    int len;
    time64_t current_time;
    ull days_since_birth;

    current_time = ktime_get_real_seconds();
    if (current_time < (time64_t)BIRTH_TIMESTAMP)
	      return -EINVAL;
    days_since_birth = (current_time - (time64_t)BIRTH_TIMESTAMP) / (time64_t)SECONDS_PER_DAY;
    len = scnprintf(message, sizeof(message), "Days since my birth: %llu\n", days_since_birth);
    return simple_read_from_buffer(buffer, buffer_length, offset, message, len);
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static const struct proc_ops proc_file_ops = {
    .proc_read = procfile_read,
};
#else
static const struct file_operations proc_file_ops = {
    .owner = THIS_MODULE,
    .read = procfile_read,
};
#endif

int tsulab_proc_create(void) {
    proc_file = proc_create(PROC_NAME, 0444, NULL, &proc_file_ops);
    if (!proc_file)
	      return -ENOMEM;
    return 0;
}

void tsulab_proc_remove(void) {
    if (proc_file) {
        proc_remove(proc_file);
        proc_file = NULL;
    }
}
