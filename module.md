# linux module
module是一个抽象的概念，也就是一个模块，对linux中的module来说就是一个子模块，类似vscode的插件一样，可以扩展内核的功能；
linux driver驱动肯定就是存在于某个模块中的，因此写linux驱动就需要了解linux kernel的`插件`模块怎么写。

## 内置module和可加载的外部module
1. 内置module： 源码存在于linux kernel源码的整个树形结构中，随kernel整个一起编译，并链接到一起的模块(存在同一个最终文件中)
2. 可加载的外部module： 单独存在的，不随kernel文件一起存在的外部module。

### 树内构建
树内构建可以构建出`内置模块`或者`可加载的外部模块`，通过makefile和kbuild配置构建行为，即可生成对应的模块。

### 树外构建
模块也可以再kernel源码树以外构建，通过`M`环境变量声明模块代码位置，然后`make -C`指明kernel源码目录(或者符号目录)即可,示例如下:

```makefile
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
```
构建后将会生成一个`.ko`文件，这个文件就是一个模块。

## 模块加载和卸载
`内置模块`都是自动运行时就被自动加载起来了，`可加载模块`可以放置到文件系统中，在被需要的时候才加载，这样可以节省kernel的文件大小；因此`可加载模块`才能被动态的加载和卸载

**加载**
```bash
# 不会执行依赖模块间检查这些
sudo insmod /path/<name>.ko

#更智能，自动加载该模块依赖的模块，也加载
sudo modeprobe <name>
```

**卸载**
```bash
sudo rmmod <name>

#自动卸载不再使用的依赖模块(通过计数)
sudo modeprobe -r <name>
```

> `insmod`或`rmmod`是更底层的加载卸载命令





### 其他命令
**1.查看模块元信息**
`objdump -d -j .modinfo`:
```log
groot@Groot:~/projects/playground/linux_driver_book_learn/jxl-drivers$ objdump -d -j .modinfo hello-world.ko 

hello-world.ko:     file format elf64-x86-64


Disassembly of section .modinfo:

0000000000000000 <__UNIQUE_ID_myint207>:
   0:   70 61 72 6d 3d 6d 79 69 6e 74 3a 74 68 69 73 20     parm=myint:this 
  10:   69 73 20 6a 75 73 74 20 6f 6e 65 20 74 65 73 74     is just one test
  20:   20 70 61 72 61 6d 2e 00                              param..

0000000000000028 <__UNIQUE_ID_myinttype206>:
  28:   70 61 72 6d 74 79 70 65 3d 6d 79 69 6e 74 3a 69     parmtype=myint:i
  38:   6e 74 00                                            nt.

000000000000003b <__UNIQUE_ID_phone205>:
  3b:   70 68 6f 6e 65 3d 31 38 30 31 31 34 34 32 39 38     phone=1801144298
  4b:   31 00                                               1.

000000000000004d <__UNIQUE_ID_description204>:
  4d:   64 65 73 63 72 69 70 74 69 6f 6e 3d 6a 78 6c 20     description=jxl 
  5d:   66 69 72 73 74 20 6d 6f 64 75 6c 65 2e 00           first module..

000000000000006b <__UNIQUE_ID_author203>:
  6b:   61 75 74 68 6f 72 3d 6c 75 78 75 6e 20 3c 70 65     author=luxun <pe
  7b:   6e 6e 61 6d 65 6c 75 78 75 6e 40 67 6d 61 69 6c     nnameluxun@gmail
  8b:   2e 63 6f 6d 3e 00                                   .com>.

0000000000000091 <__UNIQUE_ID_license202>:
  91:   6c 69 63 65 6e 73 65 3d 47 50 4c 00                 license=GPL.

000000000000009d <__UNIQUE_ID_srcversion101>:
  9d:   73 72 63 76 65 72 73 69 6f 6e 3d 43 44 42 38 45     srcversion=CDB8E
  ad:   45 43 43 31 41 34 37 31 41 32 31 33 45 37 32 43     ECC1A471A213E72C
  bd:   35 42 00                                            5B.

00000000000000c0 <__UNIQUE_ID_depends100>:
  c0:   64 65 70 65 6e 64 73 3d 00                          depends=.

00000000000000c9 <__UNIQUE_ID_retpoline99>:
  c9:   72 65 74 70 6f 6c 69 6e 65 3d 59 00                 retpoline=Y.

00000000000000d5 <__UNIQUE_ID_name98>:
  d5:   6e 61 6d 65 3d 68 65 6c 6c 6f 5f 77 6f 72 6c 64     name=hello_world
        ...

00000000000000e6 <__UNIQUE_ID_vermagic97>:
  e6:   76 65 72 6d 61 67 69 63 3d 35 2e 31 35 2e 31 36     vermagic=5.15.16
  f6:   37 2e 34 2d 6d 69 63 72 6f 73 6f 66 74 2d 73 74     7.4-microsoft-st
 106:   61 6e 64 61 72 64 2d 57 53 4c 32 2d 6a 78 6c 2b     andard-WSL2-jxl+
 116:   20 53 4d 50 20 6d 6f 64 5f 75 6e 6c 6f 61 64 20      SMP mod_unload 
 126:   6d 6f 64 76 65 72 73 69 6f 6e 73 20 00              modversions .
```

