# SPDX-License-Identifier: GPL-2.0-only
#
# Makefile for TI's shared transport line discipline
# and its protocol drivers (BT, FM, GPS)
#
ccflags-y += -Idrivers/devkit/audiokit/
obj-$(CONFIG_MISC_TAS25XX) 		+= tas25xx_misc.o
tas25xx_misc-objs			:= tas25xx.o tas25xx-rw.o tas25xx-regbin.o tas25xx-dsp.o tas25xx-ctl.o tas25xx-dsp_git.o tas25xx-dsp_kernel.o
