// SPDX-License-Identifier: GPL-2.0-only
/*
 * Synaptics S3910 TouchComm v1 SPI touchscreen driver for the OnePlus 13
 * on-device installer environment.
 *
 * Protocol framing and report decoding are shared with the macOS driver via
 * drivers/touch/tcm_v1.h. Wiring and timing follow drivers/touch/S3910Hw.h
 * (OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750 d50b305f7da9,
 * dodge-oplus-tp-23821.dtsi and synaptics_hbp/syna_tcm2_platform_spi.c).
 */
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/input.h>
#include <linux/input/mt.h>
#include <linux/interrupt.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/regulator/consumer.h>
#include <linux/slab.h>
#include <linux/spi/spi.h>

#include "tcm_v1.h"

/* drivers/touch/S3910Hw.h timings (ms/us), SPI cap (Hz), and VDD load (uA). */
#define S3910_AVDD_OFF_MS	100	/* S3910Hw.h: power cycle off time */
#define S3910_POWER_MS		200	/* dodge-oplus-tp-23821.dtsi power-delay-ms */
#define S3910_RESET_MS		10	/* dodge-oplus-tp-23821.dtsi reset-active-ms */
#define S3910_RESET_READY_MS	80	/* dodge-oplus-tp-23821.dtsi reset-delay-ms */
#define S3910_CS_IDLE_US	10	/* S3910Hw.h: CS high idle between transfers */
#define S3910_VDD_LOAD_UA	200000	/* S3910Hw.h: L4B load 200 mA */
#define S3910_MAX_SPEED_HZ	19200000
#define S3910_DEFAULT_SPEED_HZ	8000000
#define S3910_FRAME_MAX		1024u
#define S3910_IRQ_BACKOFF_MS	100u

struct s3910_ts {
	struct spi_device *spi;
	struct input_dev *input;
	struct gpio_desc *attn_gpio;
	struct gpio_desc *reset_gpio;
	struct gpio_desc *avdd_gpio;
	struct regulator *vdd;
	struct mutex lock;

	u8 *tx_buf;
	u8 *rx_buf;
	u8 frame[S3910_FRAME_MAX];

	struct tcm_identity id;
	struct tcm_app_info app;
	struct tcm_report_config cfg;

	u8 head[TCM_HEADER_BYTES];
	u8 code;
	u16 length;
	unsigned int bad_in_row;
	bool vdd_enabled;
	int irq;
};

static int s3910_spi_write(struct s3910_ts *ts, const u8 *data, size_t len)
{
	struct spi_transfer xfer = {
		.tx_buf = ts->tx_buf,
		.len = len,
	};
	int ret;

	if (len > S3910_FRAME_MAX)
		return -EMSGSIZE;
	memcpy(ts->tx_buf, data, len);
	ret = spi_sync_transfer(ts->spi, &xfer, 1);
	udelay(S3910_CS_IDLE_US);
	return ret;
}

/*
 * Synaptics TouchComm over SPI treats MOSI=0x00 as a command byte; keep MOSI
 * high (0xff) while clocking out responses/reports in a single chip-select
 * assertion, even when draining an oversized frame (> S3910_FRAME_MAX).
 */
static int s3910_spi_read(struct s3910_ts *ts, u8 *out, size_t keep, size_t len)
{
	struct spi_transfer xfer;
	struct spi_transfer *xfers;
	struct spi_message msg;
	size_t n_xfers, i, done = 0;
	int ret;

	memset(ts->tx_buf, 0xff, min_t(size_t, len, S3910_FRAME_MAX));
	if (len <= S3910_FRAME_MAX) {
		memset(&xfer, 0, sizeof(xfer));
		xfer.tx_buf = ts->tx_buf;
		xfer.rx_buf = ts->rx_buf;
		xfer.len = len;
		ret = spi_sync_transfer(ts->spi, &xfer, 1);
		udelay(S3910_CS_IDLE_US);
		if (ret)
			return ret;
		if (keep && out != ts->rx_buf)
			memcpy(out, ts->rx_buf, min(keep, len));
		return 0;
	}

	/* Oversized frame: drain the entire message under one CS assertion. */
	n_xfers = DIV_ROUND_UP(len, S3910_FRAME_MAX);
	xfers = kcalloc(n_xfers, sizeof(*xfers), GFP_KERNEL);
	if (!xfers)
		return -ENOMEM;

	spi_message_init(&msg);
	for (i = 0; i < n_xfers; i++) {
		size_t chunk = min_t(size_t, len - done, S3910_FRAME_MAX);

		xfers[i].tx_buf = ts->tx_buf;
		xfers[i].rx_buf = (i == 0 && keep) ? ts->rx_buf : NULL;
		xfers[i].len = chunk;
		spi_message_add_tail(&xfers[i], &msg);
		done += chunk;
	}
	ret = spi_sync(ts->spi, &msg);
	udelay(S3910_CS_IDLE_US);
	if (!ret && keep && out != ts->rx_buf)
		memcpy(out, ts->rx_buf, min_t(size_t, keep, S3910_FRAME_MAX));
	kfree(xfers);
	return ret;
}

