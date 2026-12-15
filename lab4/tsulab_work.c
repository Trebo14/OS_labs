#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/workqueue.h>
#include <linux/delay.h>
#include <linux/slab.h>
#include <linux/list.h>
#include <linux/random.h>
#include <linux/errno.h>
#include "tsulab_work.h"

static struct workqueue_struct *tsulab_queue;

static ui max_active = 2;
static ui work_count = 5;

struct lab_work {
    struct work_struct work;
    ui id;
    ui stages;
    ui completed;
};

static void lab_work_handler(struct work_struct *work_ptr) {
    struct lab_work *item;
    ui i;
    item = container_of(work_ptr, struct lab_work, work);
    pr_info("Work %u started, stages: %u.\n", item->id, item->stages);

    for (i = 0; i < item->stages; ++i) {
	      pr_info("Work %u is on stage %u/%u.\n", item->id, i + 1, item->stages);
	      msleep(1000);
        item->completed++;
    }
    pr_info("Work %u completed.\n", item->id);
    kfree(item);
}

int tsulab_work_init(void) {
    ui i;
    tsulab_queue = alloc_workqueue("tsulab_queue", WQ_UNBOUND, max_active);
    if (!tsulab_queue)
	      return -ENOMEM;
    pr_info("Workqueue has been successfully created.\n");

    for (i = 0; i < work_count; ++i) {
	      struct lab_work *item;
	      item = kmalloc(sizeof(*item), GFP_KERNEL);
	      if (!item) {
	          pr_err("Failed to create work.\n");
	          tsulab_work_cleanup();
	          return -ENOMEM;
	      }
	      item->id = i + 1;
	      item->stages = 2 + (get_random_u32() % 4);
	      item->completed = 0;
	      INIT_WORK(&item->work, lab_work_handler);
  	    if (!queue_work(tsulab_queue, &item->work)) {
    	      pr_err("Failed to queue work %u!\n", item->id);
    	      kfree(item);
    	      tsulab_work_cleanup();
    	      return -EIO;
	      }
    }
    return 0;
}

void tsulab_work_cleanup(void) {
    if (tsulab_queue) {
	      flush_workqueue(tsulab_queue);
	      pr_info("All queued works have completed.\n");
	      destroy_workqueue(tsulab_queue);
	      tsulab_queue = NULL;
    }
}
