obj-m += hello-world.o

# CC := gcc-12
#the following is just an example
#ldflags-y := -T foo_sections.lds

# normal makefile
KERNEL_SRC ?= /lib/modules/$(shell uname -r)/build

all default: modules

install: modules_install

modules modules_install help clean:
	$(MAKE) -C $(KERNEL_SRC) M=$(shell pwd) $@