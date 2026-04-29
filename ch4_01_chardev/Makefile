KERNEL_DIR ?= /output/build/linux-custom
CROSS_COMPILE ?= arm-buildroot-linux-gnueabihf-
ARCH ?= arm

obj-m += chardev.o

all:
	$(MAKE) -C $(KERNEL_DIR) M=/drivers/ch4_01_chardev \
		ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) modules

clean:
	$(MAKE) -C $(KERNEL_DIR) M=/drivers/ch4_01_chardev clean
