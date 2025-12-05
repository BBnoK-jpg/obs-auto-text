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

#include "auto-size.h"
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <util/dstr.h>

#ifdef _WIN32
#include <windows.h>
#include <gdiplus.h>
#pragma comment(lib, "gdiplus.lib")
#endif

// Binary search for optimal font size
struct text_metrics calculate_optimal_text_size(
	const char *text,
	const char *font_name,
	uint32_t box_width,
	uint32_t box_height,
	uint32_t min_font_size,
	uint32_t max_font_size,
	bool bold,
	bool italic)
{
	struct text_metrics result = {0};
	
	if (!text || !*text || box_width == 0 || box_height == 0) {
		result.font_size = min_font_size > 0 ? min_font_size : 12;
		result.wrapped_text = (char *)malloc(1);
		if (result.wrapped_text) result.wrapped_text[0] = '\0';
		return result;
	}
	
	uint32_t low = min_font_size;
	uint32_t high = max_font_size;
	uint32_t best_size = min_font_size;
	char *best_wrapped = NULL;
	
	while (low <= high) {
		uint32_t mid = (low + high) / 2;
		if (mid == 0) break;
		
		// Wrap text at this font size
		char *wrapped = wrap_text_to_width(text, font_name, mid, box_width, bold, italic);
		if (!wrapped) {
			high = mid - 1;
			continue;
		}
		
		// Measure wrapped text
		uint32_t width, height;
		measure_text(wrapped, font_name, mid, bold, italic, &width, &height);
		
		// Check if it fits
		if (width <= box_width && height <= box_height) {
			// Fits! Try larger
			best_size = mid;
			free(best_wrapped);
			best_wrapped = wrapped;
			low = mid + 1;
		} else {
			// Doesn't fit, try smaller
			free(wrapped);
			high = mid - 1;
		}
	}
	
	result.font_size = best_size;
	result.wrapped_text = best_wrapped ? best_wrapped : strdup(text);
	measure_text(result.wrapped_text, font_name, best_size, bold, italic,
		&result.text_width, &result.text_height);
	
	return result;
}

#ifdef _WIN32
void measure_text(
	const char *text,
	const char *font_name,
	uint32_t font_size,
	bool bold,
	bool italic,
	uint32_t *out_width,
	uint32_t *out_height)
{
	*out_width = 0;
	*out_height = 0;
	
	if (!text || !*text) return;
	
	// Create temporary graphics context
	Gdiplus::Bitmap temp_bitmap(1, 1);
	Gdiplus::Graphics graphics(&temp_bitmap);
	graphics.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAlias);
	
	// Create font
	const char *font_family_name = font_name && *font_name ? font_name : "Arial";
	int len = MultiByteToWideChar(CP_UTF8, 0, font_family_name, -1, NULL, 0);
	wchar_t *wfont_name = (wchar_t *)malloc(len * sizeof(wchar_t));
	MultiByteToWideChar(CP_UTF8, 0, font_family_name, -1, wfont_name, len);
	
	Gdiplus::FontFamily font_family(wfont_name);
	if (font_family.GetLastStatus() != Gdiplus::Ok) {
		font_family = Gdiplus::FontFamily(L"Arial");
	}
	free(wfont_name);
	
	Gdiplus::FontStyle style = Gdiplus::FontStyleRegular;
	if (bold) style = (Gdiplus::FontStyle)(style | Gdiplus::FontStyleBold);
	if (italic) style = (Gdiplus::FontStyle)(style | Gdiplus::FontStyleItalic);
	
	Gdiplus::Font font(&font_family, (Gdiplus::REAL)font_size, style, Gdiplus::UnitPixel);
	
	// Measure text
	Gdiplus::RectF layout_rect(0, 0, 10000, 10000);
	Gdiplus::RectF bounding_box;
	
	// Convert text to wide string
	len = MultiByteToWideChar(CP_UTF8, 0, text, -1, NULL, 0);
	wchar_t *wtext = (wchar_t *)malloc(len * sizeof(wchar_t));
	MultiByteToWideChar(CP_UTF8, 0, text, -1, wtext, len);
	
	Gdiplus::StringFormat format(Gdiplus::StringFormat::GenericTypographic());
	format.SetFormatFlags(format.GetFormatFlags() | Gdiplus::StringFormatFlagsMeasureTrailingSpaces);
	
	graphics.MeasureString(wtext, -1, &font, layout_rect, &format, &bounding_box);
	
	free(wtext);
	
	*out_width = (uint32_t)ceil(bounding_box.Width);
	*out_height = (uint32_t)ceil(bounding_box.Height);
}

