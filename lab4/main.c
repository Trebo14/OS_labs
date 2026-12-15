// Hey, Not Too Rough mode

#include <linux/module.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/workqueue.h>
#include <linux/slab.h>
#include <linux/delay.h>
#include <linux/printk.h>
#include "tsulab_proc.h"
#include "tsulab_work.h"

static int __init tsulab_init(void) {
    int init_rc = tsulab_proc_create();
    if (init_rc)
	      return init_rc;

    init_rc = tsulab_work_init();
    if (init_rc) {
        tsulab_proc_remove();
        return init_rc;
    }

    pr_info("Welcome to the Tomsk State University\n");

    return 0;
}

static void __exit tsulab_exit(void) {
    tsulab_proc_remove();
    tsulab_work_cleanup();
    pr_info("Tomsk State University forever!\n");
}

module_init(tsulab_init);
module_exit(tsulab_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Terebinov Nikita, 932420");
MODULE_DESCRIPTION("Linux workqueue tsulab module");
MODULE_VERSION("1.0");
