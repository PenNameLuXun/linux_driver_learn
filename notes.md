

# 命令

清理linux构建目录:

`make clean`:保留.config文件，其他生成物都删除掉

`make distclean`: 这是全清理，包括.config文件



查看模块的元信息，如作者，介绍等：
```bash
objdump -d -j .modinfo /lib/modules/5.15.153.1-microsoft-standard-WSL2+/kernel/net/ipv4/ipip.ko
```
`*.ko`文件就是一个驱动文件。可能的输出：
```
/lib/modules/5.15.153.1-microsoft-standard-WSL2+/kernel/net/ipv4/ipip.ko:     file format elf64-x86-64


Disassembly of section .modinfo:

0000000000000000 <__UNIQUE_ID_alias635>:
   0:   61 6c 69 61 73 3d 6e 65 74 64 65 76 2d 74 75 6e     alias=netdev-tun
  10:   6c 30 00                                            l0.

0000000000000013 <__UNIQUE_ID_alias634>:
  13:   61 6c 69 61 73 3d 72 74 6e 6c 2d 6c 69 6e 6b 2d     alias=rtnl-link-
  23:   69 70 69 70 00                                      ipip.

0000000000000028 <__UNIQUE_ID_license633>:
  28:   6c 69 63 65 6e 73 65 3d 47 50 4c 00                 license=GPL.

0000000000000034 <__UNIQUE_ID_log_ecn_error632>:
  34:   70 61 72 6d 3d 6c 6f 67 5f 65 63 6e 5f 65 72 72     parm=log_ecn_err
  44:   6f 72 3a 4c 6f 67 20 70 61 63 6b 65 74 73 20 72     or:Log packets r
  54:   65 63 65 69 76 65 64 20 77 69 74 68 20 63 6f 72     eceived with cor
  64:   72 75 70 74 65 64 20 45 43 4e 00                    rupted ECN.

000000000000006f <__UNIQUE_ID_log_ecn_errortype631>:
  6f:   70 61 72 6d 74 79 70 65 3d 6c 6f 67 5f 65 63 6e     parmtype=log_ecn
  7f:   5f 65 72 72 6f 72 3a 62 6f 6f 6c 00                 _error:bool.

000000000000008b <__UNIQUE_ID_srcversion102>:
  8b:   73 72 63 76 65 72 73 69 6f 6e 3d 41 41 36 37 38     srcversion=AA678
  9b:   37 44 42 30 38 38 42 30 41 34 37 35 33 42 33 43     7DB088B0A4753B3C
  ab:   34 44 00                                            4D.

00000000000000ae <__UNIQUE_ID_depends101>:
  ae:   64 65 70 65 6e 64 73 3d 74 75 6e 6e 65 6c 34 00     depends=tunnel4.

00000000000000be <__UNIQUE_ID_retpoline100>:
  be:   72 65 74 70 6f 6c 69 6e 65 3d 59 00                 retpoline=Y.

00000000000000ca <__UNIQUE_ID_intree99>:
  ca:   69 6e 74 72 65 65 3d 59 00                          intree=Y.

00000000000000d3 <__UNIQUE_ID_name98>:
  d3:   6e 61 6d 65 3d 69 70 69 70 00                       name=ipip.

00000000000000dd <__UNIQUE_ID_vermagic97>:
  dd:   76 65 72 6d 61 67 69 63 3d 35 2e 31 35 2e 31 35     vermagic=5.15.15
  ed:   33 2e 31 2d 6d 69 63 72 6f 73 6f 66 74 2d 73 74     3.1-microsoft-st
  fd:   61 6e 64 61 72 64 2d 57 53 4c 32 2b 20 53 4d 50     andard-WSL2+ SMP
 10d:   20 6d 6f 64 5f 75 6e 6c 6f 61 64 20 6d 6f 64 76      mod_unload modv
 11d:   65 72 73 69 6f 6e 73 20 00                          ersions .
```



# kbuild

基于三个文件：
`Kconfig`: 主要用于在kernel树中(这意味着模块需要在源代码目录中)得代码构建。
`Kbuild`:用于构建,如果构建存在就用它，否则Makefile
`Makefile`:用于构建,如果Kbuild存在，那么先用Kbuild，否则用它。



# linux kernel core helpers
## 资源冲突
使用`spinlock`和`mutex`来处理资源冲突的问题，硬件一般只要一个，因此内核处理时必须考虑到多个cpu核心同时竞争资源的问题。一般使用这两种方法来实现。

