// SPDX-License-Identifier: GPL-2.0
#include <linux/hid.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/usb.h>

/*
 * Matches any USB HID boot keyboard interface. MODULE_DEVICE_TABLE makes
 * depmod export it as a modalias, so udev/modprobe know which module to load
 * when such a device shows up.
 */
static const struct usb_device_id hello_keyboard_table[] = {
	{ USB_INTERFACE_INFO(USB_INTERFACE_CLASS_HID,
			     USB_INTERFACE_SUBCLASS_BOOT,
			     USB_INTERFACE_PROTOCOL_KEYBOARD) },
	{ }
};
MODULE_DEVICE_TABLE(usb, hello_keyboard_table);

static int __init hello_init(void)
{
	pr_info("Hello world!\n");
	return 0;
}

static void __exit hello_exit(void)
{
	pr_info("Cleaning up module.\n");
}

module_init(hello_init);
module_exit(hello_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Ex04: module auto-loaded when a USB keyboard is plugged");