**2.查看模块依赖关系**
构建了整个kernel之后，会有一个`modules.dep`和一个`modules.dep.bin`文件生成(构建过程中自动使用`depmod`生成的)，前者是文本格式，后者是二进制格式，这些文件中保存了依赖关系。`modeprobe`就是依赖这个文件来实现的依赖查找。
`modules.dep`

```log
kernel/drivers/block/nbd.ko:
kernel/drivers/net/bonding/bonding.ko:
kernel/drivers/net/dummy.ko:
kernel/drivers/net/vrf.ko:
kernel/drivers/usb/serial/usbserial.ko:
kernel/drivers/usb/serial/ch341.ko: kernel/drivers/usb/serial/usbserial.ko
kernel/drivers/usb/serial/cp210x.ko: kernel/drivers/usb/serial/usbserial.ko
kernel/drivers/usb/serial/ftdi_sio.ko: kernel/drivers/usb/serial/usbserial.ko
kernel/net/netfilter/xt_CT.ko:
kernel/net/netfilter/xt_bpf.ko:
kernel/net/netfilter/xt_u32.ko:
kernel/net/ipv4/ipip.ko: kernel/net/ipv4/tunnel4.ko
kernel/net/ipv4/tunnel4.ko:
kernel/net/ipv6/sit.ko: kernel/net/ipv4/tunnel4.ko
```

> 这两个文件在`/lib/modules/<kernel_version>/`中可以找到

**3.自动加载模块**
自动加载模块依赖都是根据设备的信息自动加载驱动(模块)，因此需要模块描述了哪些设备是属于我这个模块来驱动的(模块驱动代码中声明好)，这个文件实际上在构建过程中也会生成，也就是`modules.alias`和`modules.alias.bin`

`modules.alias`:
```log
alias usb:v0403pFF1Cd*dc*dsc*dp*ic*isc*ip*in* ftdi_sio
alias usb:v0403pFF18d*dc*dsc*dp*ic*isc*ip*in* ftdi_sio
alias usb:v0403pDAFFd*dc*dsc*dp*ic*isc*ip*in* ftdi_sio
alias usb:v0403pDAFEd*dc*dsc*dp*ic*isc*ip*in* ftdi_sio
alias usb:v0403pDAFDd*dc*dsc*dp*ic*isc*ip*in* ftdi_sio
alias usb:v0403pDAFCd*dc*dsc*dp*ic*isc*ip*in* ftdi_sio
[...]
```

> 这两个文件也在`/lib/modules/<kernel_version>/`中可以找到.



**当前已经加载的模块**
这里肯定就是指的`可加载模块`;通过`lsmod`即可查看:
```bash
groot@Groot:~/projects/playground/linux_driver_book_learn/jxl-drivers$ lsmod
Module                  Size  Used by
hello_world            16384  0
groot@Groot:~/projects/playground/linux_driver_book_learn/jxl-drivers$ 
```