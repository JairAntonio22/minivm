#ifndef HOST_H
#define HOST_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
	void *context;

	void (*console_write)(void *context, uint8_t byte);

	bool (*console_read)(void *context, uint8_t *byte);

	void (*console_flush)(void *context);

	void (*framebuffer_present)(void *context, const uint8_t *framebuffer,
				    size_t framebuffer_size);

	bool (*keyboard_read)(void *context, uint8_t *key);

	uint64_t (*monotonic_ms)(void *context);
} minivm_host;

#endif
