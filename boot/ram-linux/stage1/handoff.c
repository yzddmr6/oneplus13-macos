// SPDX-License-Identifier: BSD-2-Clause-Patent
/*
 * Stage 1's jobs that a shell cannot do: fill the memory map, copy physical memory, mark progress on the screen, and tell the
 * bootloader where to stop after the next restart.
 */
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include <libfdt.h>

static void need(int ok, const char *what)
{
	if (!ok) {
		fprintf(stderr, "handoff: %s\n", what);
		exit(1);
	}
}

static void *load(const char *path, long *size, long spare)
{
	FILE *f = fopen(path, "rb");
	char *data;

	need(f && !fseek(f, 0, SEEK_END) && (*size = ftell(f)) > 0, path);
	rewind(f);
	data = calloc(1, *size + spare);
	need(data && fread(data, 1, *size, f) == (size_t)*size, path);
	fclose(f);
	return data;
}

static void store(const char *path, const void *data, size_t size)
{
	FILE *f = fopen(path, "wb");

	need(f && fwrite(data, 1, size, f) == size && !fclose(f), path);
}

static int next_memory(const void *fdt, int node)
{
	return fdt_node_offset_by_prop_value(fdt, node, "device_type", "memory", sizeof("memory"));
}

/* Give the phone's tree the memory ranges of the bootloader's: a [base, size] pair of 64-bit cells for each. */
static void tree(const char *from, const char *to, const char *out)
{
	enum { SPARE = 8192, MAX = 128 };
	long size;
	int node, len, n = 0;
	fdt64_t reg[2 * MAX];
	uint64_t total = 0;
	const void *abl = load(from, &size, 0);
	char *fdt;

	need(!fdt_check_header(abl) && fdt_address_cells(abl, 0) == 2 && fdt_size_cells(abl, 0) == 2, from);
	for (node = next_memory(abl, -1); node >= 0; node = next_memory(abl, node)) {
		const fdt64_t *range = fdt_getprop(abl, node, "reg", &len);

		for (; range && len >= 16; range += 2, len -= 16) {
			if (!range[1])
				continue;
			need(n < MAX, "too many memory ranges");
			total += fdt64_to_cpu(range[1]);
			memcpy(&reg[2 * n++], range, 16);
		}
	}
	need(total >= 1ULL << 30, "less than 1 GiB in the bootloader's memory map");

	fdt = load(to, &size, SPARE);
	need(!fdt_open_into(fdt, fdt, size + SPARE), to);
	node = next_memory(fdt, -1);
	need(node >= 0 && next_memory(fdt, node) < 0, "the phone's tree needs exactly one memory node");
	need(!fdt_setprop(fdt, node, "reg", reg, 16 * n), "memory map");
	store(out, fdt, fdt_totalsize(fdt));
	printf("%d memory ranges, %llu MiB\n", n, (unsigned long long)(total >> 20));
}

static void *physical(uint64_t address, size_t size, int prot)
{
	int fd = open("/dev/mem", O_RDWR | O_SYNC);
	void *map = mmap(NULL, size, prot, MAP_SHARED, fd, address);

	need(fd >= 0 && map != MAP_FAILED, "/dev/mem");
	return map;
}

/* Word by word: this is device memory to the processor, where a string copy may fault. */
static void save(uint64_t address, size_t size, const char *out)
{
	const volatile uint32_t *from = physical(address, size, PROT_READ);
	uint32_t *copy = malloc(size);

	need(copy != NULL, "memory");
	for (size_t i = 0; i < size / 4; i++)
		copy[i] = from[i];
	store(out, copy, size);
}

/* Bar STEP of 1, 2, 3...: 40 of 60 lines, from the top of the buffer the bootloader left on the screen. */
static void bar(uint64_t buffer, size_t stride, int step)
{
	const long page = sysconf(_SC_PAGESIZE);
	uint64_t start = buffer + (uint64_t)step * 60 * stride;
	size_t skip = start % page;
	volatile uint32_t *line = physical(start - skip, skip + 40 * stride, PROT_READ | PROT_WRITE);

	for (size_t i = 0; i < 40 * stride / 4; i++)
		line[skip / 4 + i] = 0xff00c0ff;
}

/*
 * One byte over the PMIC arbiter, version 7; command 0 writes, 1 reads. The arbiter's map gives each peripheral's channel, and only
 * one owned by this processor (EE 0) may be written. The sequence is boot/stage0/stage0.c's in onepluspad-2pro-macos, after Linux's
 * drivers/spmi/spmi-pmic-arb.c.
 */
static uint32_t transfer(volatile uint32_t *channel, uint32_t command, uint8_t reg, uint32_t data)
{
	int left = 1000;

	if (!command)
		channel[4] = data;
	channel[0] = command << 27 | (uint32_t)reg << 4;
	while (!(channel[2] & 1) && left--)
		usleep(1);
	need((channel[2] & 0xf) == 1, "no answer from the PMIC");
	return channel[6];
}

/* Bit 0 of the register is not the reason's: it stays. */
static void reason(uint64_t core, uint64_t config, uint64_t observer, uint64_t channels, uint32_t peripheral, uint8_t reg, uint8_t value)
{
	const volatile uint32_t *arbiter = physical(core, 0x3000, PROT_READ), *owner = physical(config, 0x1000, PROT_READ);
	volatile uint32_t *read = physical(observer, 0x8000, PROT_READ | PROT_WRITE);
	uint32_t count = arbiter[1] & 0x7ff, i;
	uint8_t set;

	need(arbiter[0] >> 28 == 7 && count <= 1024, "not the arbiter this was written for");
	for (i = 0; i < count; i++)
		if ((arbiter[0x800 + i] >> 8 & 0xfff) == peripheral && !(owner[i] & 7))
			break;
	need(i < count, "the restart reason is not this processor's to write");
	set = (transfer(read + 8 * i, 1, reg, 0) & 1) | value;
	transfer(physical(channels + 0x1000ULL * i, 0x1000, PROT_READ | PROT_WRITE), 0, reg, set);
	need((transfer(read + 8 * i, 1, reg, 0) & 0xff) == set, "the restart reason did not take");
}

int main(int argc, char **argv)
{
	if (argc == 5 && !strcmp(argv[1], "tree"))
		tree(argv[2], argv[3], argv[4]);
	else if (argc == 5 && !strcmp(argv[1], "save"))
		save(strtoull(argv[2], NULL, 0), strtoull(argv[3], NULL, 0), argv[4]);
	else if (argc == 5 && !strcmp(argv[1], "bar"))
		bar(strtoull(argv[2], NULL, 0), strtoull(argv[3], NULL, 0), atoi(argv[4]));
	else if (argc == 9 && !strcmp(argv[1], "reason"))
		reason(strtoull(argv[2], NULL, 0), strtoull(argv[3], NULL, 0), strtoull(argv[4], NULL, 0), strtoull(argv[5], NULL, 0),
		       atoi(argv[6]), atoi(argv[7]), atoi(argv[8]));
	else
		need(0, "tree ABL.dtb PHONE.dtb OUT.dtb | save ADDRESS SIZE OUT | bar BUFFER STRIDE STEP | "
			"reason CORE CONFIG OBSERVER CHANNELS PERIPHERAL REGISTER VALUE");
	return 0;
}