static bool s3910_next(struct s3910_ts *ts)
{
	u16 n;
	size_t all;

	if (s3910_spi_read(ts, ts->head, TCM_HEADER_BYTES, TCM_HEADER_BYTES))
		return false;
	if (ts->head[0] != TCM_MARKER)
		return false;
	n = tcm_le16(ts->head + 2);
	if (!n && ts->head[1] == TCM_CODE_IDLE)
		return false;
	if (n) {
		all = (size_t)n + 3;
		if (s3910_spi_read(ts, ts->frame, min_t(size_t, all, S3910_FRAME_MAX), all))
			return false;
		if (all > S3910_FRAME_MAX || ts->frame[0] != TCM_MARKER ||
		    ts->frame[1] != TCM_CONTINUED || ts->frame[all - 1] != TCM_END)
			return false;
	}
	ts->code = ts->head[1];
	ts->length = n;
	return true;
}

static bool s3910_wait_attention(struct s3910_ts *ts, unsigned int timeout_ms)
{
	unsigned long deadline = jiffies + msecs_to_jiffies(timeout_ms);

	while (time_before(jiffies, deadline)) {
		if (gpiod_get_value_cansleep(ts->attn_gpio) > 0)
			return true;
		usleep_range(500, 1000);
	}
	return gpiod_get_value_cansleep(ts->attn_gpio) > 0;
}

static bool s3910_receive(struct s3910_ts *ts)
{
	unsigned int tries;

	for (tries = 0; tries < TCM_RECEIVE_TRIES; tries++) {
		if (s3910_next(ts))
			return true;
		msleep(TCM_RECEIVE_RETRY_MS);
	}
	return false;
}

static bool s3910_command(struct s3910_ts *ts, u8 cmd, const u8 *data, u8 len)
{
	u8 out[3 + 8];
	unsigned int messages;

	if (len > 8)
		return false;
	out[0] = cmd;
	out[1] = len;
	out[2] = 0;
	if (len)
		memcpy(out + 3, data, len);
	if (s3910_spi_write(ts, out, 3 + len))
		return false;

	for (messages = 0; messages < 64; messages++) {
		if (!s3910_wait_attention(ts, TCM_RESPONSE_MS)) {
			s3910_next(ts);
			return false;
		}
		if (!s3910_receive(ts))
			return false;
		if (!tcm_is_report(ts->code))
			return true;
		if (ts->code == TCM_REPORT_IDENTIFY)
			return cmd == TCM_CMD_IDENTIFY;
	}
	return false;
}

static void s3910_power_off_action(void *data)
{
	struct s3910_ts *ts = data;

	if (ts->vdd_enabled) {
		regulator_disable(ts->vdd);
		ts->vdd_enabled = false;
	}
	gpiod_set_value_cansleep(ts->avdd_gpio, 0);
}

static int s3910_power_on(struct s3910_ts *ts)
{
	int ret;

	/* Power-cycle AVDD while reset is deasserted (S3910Hw.h powerOn). */
	gpiod_set_value_cansleep(ts->avdd_gpio, 0);
	gpiod_set_value_cansleep(ts->reset_gpio, 0);
	msleep(S3910_AVDD_OFF_MS);

	gpiod_set_value_cansleep(ts->avdd_gpio, 1);
	if (!ts->vdd_enabled) {
		regulator_set_load(ts->vdd, S3910_VDD_LOAD_UA);
		ret = regulator_enable(ts->vdd);
		if (ret) {
			gpiod_set_value_cansleep(ts->avdd_gpio, 0);
			return ret;
		}
		ts->vdd_enabled = true;
	}
	msleep(S3910_POWER_MS);
	return 0;
}

static void s3910_hw_reset(struct s3910_ts *ts)
{
	gpiod_set_value_cansleep(ts->reset_gpio, 1);
	msleep(S3910_RESET_MS);
	gpiod_set_value_cansleep(ts->reset_gpio, 0);
	msleep(S3910_RESET_READY_MS);
}