char *wrap_text_to_width(
	const char *text,
	const char *font_name,
	uint32_t font_size,
	uint32_t max_width,
	bool bold,
	bool italic)
{
	if (!text || !*text || max_width == 0) {
		return strdup(text ? text : "");
	}
	
	struct dstr result = {0};
	const char *line_start = text;
	const char *pos = text;
	
	while (*pos) {
		// Find next word boundary or newline
		const char *word_end = pos;
		while (*word_end && *word_end != ' ' && *word_end != '\n' && *word_end != '\t') {
			word_end++;
		}
		
		// Test if adding this word would exceed width
		struct dstr test_line = {0};
		if (line_start < word_end) {
			dstr_ncopy(&test_line, line_start, word_end - line_start);
		}
		
		uint32_t width, height;
		measure_text(test_line.array, font_name, font_size, bold, italic, &width, &height);
		
		if (width > max_width && pos > line_start) {
			// Current line is full, start new line
			if (result.len > 0) dstr_cat(&result, "\n");
			dstr_ncopy(&result, line_start, pos - line_start);
			line_start = pos;
			if (*line_start == ' ') line_start++; // Skip space
		}
		
		if (*word_end == '\n') {
			// Preserve explicit newlines
			if (line_start < word_end) {
				if (result.len > 0) dstr_cat(&result, "\n");
				dstr_ncopy(&result, line_start, word_end - line_start);
			} else if (result.len > 0) {
				dstr_cat(&result, "\n");
			}
			line_start = word_end + 1;
			pos = line_start;
		} else {
			pos = word_end;
			if (*pos == ' ' || *pos == '\t') pos++;
		}
		
		dstr_free(&test_line);
	}
	
	// Add remaining text
	if (line_start < pos) {
		if (result.len > 0) dstr_cat(&result, "\n");
		dstr_cat(&result, line_start);
	}
	
	return result.array;
}
#else
// Linux/macOS implementation would use Pango/Cairo
// For now, provide basic implementations
void measure_text(
	const char *text,
	const char *font_name,
	uint32_t font_size,
	bool bold,
	bool italic,
	uint32_t *out_width,
	uint32_t *out_height)
{
	// Basic fallback - estimate based on character count
	// This is a placeholder - full implementation would use Pango
	*out_width = strlen(text) * font_size / 2;
	*out_height = font_size;
}

char *wrap_text_to_width(
	const char *text,
	const char *font_name,
	uint32_t font_size,
	uint32_t max_width,
	bool bold,
	bool italic)
{
	// Basic word wrapping fallback
	if (!text || !*text || max_width == 0) {
		return strdup(text ? text : "");
	}
	
	struct dstr result = {0};
	const char *line_start = text;
	const char *pos = text;
	uint32_t chars_per_line = max_width / (font_size / 2);
	if (chars_per_line == 0) chars_per_line = 1;
	
	while (*pos) {
		if (pos - line_start >= (int)chars_per_line) {
			// Find last space in current line
			const char *space = pos;
			while (space > line_start && *space != ' ') space--;
			
			if (space > line_start) {
				if (result.len > 0) dstr_cat(&result, "\n");
				dstr_ncopy(&result, line_start, space - line_start);
				line_start = space + 1;
			} else {
				if (result.len > 0) dstr_cat(&result, "\n");
				dstr_ncopy(&result, line_start, pos - line_start);
				line_start = pos;
			}
		}
		
		if (*pos == '\n') {
			if (result.len > 0) dstr_cat(&result, "\n");
			dstr_ncopy(&result, line_start, pos - line_start);
			line_start = pos + 1;
		}
		
		pos++;
	}
	
	if (line_start < pos) {
		if (result.len > 0) dstr_cat(&result, "\n");
		dstr_cat(&result, line_start);
	}
	
	return result.array;
}
#endif

