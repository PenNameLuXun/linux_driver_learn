#include <linux/module.h>
#include <linux/init.h>
#include <linux/delay.h>  // msleep
#include <linux/sched.h>
#include <linux/time.h>
#include <linux/timer.h>
#include <linux/workqueue.h>

static int myint = 1;

#include <linux/io.h>
#include <linux/ioport.h>

struct mydev_priv {
    struct resource *res;
    void __iomem *base;
};
// static DEFINE_SPINLOCK(my_spinlock);


// static DEFINE_SPINLOCK(dsjfhksf_spin_lk);
static DECLARE_WAIT_QUEUE_HEAD(my_queue);

static int condition = 0;
static struct work_struct wrk;
static void work_handle(struct work_struct* work){
    pr_info("this is %s,2s later will set condition to 1. cpu is %d\n",__FUNCTION__,smp_processor_id());
    msleep(2000);
    condition = 1;
    wake_up_interruptible(&my_queue);//唤醒
}

//schedule_work_on会把wrk关联到某个cpu，其内部实现实际上是通过一个全局的work_queue对象(这个对象包含了多个内核线程，一般多少个核心就有多少个内核线程)来管理，
//这个全局的work_queue对象是system_wq，它通过使用它的内核线程来执行work_handle。本质上就是通过 queue_work_on(cpu, system_wq, work)及类似函数来实现的。
static void my_test_wait_queue(void){
    INIT_WORK(&wrk,work_handle);
    schedule_work_on(10,&wrk);//绑定wrk到cpu10上去执行
    pr_info("now will do wait. cpu is %d\n",smp_processor_id());

    //实现同步，等待work_handle执行完成
    int ret = wait_event_interruptible_timeout(my_queue,(condition==1),msecs_to_jiffies(3000));//卡住当前进程，直到condition变成1，或者3s结束，或者用户ctrl+c进行中断停止。
    if(ret>0){
        pr_info("ok,wait out reason is condition ==  1.(cpu is %d,left time is %d jiff)\n",smp_processor_id(),ret);
        
    }else if(ret == 0){
        //timeout时条件依然是false
        pr_info("ok,wait out reason is timeout,%d\n",ret);

    }else{
        pr_info("ok,wait out reason is interruptible,%d\n",ret);//被中断退出来的，比如用户ctrl+c了
        return;
    }
    
}




// base jiffies timer api
//require a #include <linux/timer.h>
static struct timer_list my_timer;
static void my_timer_handler(struct timer_list* timer){
    pr_info("my_timer_handler cpuis %d\n",smp_processor_id());
}

static void test_my_timer(void){
    timer_setup(&my_timer,my_timer_handler,0);
    int ret = mod_timer(&my_timer,jiffies+msecs_to_jiffies(2000));
    pr_info("test_my_timer ret:%d,cpuis %d\n",ret,smp_processor_id());
}

//del_timer_sync(&my_timer);后my_timer还是可以使用的，继续使用mod_timer即可
static void free_my_timer(void){

    int ret = del_timer_sync(&my_timer);
    pr_info("free_my_timer ret is %d,cpuis %d\n",ret,smp_processor_id());

}


//hrtimer(high resolution timer api)
//ktime_t是一个纳秒级得64位有符号类型s64，对应 timer 的jiffies
//require a #include <linux/hrtimer.h>
#define PERIODIC_MS_500
#include <linux/hrtimer.h>
static struct hrtimer my_hrtimer;
static enum hrtimer_restart hrtimer_handle(struct hrtimer* ins_hrtimer){
    pr_info("Hello from hrtimer_handle!,cpu is %d\n",smp_processor_id());
#ifdef PERIODIC_MS_500
    hrtimer_forward_now(ins_hrtimer, ms_to_ktime(500));
    return HRTIMER_RESTART;//触发kernel继续运行500ms一次
#else
    //return HRTIMER_NORESTART; //不再执行
#endif
}

static void test_my_hrtimer(void){
    pr_info("test_my_hrtimer,cpu is %d\n",smp_processor_id());
    hrtimer_init(&my_hrtimer,CLOCK_MONOTONIC,HRTIMER_MODE_REL);
    ktime_t init_time = ktime_set(1,1000);
    my_hrtimer.function = &hrtimer_handle;
    hrtimer_start(&my_hrtimer,init_time,HRTIMER_MODE_REL);

}
static void free_my_hrtimer(void){
    int ret = hrtimer_cancel(&my_hrtimer);
    if (ret)
        pr_info("Our timer is still in use...cpu is %d\n",smp_processor_id());
    pr_info("Uninstalling my_hrtimer, cpu is %d\n",smp_processor_id());
}


//softirqs api
//有10种softirq:
//tasklet是其中的一种