### spinlock
用的较多，调用其相关api来实现，需要传入一个spinlock对象，这些spin_lock上锁，spin_unlock解锁；成对出现

**spin_lock源码**
```c
//in include/linux/spinlock.h
static __always_inline void spin_lock(spinlock_t *lock)
{
	raw_spin_lock(&lock->rlock);
}
...
#define raw_spin_lock(lock)	_raw_spin_lock(lock)

//in include/linux/spinlock_api_up.h
#define _raw_spin_lock(lock)			__LOCK(lock)
...
#define __LOCK(lock) \
  do { preempt_disable(); ___LOCK(lock); } while (0)
...
#define ___LOCK(lock) \
  do { __acquire(lock); (void)(lock); } while (0)
...



#define __LOCK_IRQ(lock) \
  do { local_irq_disable(); __LOCK(lock); } while (0)

#define __LOCK_IRQSAVE(lock, flags) \
  do { local_irq_save(flags); __LOCK(lock); } while (0)

```
从源码看，实际上最后调用到了`__acquire(lock)`函数，并且调用前使用`preempt_disable()`禁止了cpu调度，保证cpu一直在while循环等待锁被释放。(这相当于锁住了cpu)

如果使用 `spin_lock_irq`(而不是spin_lock)那么最后会调用到`local_irq_disable`函数，这将禁止中断，中断禁止了，那么基于中断的调度也被禁用(但注意主动调度schedule()没被禁止，因此任然要调用一下preempt_disable())，这保证了cpu不会跳转到特定的中断程序，为何要禁止中断呢？因为如果cpu获取到一个锁后，如果发生中断，中断程序又去获取同一个自旋锁，那么将会产生死锁。


### mutex
mutex和spinlock最大不同就是：**1.当没获取到锁(资源正在被别人使用)时，cpu可以将当前进程任务置于睡眠状态**，然后它去干别的事儿(执行其他进程或任务)；**2.这将最大化的利用cpu资源，保证cpu一直都在干活儿，没空转(白白耗电)；** 但缺点是**3.需要进行任务进程上下文切换**。

mutex锁原理

基于`wait_event`函数来实现锁任务，`wake_up`实现解锁,都需要传入同一个`wait_queue_head_t`的结构体变量。

通过一个`wait_queue`来保存当前被锁住(睡眠了的)的任务(保存到了传入的`wait_queue_head_t`链表变量中);`wait_queue`还需要传入一个条件，让满足条件的情况下可以直接返回(意味着资源满足)，而且在wake_up时也需要再确认该条件是满足的。

```c
// in include/linux/wait.h
#define wait_event(wq_head, condition)						\
do {										\
	might_sleep();								\
	if (condition)								\
		break;								\
	__wait_event(wq_head, condition);					\
} while (0)
...
#define __wait_event(wq_head, condition)					\
	(void)___wait_event(wq_head, condition, TASK_UNINTERRUPTIBLE, 0, 0,	\
			    schedule())

...
#define ___wait_event(wq_head, condition, state, exclusive, ret, cmd)		\
({										\
	__label__ __out;							\
	struct wait_queue_entry __wq_entry;					\
	long __ret = ret;	/* explicit shadow */				\
										\
	init_wait_entry(&__wq_entry, exclusive ? WQ_FLAG_EXCLUSIVE : 0);	\
	for (;;) {								\
		long __int = prepare_to_wait_event(&wq_head, &__wq_entry, state);\
										\
		if (condition)							\
			break;							\
										\
		if (___wait_is_interruptible(state) && __int) {			\
			__ret = __int;						\
			goto __out;						\
		}								\
										\
		cmd;								\
	}									\
	finish_wait(&wq_head, &__wq_entry);					\
__out:	__ret;									\
})

```
可以看到最后实际上是调用了`___wait_event`宏,使用了一个for循环，并在循环中判断了条件，如果满足就直接返回，否则就会执行`cmd`而这个cmd是一个宏参数，实际上就是`schedule()`函数，这将触发cpu调用运行其他任务;当其他任务执行时，就会去让condition变为true，并且会调用wake_up函数来将wq_head中的睡眠的任务(也就是这里的for循环任务)状态更新到可执行，从而回到执行队列中(被调度执行)，这时for循环中的条件会被再次判断，从而跳出循环，实现了功能。


### spinlock 还是 mutex？

