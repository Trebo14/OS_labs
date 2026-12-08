/*
echo -e "\nСборка модуля..."
make

echo -e "\nЗагрузка модуля в ядро..."
sudo insmod tsulab.ko

echo -e "\nПроверка вывода dmesg при загрузке"
sudo dmesg | tail -n 2

echo -e "\nЧтение файла /proc/tsulab..."
cat /proc/tsulab

echo -e "\nВыгрузка модуля из ядра..."
sudo rmmod tsulab

echo -e "\nПроверка вывода dmesg при выгрузке"
sudo dmesg | tail -n 2

echo -e "\nОчистка файлов сборки..."
make clean
*/

#include <linux/module.h>
#include <linux/init.h>
#include <linux/printk.h>
#include "tsulab_proc.h"

static int __init tsulab_init(void) {
    int init_rc = tsulab_proc_create();
    if (init_rc)
	return init_rc;
    pr_info("Welcome to the Tomsk State University\n");
    return 0;
}

static void __exit tsulab_exit(void) {
    tsulab_proc_remove();
    pr_info("Tomsk State University forever!\n");
}

module_init(tsulab_init);
module_exit(tsulab_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Terebinov Nikita, 932420");
MODULE_DESCRIPTION("Safe TSU Lab module for /proc");
MODULE_VERSION("1.0");
