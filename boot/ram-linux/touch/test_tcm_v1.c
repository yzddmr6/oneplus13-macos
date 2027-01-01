/* SPDX-License-Identifier: BSD-2-Clause-Patent */
/* Host unit tests for the shared C/C++ TouchComm v1 header (drivers/touch/tcm_v1.h). */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "tcm_v1.h"

struct bit_writer {
	uint8_t buf[128];
	size_t bit;
};

static void put_bits(struct bit_writer *w, uint32_t v, unsigned int width)
{
	unsigned int b;

	for (b = 0; b < width; ++b, ++w->bit) {
		if ((v >> b) & 1u)
			w->buf[w->bit >> 3] |= (uint8_t)(1u << (w->bit & 7));
	}
}

static void test_identity_and_app_info(void)
{
	uint8_t raw[44];
	struct tcm_identity id;
	struct tcm_app_info app;

	memset(raw, 0, sizeof(raw));
	assert(!tcm_parse_identity(raw, 23, &id));
	raw[0] = 1;
	raw[1] = TCM_MODE_APPLICATION;
	memcpy(raw + 2, "S3910T\xff\x01", 8);
	raw[18] = 0x34;
	raw[19] = 0x12;
	raw[20] = 0x78;
	raw[21] = 0x56;
	assert(tcm_parse_identity(raw, 24, &id));
	assert(id.version == 1 && id.mode == TCM_MODE_APPLICATION);
	assert(strcmp(id.part, "S3910T") == 0);
	assert(id.build == 0x56781234u);

	memset(raw, 0, sizeof(raw));
	assert(!tcm_parse_app_info(raw, 43, &app));
	raw[32] = 0x9f;
	raw[33] = 0x05; /* max_x = 1439 */
	raw[34] = 0x5f;
	raw[35] = 0x0c; /* max_y = 3167 */
	raw[36] = 10;   /* objects = 10 */
	raw[40] = 18;
	raw[42] = 40;
	assert(tcm_parse_app_info(raw, 44, &app));
	assert(tcm_app_info_usable(&app));
	assert(app.max_x == 1439 && app.max_y == 3167 && app.objects == 10);

	/* Reject non-zero status or objects > TCM_MAX_OBJECTS. */
	app.status = 1;
	assert(!tcm_app_info_usable(&app));
	app.status = 0;
	app.objects = TCM_MAX_OBJECTS + 1;
	assert(!tcm_app_info_usable(&app));
}

static void test_uncounted_stock_config_and_kinds(void)
{
	/* Stock S3910 config style: uncounted EACH_ACTIVE loop ending with trailing <8 bit pad. */
	const uint8_t cfg_bytes[] = {
		TCM_CFG_EACH_ACTIVE,
		TCM_CFG_INDEX, 4,
		TCM_CFG_CLASS, 4,
		TCM_CFG_X, 12,
		TCM_CFG_Y, 12,
		TCM_CFG_EACH_END,
		TCM_CFG_END,
	};
	struct tcm_report_config cfg;
	struct tcm_touch touch;
	struct bit_writer w;

	assert(tcm_config_load(&cfg, cfg_bytes, sizeof(cfg_bytes)));

	/* 3 active records: finger, palm, edge, plus lift and hover (non-touching). */
	memset(&w, 0, sizeof(w));
	put_bits(&w, 0, 4); put_bits(&w, TCM_KIND_FINGER, 4); put_bits(&w, 720, 12); put_bits(&w, 1584, 12);
	put_bits(&w, 1, 4); put_bits(&w, TCM_KIND_PALM, 4);   put_bits(&w, 100, 12); put_bits(&w, 200, 12);
	put_bits(&w, 2, 4); put_bits(&w, TCM_KIND_EDGE, 4);   put_bits(&w, 1430, 12); put_bits(&w, 500, 12);
	put_bits(&w, 3, 4); put_bits(&w, TCM_KIND_LIFT, 4);   put_bits(&w, 0, 12);   put_bits(&w, 0, 12);
	put_bits(&w, 4, 4); put_bits(&w, TCM_KIND_HOVER, 4);  put_bits(&w, 50, 12);  put_bits(&w, 60, 12);
	assert(tcm_config_decode(&cfg, w.buf, w.bit / 8, 10, &touch));
	assert(touch.count == 3);
	assert(touch.contact[0].index == 0 && touch.contact[0].kind == TCM_KIND_FINGER &&
	       touch.contact[0].x == 720 && touch.contact[0].y == 1584);
	assert(touch.contact[1].index == 1 && touch.contact[1].kind == TCM_KIND_PALM);
	assert(touch.contact[2].index == 2 && touch.contact[2].kind == TCM_KIND_EDGE);

	/* Empty report decodes cleanly to zero contacts. */
	assert(tcm_config_decode(&cfg, w.buf, 0, 10, &touch));
	assert(touch.count == 0);
}