1. 确定资源竞争时间很短的情况用spinlock  (空转消耗 比 上下文切换 代价更少)
2. 中断上下文情况只能用spinlock     (执行中断程序时cpu应该赶紧执行完中断代码，而不是切换到其他任务去执行进程代码，倒反天罡了属于是，进程代码能有我中断代码优先级高？)
3. 耗时长的竞争情况(必须是进程上下文哈)考虑使用mutex    (空转消耗 比 上下文切换 代价更大了)
4. I/O的时间很长，一般就使用mutex，原理同第3条


## 关于时间管理

### clock source

### clock event

### clock tick device

### 关系与区别
1. Clock Source（时钟源）提供准确的时间基准，**用于计算和测量时间，它本身不触发中断**。
1. Clock Event（时钟事件）设备**用于设置何时触发定时中断**，比如每隔一段时间或在特定时刻发出中断信号。它直接用于控制定时任务的发生。
1. Clock Tick 设备（时钟 tick 设备）是时钟事件设备的一种，它专门用于产生周期性定时事件，通常与 CPU 绑定，用来保持 CPU 运行的时间片、进程调度等功能。

## kernel延时处理机制

阐述如何实现异步执行某件事

一些耗时的场景，需要分成两部分来实现，前部分可能是读取数据，准备数据，后半部分就是执行；后半部分的执行就需要延后，这样提高效率。比如中断程序执行时需要快速执行完成，不可能去处理耗费时间的操作(这将导致其他用户程序无法响应，体验感很差)；同理也试用与其他场景，比如网络读取数据后的处理等。

不同的延后处理，有不同的效果，需要关注的就是这些延后执行是在什么上下文中执行的，比如使用软中断机制时，就会在软中断上下文中执行，它会禁止调度，这个时候如果这样延后处理耗时，那么用户程序不响应的时间就比较长，肯定就体验差，且不能使用mutex锁(只能使用spinlock)；workqueues是工作在进程上下文中的，因此可以睡眠(可以使用mutex),允许调度其他任务执行，因此很灵活。


### softirq
软中断

### tasklet
tasklet是基于softirq实现的，用于完成一些中断过程中的耗时下部分实现。但它已经被标记为淘汰，将在后续kernel中被删除，不要再使用它。原因是tasklet实例不能同时在多个cpu上跑(同一件事不能让cpu一起来计算完成),而且基于softirq有额外开销。

### workqueues
工作队列 使用的最多的，最简单的延迟执行机制，运行在可抢占的上下文中，它是基于内核线程实现的

### thread interrupt
kernel框架针对中断将其分为两部分：`上部分`和`下部分`，前者应该以极快速度完成，未完成的事情交给`下部分`来完成，这种实现可以自行在驱动中注册中断时利用一些延时处理机制来完成，如`workqueues`，也可以利用`thread interrupt`来完成，利用后者完成的话只需要在注册中断时提供一个`后部分`回调函数即可。





### DTS理解
1. 树结构 = 总线拓扑
1. 节点位置 = 设备类型
1. compatible = 驱动选择


local-wsl-kernel -> /home/groot/projects/WSL2-Linux-Kernel


### 驱动和设备的匹配


内如如何知道有哪些设备呢？一些可动态识别的总线设备是可以动态自动识别的，比如usb，但嵌入式开发中soc中的设备一般都不能自动获取到，需要告知内核硬件的布局和情况，因此要么通过代码(模块代码)通知内核或者是
`acpi`方式(x86)或者是设备树dts声明(arm rsic)；这些不能动态识别的设备就叫做platform_device，对应的驱动也是platform_dirver.

`platform_driver`类的原型
```c
struct platform_driver {
	int (*probe)(struct platform_device *);

	/*
	 * Traditionally the remove callback returned an int which however is
	 * ignored by the driver core. This led to wrong expectations by driver
	 * authors who thought returning an error code was a valid error
	 * handling strategy. To convert to a callback returning void, new
	 * drivers should implement .remove_new() until the conversion it done
	 * that eventually makes .remove() return void.
	 */
	int (*remove)(struct platform_device *);
	void (*remove_new)(struct platform_device *);

	void (*shutdown)(struct platform_device *);
	int (*suspend)(struct platform_device *, pm_message_t state);
	int (*resume)(struct platform_device *);
	struct device_driver driver;
	const struct platform_device_id *id_table;
	bool prevent_deferred_probe;
};

struct device_driver {
	const char		*name;
	struct bus_type		*bus;

	struct module		*owner;
	const char		*mod_name;	/* used for built-in modules */

	bool suppress_bind_attrs;	/* disables bind/unbind via sysfs */
	enum probe_type probe_type;

	const struct of_device_id	*of_match_table;
	const struct acpi_device_id	*acpi_match_table;

	int (*probe) (struct device *dev);
	void (*sync_state)(struct device *dev);
	int (*remove) (struct device *dev);
	void (*shutdown) (struct device *dev);
	int (*suspend) (struct device *dev, pm_message_t state);
	int (*resume) (struct device *dev);
	const struct attribute_group **groups;
	const struct attribute_group **dev_groups;

	const struct dev_pm_ops *pm;
	void (*coredump) (struct device *dev);

	struct driver_private *p;
};

```

