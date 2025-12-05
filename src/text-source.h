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

#ifdef __cplusplus
extern "C" {
#endif

#include <obs-module.h>
#include <graphics/graphics.h>
#include <util/dstr.h>

#ifndef UNUSED_PARAMETER
#define UNUSED_PARAMETER(x) ((void)(x))
#endif

#ifdef _WIN32
#include <windows.h>
#include <gdiplus.h>
#pragma comment(lib, "gdiplus.lib")
#endif

struct text_source {
	obs_source_t *source;
	
	// Text properties (same as GDI+ plugin)
	char *text;
	char *font;
	uint32_t color;
	uint32_t opacity;
	uint32_t size;
	bool bold;
	bool italic;
	bool underline;
	bool strikethrough;
	bool antialiasing;
	bool vertical;
	bool outline;
	uint32_t outline_size;
	uint32_t outline_color;
	uint32_t outline_opacity;
	bool chatlog_mode;
	uint32_t chatlog_lines;
	uint32_t alignment;
	uint32_t valign;
	
	// NEW: Auto-sizing properties
	bool use_auto_size;
	uint32_t text_box_width;
	uint32_t text_box_height;
	uint32_t min_font_size;
	uint32_t max_font_size;
	
	// Calculated values
	uint32_t calculated_font_size;
	char *wrapped_text;
	
	// Rendering
	gs_texture_t *tex;
	uint32_t cx;
	uint32_t cy;
	
	// GDI+ objects (Windows)
#ifdef _WIN32
	Gdiplus::Graphics *graphics;
	Gdiplus::Bitmap *bitmap;
	Gdiplus::Font *font_obj;
	Gdiplus::SolidBrush *brush;
	Gdiplus::Pen *outline_pen;
	ULONG_PTR gdiplus_token;
#endif
};

// Forward declarations
struct text_source *text_source_create(obs_data_t *settings, obs_source_t *source);
void text_source_destroy(void *data);
void text_source_update(void *data, obs_data_t *settings);
void text_source_render(void *data, gs_effect_t *effect);
uint32_t text_source_get_width(void *data);
uint32_t text_source_get_height(void *data);
obs_properties_t *text_source_properties(void *data);
const char *text_source_get_name(void *unused);

#ifdef _WIN32
void render_text_gdiplus(struct text_source *context);
void free_gdiplus_objects(struct text_source *context);
#endif

#ifdef __cplusplus
}
#endif