static void test_counted_and_bounds_protection(void)
{
	const uint8_t cfg_bytes[] = {
		TCM_CFG_ACTIVE_COUNT, 8,
		TCM_CFG_EACH_ACTIVE,
		TCM_CFG_INDEX, 8,
		TCM_CFG_CLASS, 4,
		TCM_CFG_X, 16,
		TCM_CFG_Y, 16,
		TCM_CFG_PAD,
		TCM_CFG_EACH_END,
		TCM_CFG_END,
	};
	struct tcm_report_config cfg;
	struct tcm_touch touch;
	struct bit_writer w;

	assert(tcm_config_load(&cfg, cfg_bytes, sizeof(cfg_bytes)));

	/* Valid 1 contact. */
	memset(&w, 0, sizeof(w));
	put_bits(&w, 1, 8);
	put_bits(&w, 2, 8); put_bits(&w, TCM_KIND_GLOVED, 4); put_bits(&w, 400, 16); put_bits(&w, 900, 16);
	put_bits(&w, 0, 4);
	assert(tcm_config_decode(&cfg, w.buf, (w.bit + 7) / 8, 10, &touch));
	assert(touch.count == 1 && touch.contact[0].index == 2 && touch.contact[0].kind == TCM_KIND_GLOVED);

	/* Objects > TCM_MAX_OBJECTS must fail safely (never overflow touch.contact[]). */
	assert(!tcm_config_decode(&cfg, w.buf, (w.bit + 7) / 8, TCM_MAX_OBJECTS + 1, &touch));
	assert(!tcm_config_decode(&cfg, w.buf, (w.bit + 7) / 8, 0, &touch));

	/* Duplicate slot index must fail. */
	memset(&w, 0, sizeof(w));
	put_bits(&w, 2, 8);
	put_bits(&w, 1, 8); put_bits(&w, TCM_KIND_FINGER, 4); put_bits(&w, 10, 16); put_bits(&w, 20, 16); put_bits(&w, 0, 4);
	put_bits(&w, 1, 8); put_bits(&w, TCM_KIND_FINGER, 4); put_bits(&w, 30, 16); put_bits(&w, 40, 16); put_bits(&w, 0, 4);
	assert(!tcm_config_decode(&cfg, w.buf, (w.bit + 7) / 8, 10, &touch));

	/* Index >= objects must fail. */
	memset(&w, 0, sizeof(w));
	put_bits(&w, 1, 8);
	put_bits(&w, 10, 8); put_bits(&w, TCM_KIND_FINGER, 4); put_bits(&w, 10, 16); put_bits(&w, 20, 16); put_bits(&w, 0, 4);
	assert(!tcm_config_decode(&cfg, w.buf, (w.bit + 7) / 8, 10, &touch));

	/* Truncated report must fail. */
	assert(!tcm_config_decode(&cfg, w.buf, 3, 10, &touch));
}

int main(void)
{
	test_identity_and_app_info();
	test_uncounted_stock_config_and_kinds();
	test_counted_and_bounds_protection();
	puts("tcm_v1: all checks passed");
	return 0;
}