`platform_device` 设备类的原型
```c
struct platform_device {
	const char	*name;
	int		id;
	bool		id_auto;
	struct device	dev;
	u64		platform_dma_mask;
	struct device_dma_parameters dma_parms;
	u32		num_resources;
	struct resource	*resource;

	const struct platform_device_id	*id_entry;
	/*
	 * Driver name to force a match.  Do not set directly, because core
	 * frees it.  Use driver_set_override() to set or clear it.
	 */
	const char *driver_override;

	/* MFD cell pointer */
	struct mfd_cell *mfd_cell;

	/* arch specific additions */
	struct pdev_archdata	archdata;
};
```





#### 1.设备树dts
设备树声明设备时通过dts那样的标记性树结构来描述，当一个节点A处于一个节点B下，且节点B的compitabel数据是`simple-bus`时，那么这个节点A就是一个platform_device，kernel解析dts时会自动把这种设备当成platform_device，并为它创建实例，然后挂载到对应的platform bus中(实际上就是一个数组保存这个实例，这个数组是叫做platform bus 设备数组)，然后查询“platform bus”中挂载的驱动，进行匹配。

设备树的匹配方式是通过 platform_driver.driver.of_match_table 表和设备节点中的compitabel属性值来完成的，前者是驱动声明的支持的设备匹配名字，后者直接表达了设备的匹配名，如果发现相等，那么就可以调用probe函数进行进一步探测和为设备实际分配资源了。

驱动也需要被注册到kernel中去(有api可以调用)，或者告知kernel驱动支持的设备，才能进行匹配：
如果需要让kernel可以在没加载驱动时检测到了设备树上的platform_device设备，那么驱动代码也需要导出支持的设备给kernel提前知道，通过 MODULE_DEVICE_TABLE 即可（注意这次第一个参数是of）
```c
static const struct of_device_id mxs_mmc_dt_ids[] = {
 {
 .compatible = "fsl,imx23-mmc",
 .data = (void *) IMX23_SSP,
 },{
 .compatible = "fsl,imx28-mmc",
 .data = (void *) IMX28_SSP,
 }, {
 /* sentinel */
 }
};
MODULE_DEVICE_TABLE(of, mxs_mmc_dt_ids);
```

#### 2.代码声明
代码声明设备的情况就需要通过kernel提供的api来注册到kernel中去，这种方式需要用户自行实例化platform_device对象，然后注册到kernel中，但不用去手动匹配，和dts声明一样，注册后kernel会自动去对应的所属总线数组中查找对应的驱动来匹配。

代码声明的匹配是通过 platform_driver.id_table表和设备的platform_device.id_entry以及platform_device.name来实现的，也就是说如果通过代码的话需要填写好这些值，方便进行匹配

同样如果需要让kernel可以在没加载驱动时检测到了代码声明的设备，那么驱动代码也需要导出支持的设备给kernel提前知道，通过MODULE_DEVICE_TABLE即可，注意这次第一个参数是platform（其实第一个参数就是告知表的成员类型？）
```c
static const struct platform_device_id mxs_ssp_ids[] = {
 {
 .name = "imx23-mmc",
 .driver_data = IMX23_SSP,
 }, {
 .name = "imx28-mmc",
 .driver_data = IMX28_SSP,
 }, {
 /* sentinel */
 }
};
MODULE_DEVICE_TABLE(platform, mxs_ssp_ids);
```

> 这种方式几乎已经不用了，只是以前老的方式，为了兼容还存在着，你不应该用这种方式来声明设备.


#### 3.acpi
和dts差不多，因为x86对硬件有统一的标准，通过acpi主板程序可以自动枚举出设备给kernel，所以不用编写dts文件。

匹配时通过 platform_driver.driver.acpi_match_table来实现的，驱动编写好这个就行。