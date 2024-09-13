#include <linux/module.h>
#include <linux/init.h>

static int myint = 1;


// static DEFINE_SPINLOCK(my_spinlock);


static DEFINE_SPINLOCK(dsjfhksf_spin_lk);

static int __init helloworld_init(void) {
 pr_info("Hello world jxl1 nice initialization model is %d!\n",myint);
 return 0;
}

static void __exit helloworld_exit(void) {
 pr_info("Hello world exit\n");
}

module_init(helloworld_init);
module_exit(helloworld_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Jxl <john.madieu@gmail.com>");
MODULE_DESCRIPTION("jxl first module.");

module_param(myint, int, S_IRUGO);

// module_param(model,int,S_IRUGO|S_IWUGO);