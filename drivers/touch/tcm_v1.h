/* SPDX-License-Identifier: BSD-2-Clause-Patent */
/*
 * Synaptics TouchComm, protocol version 1, over SPI: message framing, commands,
 * and touch report decoding. Shared between the macOS C++ driver
 * (drivers/touch/TouchCom.h) and the Linux installer driver
 * (boot/ram-linux/touch/s3910_touch.c).
 *
 * Written from the vendor driver's behaviour: synaptics_hbp/tcm in
 * OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750 at
 * d50b305f7da9 (core_v1.c, func_base.c, func_touch.c).
 */
#ifndef ERHAI_TCM_V1_H
#define ERHAI_TCM_V1_H

#ifdef __KERNEL__
#include <linux/string.h>
#include <linux/types.h>
#else
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#endif

#define TCM_MARKER		0xa5u
#define TCM_END			0x5au
#define TCM_CONTINUED		0x03u
#define TCM_HEADER_BYTES	4u
#define TCM_RECEIVE_TRIES	10u	/* vendor: syna_tcm_v1_read */
#define TCM_RECEIVE_RETRY_MS	5u
#define TCM_RESPONSE_MS		3000u	/* vendor: CMD_RESPONSE_TIMEOUT_MS */
#define TCM_NUDGE_US		100u	/* wuxianlin/hakios_devices_dodge a13be6fe2f */
#define TCM_MAX_OBJECTS		16u
#define TCM_MODE_APPLICATION	0x01u

/* Response / report codes */
#define TCM_CODE_IDLE		0x00u
#define TCM_CODE_OK		0x01u
#define TCM_REPORT_IDENTIFY	0x10u
#define TCM_REPORT_TOUCH	0x11u

/* Commands */
#define TCM_CMD_IDENTIFY		0x02u
#define TCM_CMD_ENABLE_REPORT		0x05u
#define TCM_CMD_NUDGE			0x07u
#define TCM_CMD_GET_APP_INFO		0x20u
#define TCM_CMD_SET_DYNAMIC_CONFIG	0x24u
#define TCM_CMD_GET_REPORT_CONFIG	0x25u
#define TCM_CMD_ENTER_DEEP_SLEEP	0x2cu

/* oplus_touchscreen_v2/Synaptics/Syna_tcm_S3910: DC_SET_REPORT_FRE, 3 = 240 Hz */
#define TCM_DC_REPORT_RATE	0xe6u
#define TCM_REPORT_RATE_240	3u

/* Touch object classifications */
#define TCM_KIND_LIFT		0u
#define TCM_KIND_FINGER		1u
#define TCM_KIND_GLOVED		2u
#define TCM_KIND_STYLUS		3u
#define TCM_KIND_ERASER		4u
#define TCM_KIND_SMALL		5u
#define TCM_KIND_PALM		6u
#define TCM_KIND_EDGE		8u
#define TCM_KIND_HOVER		9u

/* Touch report configuration field codes */
#define TCM_CFG_END		0x00u
#define TCM_CFG_EACH_ACTIVE	0x01u
#define TCM_CFG_EACH_OBJECT	0x02u
#define TCM_CFG_EACH_END	0x03u
#define TCM_CFG_PAD		0x04u
#define TCM_CFG_INDEX		0x06u
#define TCM_CFG_CLASS		0x07u
#define TCM_CFG_X		0x08u
#define TCM_CFG_Y		0x09u
#define TCM_CFG_ACTIVE_COUNT	0x18u

