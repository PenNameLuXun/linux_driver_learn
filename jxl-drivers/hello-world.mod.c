#include <linux/module.h>
#define INCLUDE_VERMAGIC
#include <linux/build-salt.h>
#include <linux/elfnote-lto.h>
#include <linux/vermagic.h>
#include <linux/compiler.h>

BUILD_SALT;
BUILD_LTO_INFO;

MODULE_INFO(vermagic, VERMAGIC_STRING);
MODULE_INFO(name, KBUILD_MODNAME);

__visible struct module __this_module
__section(".gnu.linkonce.this_module") = {
	.name = KBUILD_MODNAME,
	.init = init_module,
#ifdef CONFIG_MODULE_UNLOAD
	.exit = cleanup_module,
#endif
	.arch = MODULE_ARCH_INIT,
};

#ifdef CONFIG_RETPOLINE
MODULE_INFO(retpoline, "Y");
#endif

static const struct modversion_info ____versions[]
__used __section("__versions") = {
	{ 0x5fa7ad45, "module_layout" },
	{ 0xc4802f5c, "param_ops_int" },
	{ 0x33275f85, "platform_driver_unregister" },
	{ 0xd0da656b, "__stack_chk_fail" },
	{ 0xe8352cd0, "__platform_driver_register" },
	{ 0x6091b333, "unregister_chrdev_region" },
	{ 0xb1f85151, "class_destroy" },
	{ 0xb446fa0c, "cdev_del" },
	{ 0x5c54470c, "device_destroy" },
	{ 0xc9c57aa1, "device_create" },
	{ 0x12fb6098, "cdev_add" },
	{ 0x925543da, "cdev_init" },
	{ 0x2397fb70, "__class_create" },
	{ 0xe3ec2f2b, "alloc_chrdev_region" },
	{ 0x92540fbf, "finish_wait" },
	{ 0x8ddd8aad, "schedule_timeout" },
	{ 0x8c26d495, "prepare_to_wait_event" },
	{ 0xfe487975, "init_wait_entry" },
	{ 0xc5b6f236, "queue_work_on" },
	{ 0x2d3385d3, "system_wq" },
	{ 0x13c49cc2, "_copy_from_user" },
	{ 0x6b10bee1, "_copy_to_user" },
	{ 0x88db9f48, "__check_object_size" },
	{ 0x754d539c, "strlen" },
	{ 0x3eeb2322, "__wake_up" },
	{ 0xf9a482f9, "msleep" },
	{ 0x7a2af7b4, "cpu_number" },
	{ 0xc5a46bc3, "devm_ioremap" },
	{ 0x4c3c3b4b, "__devm_request_region" },
	{ 0x77358855, "iomem_resource" },
	{ 0xf3db4233, "_dev_err" },
	{ 0x6812a6a1, "platform_get_resource" },
	{ 0x474ca600, "devm_kmalloc" },
	{ 0x21b9e00e, "_dev_info" },
	{ 0x5b8239ca, "__x86_return_thunk" },
	{ 0x92997ed8, "_printk" },
	{ 0xbdfb6dbb, "__fentry__" },
};

MODULE_INFO(depends, "");

MODULE_ALIAS("of:N*T*Cmicrochip-jxl,mcp23s08-jxl");
MODULE_ALIAS("of:N*T*Cmicrochip-jxl,mcp23s08-jxlC*");
MODULE_ALIAS("of:N*T*Cmicrochip-jxl,mcp23s17-jxl");
MODULE_ALIAS("of:N*T*Cmicrochip-jxl,mcp23s17-jxlC*");
MODULE_ALIAS("of:N*T*Cmicrochip-jxl,mcp23s18-jxl");
MODULE_ALIAS("of:N*T*Cmicrochip-jxl,mcp23s18-jxlC*");

MODULE_INFO(srcversion, "82E98117A51A891ACE994CB");
