obj-m += tsulab.o
tsulab-y := main.o tsulab_proc.o tsulab_work.o

KDIR := /lib/modules/$(shell uname -r)/build
PWD := $(CURDIR)

.PHONY: all clean

all:
        $(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
        $(MAKE) -C $(KDIR) M=$(PWD) clean