static int s3910_bring_up(struct s3910_ts *ts)
{
	const u8 nudge = TCM_CMD_NUDGE;
	const u8 rate[] = { TCM_DC_REPORT_RATE, TCM_REPORT_RATE_240, 0 };
	const u8 touch_rpt = TCM_REPORT_TOUCH;

	s3910_hw_reset(ts);

	s3910_spi_write(ts, &nudge, 1);
	udelay(TCM_NUDGE_US);
	if (!(s3910_next(ts) && ts->code == TCM_REPORT_IDENTIFY) &&
	    !s3910_command(ts, TCM_CMD_IDENTIFY, NULL, 0)) {
		dev_err(&ts->spi->dev, "identify failed (head=%*ph)\n",
			TCM_HEADER_BYTES, ts->head);
		return -EIO;
	}
	if (!tcm_parse_identity(ts->frame + 2, ts->length, &ts->id) ||
	    ts->id.mode != TCM_MODE_APPLICATION) {
		dev_err(&ts->spi->dev, "unexpected mode %#x (part=%s)\n",
			ts->id.mode, ts->id.part);
		return -ENODEV;
	}
	if (!s3910_command(ts, TCM_CMD_GET_APP_INFO, NULL, 0) ||
	    ts->code != TCM_CODE_OK ||
	    !tcm_parse_app_info(ts->frame + 2, ts->length, &ts->app) ||
	    !tcm_app_info_usable(&ts->app)) {
		dev_err(&ts->spi->dev, "get_app_info failed (code=%#x)\n", ts->code);
		return -EIO;
	}
	if (!s3910_command(ts, TCM_CMD_GET_REPORT_CONFIG, NULL, 0) ||
	    ts->code != TCM_CODE_OK ||
	    !tcm_config_load(&ts->cfg, ts->frame + 2, ts->length)) {
		dev_err(&ts->spi->dev, "get_report_config failed (code=%#x len=%u)\n",
			ts->code, ts->length);
		return -EIO;
	}
	if (!s3910_command(ts, TCM_CMD_SET_DYNAMIC_CONFIG, rate, sizeof(rate)))
		dev_warn(&ts->spi->dev, "set report rate failed\n");
	if (!s3910_command(ts, TCM_CMD_ENABLE_REPORT, &touch_rpt, 1)) {
		dev_err(&ts->spi->dev, "enable touch report failed\n");
		return -EIO;
	}

	ts->bad_in_row = 0;
	dev_info(&ts->spi->dev, "Synaptics %s build %u ready (%ux%u, %u slots)\n",
		 ts->id.part, ts->id.build, ts->app.max_x, ts->app.max_y, ts->app.objects);
	return 0;
}

static void s3910_report_contacts(struct s3910_ts *ts, const struct tcm_touch *touch)
{
	unsigned int i;

	for (i = 0; i < touch->count; i++) {
		const struct tcm_contact *c = &touch->contact[i];

		if (c->kind == TCM_KIND_PALM)
			continue;
		input_mt_slot(ts->input, c->index);
		input_mt_report_slot_state(ts->input, MT_TOOL_FINGER, true);
		input_report_abs(ts->input, ABS_MT_POSITION_X,
				 min_t(u32, c->x, ts->app.max_x));
		input_report_abs(ts->input, ABS_MT_POSITION_Y,
				 min_t(u32, c->y, ts->app.max_y));
	}
	input_mt_sync_frame(ts->input);
	input_sync(ts->input);
}

static void s3910_release_all(struct s3910_ts *ts)
{
	input_mt_sync_frame(ts->input);
	input_sync(ts->input);
}

static irqreturn_t s3910_irq_thread(int irq, void *dev_id)
{
	struct s3910_ts *ts = dev_id;
	struct tcm_touch touch;
	bool need_reset = false;

	mutex_lock(&ts->lock);
	if (!s3910_next(ts)) {
		if (++ts->bad_in_row >= TCM_RECEIVE_TRIES) {
			s3910_release_all(ts);
			need_reset = true;
		}
	} else {
		ts->bad_in_row = 0;
		if (ts->code == TCM_REPORT_IDENTIFY) {
			s3910_release_all(ts);
			need_reset = true;
		} else if (ts->code == TCM_REPORT_TOUCH &&
			   tcm_config_decode(&ts->cfg, ts->frame + 2, ts->length,
					     ts->app.objects, &touch)) {
			s3910_report_contacts(ts, &touch);
		}
	}

	if (need_reset) {
		dev_warn(&ts->spi->dev, "controller reset detected; re-initializing\n");
		if (s3910_bring_up(ts))
			msleep(S3910_IRQ_BACKOFF_MS);
	}
	mutex_unlock(&ts->lock);
	return IRQ_HANDLED;
}