static inline uint16_t tcm_le16(const uint8_t *p)
{
	return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static inline int tcm_is_report(uint8_t code)
{
	return code >= TCM_REPORT_IDENTIFY;
}

static inline int tcm_kind_touches(uint8_t kind)
{
	return (kind >= TCM_KIND_FINGER && kind <= TCM_KIND_PALM) || kind == TCM_KIND_EDGE;
}

struct tcm_identity {
	uint8_t version;
	uint8_t mode;
	char part[17];
	uint32_t build;
};

static inline int tcm_parse_identity(const uint8_t *p, size_t n, struct tcm_identity *out)
{
	unsigned int i;

	if (n < 24)
		return 0;
	out->version = p[0];
	out->mode = p[1];
	for (i = 0; i < 16; ++i)
		out->part[i] = (p[2 + i] >= 0x20 && p[2 + i] < 0x7f) ? (char)p[2 + i] : '\0';
	out->part[16] = '\0';
	out->build = (uint32_t)tcm_le16(p + 18) | ((uint32_t)tcm_le16(p + 20) << 16);
	return 1;
}

struct tcm_app_info {
	uint16_t status;
	uint16_t max_x;
	uint16_t max_y;
	uint16_t objects;
	uint16_t rows;
	uint16_t columns;
};

static inline int tcm_parse_app_info(const uint8_t *p, size_t n, struct tcm_app_info *out)
{
	if (n < 44)
		return 0;
	out->status = tcm_le16(p + 2);
	out->max_x = tcm_le16(p + 32);
	out->max_y = tcm_le16(p + 34);
	out->objects = tcm_le16(p + 36);
	out->rows = tcm_le16(p + 40);
	out->columns = tcm_le16(p + 42);
	return 1;
}

static inline int tcm_app_info_usable(const struct tcm_app_info *info)
{
	return !info->status && info->max_x && info->max_y &&
	       info->objects && info->objects <= TCM_MAX_OBJECTS;
}

struct tcm_contact {
	uint8_t index;
	uint8_t kind;
	uint32_t x;
	uint32_t y;
};

struct tcm_touch {
	unsigned int count;
	struct tcm_contact contact[TCM_MAX_OBJECTS];
};

struct tcm_report_config {
	uint8_t bytes[256];
	uint16_t length;
};

static inline uint32_t tcm_read_bits(const uint8_t *p, size_t at, unsigned int width)
{
	uint32_t v = 0;
	unsigned int b;

	for (b = 0; b < width; ++b, ++at)
		v |= (uint32_t)((p[at >> 3] >> (at & 7)) & 1u) << b;
	return v;
}

static inline int tcm_config_load(struct tcm_report_config *cfg, const uint8_t *p, size_t n)
{
	size_t i = 0;
	unsigned int loops = 0, seen = 0;
	int in_loop = 0;

	cfg->length = 0;
	while (i < n) {
		uint8_t code = p[i++];
		uint8_t width;
		int valid_width;

		if (code == TCM_CFG_END) {
			if (in_loop || loops != 1 || seen != 0xfu || i > sizeof(cfg->bytes))
				return 0;
			memcpy(cfg->bytes, p, i);
			cfg->length = (uint16_t)i;
			return 1;
		}
		if (code == TCM_CFG_EACH_ACTIVE || code == TCM_CFG_EACH_OBJECT) {
			if (in_loop)
				return 0;
			in_loop = 1;
			++loops;
			continue;
		}
		if (code == TCM_CFG_EACH_END) {
			if (!in_loop)
				return 0;
			in_loop = 0;
			continue;
		}
		if (code == TCM_CFG_PAD)
			continue;
		if (i == n)
			return 0;
		width = p[i++];
		valid_width = width >= 1 && width <= 32;
		if (code == TCM_CFG_ACTIVE_COUNT && (in_loop || loops || !valid_width))
			return 0;
		if (code >= TCM_CFG_INDEX && code <= TCM_CFG_Y) {
			if (!in_loop || !valid_width)
				return 0;
			seen |= 1u << (code - TCM_CFG_INDEX);
		}
	}
	return 0;
}

static inline int tcm_config_decode(const struct tcm_report_config *cfg, const uint8_t *report,
				    size_t n, unsigned int objects, struct tcm_touch *out)
{
	const size_t end = n * 8;
	size_t at = 0;
	uint32_t left = 0, used = 0, active = 0;
	unsigned int i = 0, loop = 0;
	int counted = 0, uncounted_loop = 0;
	struct tcm_contact now;

	out->count = 0;
	if (!objects || objects > TCM_MAX_OBJECTS)
		return 0;
	memset(&now, 0, sizeof(now));

	while (i < cfg->length) {
		uint8_t code = cfg->bytes[i++];
		uint8_t width;
		uint32_t value;

		switch (code) {
		case TCM_CFG_END:
			return 1;
		case TCM_CFG_EACH_ACTIVE:
		case TCM_CFG_EACH_OBJECT:
			uncounted_loop = (code == TCM_CFG_EACH_ACTIVE) && !counted;
			left = (code == TCM_CFG_EACH_OBJECT) ? objects : active;
			/* Without a count the list runs to the end; < 8 bits is trailing padding. */
			if (uncounted_loop)
				left = (end - at) >= 8 ? 1u : 0u;
			if (!left)
				return 1;
			loop = i;
			memset(&now, 0, sizeof(now));
			continue;
		case TCM_CFG_EACH_END:
			if (tcm_kind_touches(now.kind)) {
				if (now.index >= objects || (used & (1u << now.index)) ||
				    out->count >= TCM_MAX_OBJECTS)
					return 0;
				used |= 1u << now.index;
				out->contact[out->count++] = now;
			}
			if (uncounted_loop ? (end - at < 8) : (!--left))
				return 1;
			memset(&now, 0, sizeof(now));
			i = loop;
			continue;
		case TCM_CFG_PAD:
			at = (at + 7) & ~(size_t)7;
			continue;
		default:
			break;
		}
		if (i >= cfg->length)
			return 0;
		width = cfg->bytes[i++];
		if (width > end - at)
			return 0;
		value = width <= 32 ? tcm_read_bits(report, at, width) : 0;
		at += width;
		switch (code) {
		case TCM_CFG_ACTIVE_COUNT:
			counted = 1;
			active = value;
			break;
		case TCM_CFG_INDEX:
			if (value >= objects)
				return 0;
			now.index = (uint8_t)value;
			break;
		case TCM_CFG_CLASS:
			now.kind = value <= 0xffu ? (uint8_t)value : (uint8_t)TCM_KIND_LIFT;
			break;
		case TCM_CFG_X:
			now.x = value;
			break;
		case TCM_CFG_Y:
			now.y = value;
			break;
		default:
			break;
		}
	}
	return 0;
}

#endif /* ERHAI_TCM_V1_H */
