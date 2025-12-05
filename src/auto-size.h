/*
Auto-Sizing Text Plugin
Copyright (C) <Year> <Developer> <Email Address>

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program. If not, see <https://www.gnu.org/licenses/>
*/

#pragma once

#include <stdint.h>
#include <stdbool.h>

struct text_metrics {
	uint32_t font_size;
	char *wrapped_text;
	uint32_t text_width;
	uint32_t text_height;
};

// Calculate optimal font size and line breaks to fit text in box
struct text_metrics calculate_optimal_text_size(
	const char *text,
	const char *font_name,
	uint32_t box_width,
	uint32_t box_height,
	uint32_t min_font_size,
	uint32_t max_font_size,
	bool bold,
	bool italic
);

// Helper: Measure text with given font size
void measure_text(
	const char *text,
	const char *font_name,
	uint32_t font_size,
	bool bold,
	bool italic,
	uint32_t *out_width,
	uint32_t *out_height
);

// Helper: Wrap text to fit width
char *wrap_text_to_width(
	const char *text,
	const char *font_name,
	uint32_t font_size,
	uint32_t max_width,
	bool bold,
	bool italic
);