//workqueues





//创建一个字符设备玩一玩,假设发现了8个这样的设备
#include <linux/module.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/uaccess.h>

#define MY_DEV_COUNT       8
#define MY_DEV_NAME        "jxl_devs"
#define MY_DEV_CLASS_NAME  "jxl_class"

static struct class *jxl_class;
static struct cdev jxl_cdevs[MY_DEV_COUNT];
static dev_t jxl_dev_first_flag;

// 一个简单的设备数据缓冲区
static char device_buffer[MY_DEV_COUNT][128];

// 简单的读写接口
static ssize_t jxl_read(struct file *filp, char __user *buf, size_t count, loff_t *f_pos)
{
    int minor = iminor(file_inode(filp));
    size_t len = strlen(device_buffer[minor]);

    if (*f_pos >= len)
        return 0;
    if (count > len - *f_pos)
        count = len - *f_pos;

    if (copy_to_user(buf, device_buffer[minor] + *f_pos, count))
        return -EFAULT;

    *f_pos += count;
    return count;
}

static ssize_t jxl_write(struct file *filp, const char __user *buf, size_t count, loff_t *f_pos)
{
    int minor = iminor(file_inode(filp));

    if (count >= sizeof(device_buffer[minor]))
        count = sizeof(device_buffer[minor]) - 1;

    if (copy_from_user(device_buffer[minor], buf, count))
        return -EFAULT;

    device_buffer[minor][count] = '\0';
    *f_pos += count;
    return count;
}

static int jxl_open(struct inode *inode, struct file *filp)
{
    pr_info("jxl_devs%d opened\n", iminor(inode));
    return 0;
}

static int jxl_release(struct inode *inode, struct file *filp)
{
    pr_info("jxl_devs%d closed\n", iminor(inode));
    //container_of
    return 0;
}

static const struct file_operations jxl_fops = {
    .owner = THIS_MODULE,
    .read = jxl_read,
    .write = jxl_write,
    .open = jxl_open,
    .release = jxl_release,
};

static int create_my_first_c_dev_for_fun(void)
{
    int ret, i;

    // 1. 申请主从设备号
    ret = alloc_chrdev_region(&jxl_dev_first_flag, 0, MY_DEV_COUNT, MY_DEV_NAME);
    if (ret < 0) {
        pr_err("alloc_chrdev_region failed\n");
        return ret;
    }

    // 2. 创建类 (会在 /sys/class/ 生成 jxl_class 目录)
    jxl_class = class_create(THIS_MODULE, MY_DEV_CLASS_NAME);
    if (IS_ERR(jxl_class)) {
        unregister_chrdev_region(jxl_dev_first_flag, MY_DEV_COUNT);
        return PTR_ERR(jxl_class);
    }

    // 3. 创建多个字符设备
    for (i = 0; i < MY_DEV_COUNT; i++) {
        cdev_init(&jxl_cdevs[i], &jxl_fops);
        jxl_cdevs[i].owner = THIS_MODULE;
        ret = cdev_add(&jxl_cdevs[i], jxl_dev_first_flag + i, 1);
        if (ret) {
            pr_err("cdev_add failed for device %d\n", i);
            goto err_cdev;
        }

        // 创建设备节点 (会在 /dev/ 生成 jxl_devsX)
        device_create(jxl_class, NULL, jxl_dev_first_flag + i, NULL, MY_DEV_NAME "%d", i);
    }

    pr_info("jxl_devs module \n");
    return 0;

err_cdev:
    while (i--) {
        device_destroy(jxl_class, jxl_dev_first_flag + i);
        cdev_del(&jxl_cdevs[i]);
    }
    class_destroy(jxl_class);
    unregister_chrdev_region(jxl_dev_first_flag, MY_DEV_COUNT);
    return ret;
}

static void destroy_my_first_c_dev_for_fun(void)
{
    int i;
    for (i = 0; i < MY_DEV_COUNT; i++) {
        device_destroy(jxl_class, jxl_dev_first_flag + i);
        cdev_del(&jxl_cdevs[i]);
    }
    class_destroy(jxl_class);
    unregister_chrdev_region(jxl_dev_first_flag, MY_DEV_COUNT);
    pr_info("jxl_devs module unloaded\n");
}



