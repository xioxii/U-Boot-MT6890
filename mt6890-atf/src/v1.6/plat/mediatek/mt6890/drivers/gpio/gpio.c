/*
 * Copyright (c) 2015, ARM Limited and Contributors. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * Redistributions of source code must retain the above copyright notice, this
 * list of conditions and the following disclaimer.
 *
 * Redistributions in binary form must reproduce the above copyright notice,
 * this list of conditions and the following disclaimer in the documentation
 * and/or other materials provided with the distribution.
 *
 * Neither the name of ARM nor the names of its contributors may be used
 * to endorse or promote products derived from this software without specific
 * prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */
#include <debug.h>
#include <mmio.h>
#include <mtk_plat_gpio.h>
#include <platform_def.h>
#include <pmic_wrap_init.h>

enum {
	MAX_GPIO_REG_BITS = 32,
};

struct mt_gpio_obj {
	struct gpio_regs *reg;
};

static struct mt_gpio_obj gpio_dat = {
	.reg = (struct gpio_regs *)(GPIO_BASE),
};

static struct mt_gpio_obj *gpio_obj = &gpio_dat;

static inline struct mt_gpio_obj *mt_get_gpio_obj(void)
{
	return gpio_obj;
}

enum {
	GPIO_PRO_DIR = 0,
	GPIO_PRO_DOUT,
	GPIO_PRO_DIN,
	GPIO_PRO_PULLEN,
	GPIO_PRO_PULLSEL,
	GPIO_PRO_MODE,
	GPIO_PRO_MAX,
};

static int32_t mt_set_gpio_chip(uint32_t pin, uint32_t property, uint32_t val)
{
	uint32_t pos = 0;
	uint32_t bit = 0;
	struct mt_gpio_obj *obj = mt_get_gpio_obj();
	uint32_t *reg;
	uint32_t data = 0;

	if (!obj)
		return -ERACCESS;

	if (property >= GPIO_PRO_MAX)
		return -ERINVAL;

	pos = pin / MAX_GPIO_REG_BITS;
	bit = pin % MAX_GPIO_REG_BITS;
	data = 1L << bit;

	switch (property) {
	case GPIO_PRO_DIR:
		if (val == GPIO_DIR_IN)
			reg = &obj->reg->dir[pos].rst;
		else
			reg = &obj->reg->dir[pos].set;
		break;
	case GPIO_PRO_DOUT:
		if (val == GPIO_OUT_ZERO)
			reg = &obj->reg->dout[pos].rst;
		else
			reg = &obj->reg->dout[pos].set;
		break;
	default:
		return -ERINVAL;
	}
	mmio_write_32((uintptr_t)reg, data);

	return RSUCCESS;
}

int32_t mt_set_gpio_out(uint32_t pin, uint32_t output)
{
	uint32_t gp = GPIO_PRO_DOUT;
	int32_t ret = RSUCCESS;
	if (pin >= MAX_GPIO_PIN ) {
		INFO("GPIO Pin %u is over GPIO max!\n", pin);
		ret =  -ERINVAL;
	} else
		ret = (mt_set_gpio_chip(pin, gp, output));
	return ret;
}

int32_t mt_get_gpio_out(uint32_t pin)
{
	uint32_t pos;
	uint32_t bit;
	uint32_t reg;
	struct mt_gpio_obj *obj = mt_get_gpio_obj();

	if (pin >= MAX_GPIO_PIN) {
		INFO("GPIO Pin %u is over GPIO max!\n", pin);
		return -ERINVAL;
	}

	pos = pin / MAX_GPIO_REG_BITS;
	bit = pin % MAX_GPIO_REG_BITS;

	/* To reduce memory usage, we don't use DATAOUT_addr[] array*/
	reg = mmio_read_32((uintptr_t)&obj->reg->dout[pos].val);
	return (((reg & (1L << bit)) != 0) ? 1 : 0);
}

void gpio_set(uint32_t gpio, int32_t value)
{
	mt_set_gpio_out(gpio, value);
}

int32_t gpio_get(uint32_t gpio)
{
	return mt_get_gpio_out(gpio);
}