static int s3910_probe(struct spi_device *spi)
{
	struct s3910_ts *ts;
	int ret;

	spi->mode = SPI_MODE_0;
	spi->bits_per_word = 8;
	if (!spi->max_speed_hz)
		spi->max_speed_hz = S3910_DEFAULT_SPEED_HZ;
	else if (spi->max_speed_hz > S3910_MAX_SPEED_HZ)
		spi->max_speed_hz = S3910_MAX_SPEED_HZ;
	ret = spi_setup(spi);
	if (ret)
		return ret;

	ts = devm_kzalloc(&spi->dev, sizeof(*ts), GFP_KERNEL);
	if (!ts)
		return -ENOMEM;
	ts->spi = spi;
	mutex_init(&ts->lock);

	ts->tx_buf = devm_kzalloc(&spi->dev, S3910_FRAME_MAX, GFP_KERNEL);
	ts->rx_buf = devm_kzalloc(&spi->dev, S3910_FRAME_MAX, GFP_KERNEL);
	if (!ts->tx_buf || !ts->rx_buf)
		return -ENOMEM;

	ts->vdd = devm_regulator_get(&spi->dev, "vdd");
	if (IS_ERR(ts->vdd))
		return dev_err_probe(&spi->dev, PTR_ERR(ts->vdd), "cannot get vdd supply\n");

	ts->attn_gpio = devm_gpiod_get(&spi->dev, "attn", GPIOD_IN);
	if (IS_ERR(ts->attn_gpio))
		return dev_err_probe(&spi->dev, PTR_ERR(ts->attn_gpio), "cannot get attn gpio\n");

	ts->reset_gpio = devm_gpiod_get(&spi->dev, "reset", GPIOD_OUT_LOW);
	if (IS_ERR(ts->reset_gpio))
		return dev_err_probe(&spi->dev, PTR_ERR(ts->reset_gpio), "cannot get reset gpio\n");

	ts->avdd_gpio = devm_gpiod_get(&spi->dev, "avdd", GPIOD_OUT_LOW);
	if (IS_ERR(ts->avdd_gpio))
		return dev_err_probe(&spi->dev, PTR_ERR(ts->avdd_gpio), "cannot get avdd gpio\n");

	ret = s3910_power_on(ts);
	if (ret)
		return ret;
	/*
	 * Register power-off before input registration and IRQ request so devm
	 * tears down the IRQ thread first and powers the rails off last.
	 */
	ret = devm_add_action_or_reset(&spi->dev, s3910_power_off_action, ts);
	if (ret)
		return ret;

	ret = s3910_bring_up(ts);
	if (ret)
		return ret;

	ts->input = devm_input_allocate_device(&spi->dev);
	if (!ts->input)
		return -ENOMEM;
	ts->input->name = "Synaptics S3910 Touchscreen";
	ts->input->id.bustype = BUS_SPI;

	input_set_abs_params(ts->input, ABS_MT_POSITION_X, 0, ts->app.max_x, 0, 0);
	input_set_abs_params(ts->input, ABS_MT_POSITION_Y, 0, ts->app.max_y, 0, 0);
	ret = input_mt_init_slots(ts->input, ts->app.objects,
				  INPUT_MT_DIRECT | INPUT_MT_DROP_UNUSED);
	if (ret)
		return ret;

	ret = input_register_device(ts->input);
	if (ret)
		return ret;

	ts->irq = gpiod_to_irq(ts->attn_gpio);
	if (ts->irq < 0)
		return ts->irq;

	ret = devm_request_threaded_irq(&spi->dev, ts->irq, NULL, s3910_irq_thread,
					IRQF_TRIGGER_LOW | IRQF_ONESHOT,
					dev_name(&spi->dev), ts);
	if (ret) {
		dev_err(&spi->dev, "cannot request irq %d: %d\n", ts->irq, ret);
		return ret;
	}

	spi_set_drvdata(spi, ts);
	return 0;
}

static const struct spi_device_id s3910_id_table[] = {
	{ "s3910-tcm", 0 },
	{ }
};
MODULE_DEVICE_TABLE(spi, s3910_id_table);

static const struct of_device_id s3910_of_match[] = {
	{ .compatible = "synaptics,s3910-tcm" },
	{ }
};
MODULE_DEVICE_TABLE(of, s3910_of_match);

static struct spi_driver s3910_driver = {
	.driver = {
		.name = "s3910-tcm",
		.of_match_table = s3910_of_match,
	},
	.id_table = s3910_id_table,
	.probe = s3910_probe,
};
module_spi_driver(s3910_driver);

MODULE_DESCRIPTION("Synaptics S3910 TouchComm v1 SPI touchscreen driver");
MODULE_LICENSE("GPL");