//write one virtual devices driver for fun.
#include <linux/platform_device.h>
#define DRV_NAME "my_virtual_dev"
static int my_probe(struct platform_device *pdev)
{
    pr_info("%s: probe called! name=%s\n", DRV_NAME, dev_name(&pdev->dev));


    //my_probe中要做的事情就是：
    //1.再次检查设备是不是我这儿驱动感兴趣的(这里没实现了)
    //2.设备的物理资源需要从软件测初始化(这样才能被访问，如下对设备的物理内存地址资源的处理就是一个示例)


    //从设备树得声明中获取到物理资源
    struct mydev_priv *priv;
    u32 val;

    // 分配私有数据
    priv = devm_kzalloc(&pdev->dev, sizeof(*priv), GFP_KERNEL);
    if (!priv)
        return -ENOMEM;

    // 获取设备树里描述的资源 (寄存器区物理地址)
    // IORESOURCE_MEM表示这个设备的物理地址
    priv->res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
    if (!priv->res) {
        dev_err(&pdev->dev, "No MEM resource\n");
        return -ENODEV;
    }

    // 赶紧申请声明某物理内存区域，防止冲突(避免其他驱动也用到了，这相当于通知kernel这块物理内存是我的，别让之后的驱动再来用了，注意仅仅是一个声明不是真的申请)
    // 如果之前已经有驱动在使用这段物理内存了，那么就返回失败 
    if (!devm_request_mem_region(&pdev->dev, priv->res->start,
                                 resource_size(priv->res),
                                 dev_name(&pdev->dev))) {
        dev_err(&pdev->dev, "Memory region already in use\n");
        return -EBUSY;
    }

    // 建立内核虚拟地址映射
    // 要访问这块物理内存，对驱动代码来说的话，只能访问内核虚拟内存，因此需要将这块物理内存映射到虚拟地址空间，devm_ioremap正是做这个事儿的。
    // 得到priv->base就是虚拟内存地址了，可以直接访问了(writel等系列函数)。
    priv->base = devm_ioremap(&pdev->dev,
                              priv->res->start,
                              resource_size(priv->res));
    if (!priv->base) {
        dev_err(&pdev->dev, "Failed to ioremap\n");
        return -ENOMEM;
    }

    platform_set_drvdata(pdev, priv);

    // 模拟一次寄存器读写
    writel(0x12345678, priv->base + 0x04);
    val = readl(priv->base + 0x04);
    dev_info(&pdev->dev, "Register readback = 0x%x\n", val);
    return 0;
}

static int my_remove(struct platform_device *pdev)
{
    pr_info("%s: remove called! name=%s\n", DRV_NAME, dev_name(&pdev->dev));

    struct mydev_priv *priv = platform_get_drvdata(pdev);
    dev_info(&pdev->dev, "Removing driver, base=%p\n", priv->base);

    return 0;
}
enum mcp_type {
    MCP_TYPE_S08 = 0,
    MCP_TYPE_S17,
    MCP_TYPE_S18,
};


#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/of_device.h>

static const struct of_device_id mcp23s08_spi_of_match[] = {
 {
 .compatible = "microchip-jxl,mcp23s08-jxl",
 .data = (void *) MCP_TYPE_S08,
 },
 {
 .compatible = "microchip-jxl,mcp23s17-jxl",
 .data = (void *) MCP_TYPE_S17,
 },
 {
 .compatible = "microchip-jxl,mcp23s18-jxl",
 .data = (void *) MCP_TYPE_S18,
 },
 { },
};
struct platform_driver my_driver={
    .probe=my_probe,
    .remove=my_remove,
    //基类值赋值:
    .driver = {
        .name = DRV_NAME,
        .owner = THIS_MODULE,
        .of_match_table=mcp23s08_spi_of_match
    },
};
static void regster_my_virtual_dev_driver(void){
    
    platform_driver_register(&my_driver);
}
static void unregster_my_virtual_dev_driver(void){
    platform_driver_unregister(&my_driver);
}

static int __init helloworld_init(void) {
    pr_info("helloworld_init\n");
    msleep(1000);
    pr_info("Hello world jxl1 nice initialization model is %d! (CPU %d)\n",
            myint, smp_processor_id());

    my_test_wait_queue();
    //test_my_timer();
    //test_my_hrtimer();
    create_my_first_c_dev_for_fun();
    regster_my_virtual_dev_driver();
    return 0;
}

static void __exit helloworld_exit(void) {
    pr_info("Hello world exit\n");
    //free_my_timer();
    //free_my_hrtimer();
    destroy_my_first_c_dev_for_fun();
    unregster_my_virtual_dev_driver();
}
MODULE_DEVICE_TABLE(of,mcp23s08_spi_of_match);
module_init(helloworld_init);
module_exit(helloworld_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("luxun <pennameluxun@gmail.com>");
MODULE_DESCRIPTION("jxl first module.");
MODULE_INFO(phone,"18011442981");

module_param(myint, int, S_IRUGO|S_IWUSR);
MODULE_PARM_DESC(myint,"this is just one test param.");

// module_param(model,int,S_IRUGO|S_IWUGO);