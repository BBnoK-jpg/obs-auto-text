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

#include "text-source.h"
#include "auto-size.h"
#include "plugin-support.h"

#ifdef _WIN32
static ULONG_PTR g_gdiplus_token = 0;
static int g_gdiplus_refcount = 0;

static void init_gdiplus(void)
{
	if (g_gdiplus_refcount++ == 0) {
		Gdiplus::GdiplusStartupInput input;
		input.GdiplusVersion = 1;
		input.DebugEventCallback = NULL;
		input.SuppressBackgroundThread = FALSE;
		input.SuppressExternalCodecs = FALSE;
		Gdiplus::GdiplusStartup(&g_gdiplus_token, &input, NULL);
	}
}

static void shutdown_gdiplus(void)
{
	if (--g_gdiplus_refcount == 0) {
		Gdiplus::GdiplusShutdown(g_gdiplus_token);
		g_gdiplus_token = 0;
	}
}
#endif

const char *text_source_get_name(void *unused)
{
	UNUSED_PARAMETER(unused);
	return obs_module_text("AutoTextSource");
}

struct text_source *text_source_create(obs_data_t *settings, obs_source_t *source)
{
	struct text_source *context = bzalloc(sizeof(struct text_source));
	context->source = source;
	
#ifdef _WIN32
	init_gdiplus();
	context->gdiplus_token = g_gdiplus_token;
#endif
	
	// Set defaults
	context->text = bstrdup("");
	context->font = bstrdup("Arial");
	context->color = 0xFFFFFF;
	context->opacity = 100;
	context->size = 32;
	context->bold = false;
	context->italic = false;
	context->underline = false;
	context->strikethrough = false;
	context->antialiasing = true;
	context->vertical = false;
	context->outline = false;
	context->outline_size = 2;
	context->outline_color = 0x000000;
	context->outline_opacity = 100;
	context->chatlog_mode = false;
	context->chatlog_lines = 6;
	context->alignment = 0; // Left
	context->valign = 0; // Top
	
	// Auto-size defaults
	context->use_auto_size = false;
	context->text_box_width = 800;
	context->text_box_height = 200;
	context->min_font_size = 8;
	context->max_font_size = 200;
	context->calculated_font_size = 32;
	context->wrapped_text = NULL;
	
	context->tex = NULL;
	context->cx = 0;
	context->cy = 0;
	
#ifdef _WIN32
	context->graphics = NULL;
	context->bitmap = NULL;
	context->font_obj = NULL;
	context->brush = NULL;
	context->outline_pen = NULL;
#endif
	
	text_source_update(context, settings);
	return context;
}

void text_source_destroy(void *data)
{
	struct text_source *context = data;
	if (!context) return;
	
	if (context->tex) {
		gs_texture_destroy(context->tex);
		context->tex = NULL;
	}
	
	bfree(context->text);
	bfree(context->font);
	bfree(context->wrapped_text);
	
#ifdef _WIN32
	free_gdiplus_objects(context);
	shutdown_gdiplus();
#endif
	
	bfree(context);
}

void text_source_update(void *data, obs_data_t *settings)
{
	struct text_source *context = data;
	
	// Load standard properties
	bfree(context->text);
	context->text = bstrdup(obs_data_get_string(settings, "text"));
	
	bfree(context->font);
	context->font = bstrdup(obs_data_get_string(settings, "font"));
	if (!context->font || !*context->font) {
		bfree(context->font);
		context->font = bstrdup("Arial");
	}
	
	context->color = (uint32_t)obs_data_get_int(settings, "color");
	context->opacity = (uint32_t)obs_data_get_int(settings, "opacity");
	context->size = (uint32_t)obs_data_get_int(settings, "size");
	context->bold = obs_data_get_bool(settings, "bold");
	context->italic = obs_data_get_bool(settings, "italic");
	context->underline = obs_data_get_bool(settings, "underline");
	context->strikethrough = obs_data_get_bool(settings, "strikethrough");
	context->antialiasing = obs_data_get_bool(settings, "antialiasing");
	context->vertical = obs_data_get_bool(settings, "vertical");
	context->outline = obs_data_get_bool(settings, "outline");
	context->outline_size = (uint32_t)obs_data_get_int(settings, "outline_size");
	context->outline_color = (uint32_t)obs_data_get_int(settings, "outline_color");
	context->outline_opacity = (uint32_t)obs_data_get_int(settings, "outline_opacity");
	context->chatlog_mode = obs_data_get_bool(settings, "chatlog_mode");
	context->chatlog_lines = (uint32_t)obs_data_get_int(settings, "chatlog_lines");
	context->alignment = (uint32_t)obs_data_get_int(settings, "align");
	context->valign = (uint32_t)obs_data_get_int(settings, "valign");
	
	// Load NEW auto-size properties
	context->use_auto_size = obs_data_get_bool(settings, "use_auto_size");
	context->text_box_width = (uint32_t)obs_data_get_int(settings, "text_box_width");
	context->text_box_height = (uint32_t)obs_data_get_int(settings, "text_box_height");
	context->min_font_size = (uint32_t)obs_data_get_int(settings, "min_font_size");
	context->max_font_size = (uint32_t)obs_data_get_int(settings, "max_font_size");
	
	// Calculate optimal size if auto-sizing is enabled
	if (context->use_auto_size && context->text_box_width > 0 && context->text_box_height > 0) {
		struct text_metrics metrics = calculate_optimal_text_size(
			context->text,
			context->font,
			context->text_box_width,
			context->text_box_height,
			context->min_font_size,
			context->max_font_size,
			context->bold,
			context->italic
		);
		
		context->calculated_font_size = metrics.font_size;
		bfree(context->wrapped_text);
		context->wrapped_text = metrics.wrapped_text;
	} else {
		// Use standard font size
		context->calculated_font_size = context->size;
		bfree(context->wrapped_text);
		context->wrapped_text = bstrdup(context->text);
	}
	
	// Render text
#ifdef _WIN32
	render_text_gdiplus(context);
#else
	// Fallback rendering for non-Windows
	obs_log(LOG_WARNING, "GDI+ rendering only available on Windows");
	// Set default dimensions to prevent crashes
	if (context->use_auto_size) {
		context->cx = context->text_box_width;
		context->cy = context->text_box_height;
	} else {
		// Estimate dimensions based on text length
		size_t text_len = strlen(context->text ? context->text : "");
		context->cx = (uint32_t)(text_len * context->size / 2);
		context->cy = context->size;
	}
	// Clear texture since we can't render on non-Windows yet
	if (context->tex) {
		gs_texture_destroy(context->tex);
		context->tex = NULL;
	}
#endif
}

void text_source_render(void *data, gs_effect_t *effect)
{
	struct text_source *context = data;
	if (!context->tex) return;
	
	gs_effect_set_texture(gs_effect_get_param_by_name(effect, "image"), context->tex);
	gs_draw_sprite(context->tex, 0, context->cx, context->cy);
}

uint32_t text_source_get_width(void *data)
{
	struct text_source *context = data;
	return context->cx;
}

uint32_t text_source_get_height(void *data)
{
	struct text_source *context = data;
	return context->cy;
}

obs_properties_t *text_source_properties(void *data)
{
	UNUSED_PARAMETER(data);
	
	obs_properties_t *props = obs_properties_create();
	
	// Text input
	obs_properties_add_text(props, "text", obs_module_text("Text"), OBS_TEXT_MULTILINE);
	
	// Font selection
	obs_properties_add_font(props, "font", obs_module_text("Font"));
	
	// Font size (used when auto-size is off)
	obs_properties_add_int(props, "size", obs_module_text("FontSize"), 1, 1000, 1);
	
	// Color and opacity
	obs_properties_add_color(props, "color", obs_module_text("Color"));
	obs_properties_add_int_slider(props, "opacity", obs_module_text("Opacity"), 0, 100, 1);
	
	// Font style
	obs_properties_add_bool(props, "bold", obs_module_text("Bold"));
	obs_properties_add_bool(props, "italic", obs_module_text("Italic"));
	obs_properties_add_bool(props, "underline", obs_module_text("Underline"));
	obs_properties_add_bool(props, "strikethrough", obs_module_text("Strikethrough"));
	
	// Rendering options
	obs_properties_add_bool(props, "antialiasing", obs_module_text("Antialiasing"));
	obs_properties_add_bool(props, "vertical", obs_module_text("Vertical"));
	
	// Outline
	obs_properties_add_bool(props, "outline", obs_module_text("Outline"));
	obs_properties_add_int(props, "outline_size", obs_module_text("OutlineSize"), 1, 20, 1);
	obs_properties_add_color(props, "outline_color", obs_module_text("OutlineColor"));
	obs_properties_add_int_slider(props, "outline_opacity", obs_module_text("OutlineOpacity"), 0, 100, 1);
	
	// Alignment
	obs_property_t *align = obs_properties_add_list(props, "align", obs_module_text("Alignment"),
		OBS_COMBO_TYPE_LIST, OBS_COMBO_FORMAT_INT);
	obs_property_list_add_int(align, obs_module_text("Left"), 0);
	obs_property_list_add_int(align, obs_module_text("Center"), 1);
	obs_property_list_add_int(align, obs_module_text("Right"), 2);
	
	obs_property_t *valign = obs_properties_add_list(props, "valign", obs_module_text("VerticalAlignment"),
		OBS_COMBO_TYPE_LIST, OBS_COMBO_FORMAT_INT);
	obs_property_list_add_int(valign, obs_module_text("Top"), 0);
	obs_property_list_add_int(valign, obs_module_text("Center"), 1);
	obs_property_list_add_int(valign, obs_module_text("Bottom"), 2);
	
	// Chat log mode
	obs_properties_add_bool(props, "chatlog_mode", obs_module_text("ChatLogMode"));
	obs_properties_add_int(props, "chatlog_lines", obs_module_text("ChatLogLines"), 1, 100, 1);
	
	// NEW: Auto-size section
	obs_properties_add_text(props, "auto_size_separator", "--- Auto-Sizing ---", OBS_TEXT_INFO);
	obs_properties_add_bool(props, "use_auto_size", obs_module_text("UseAutoSize"));
	obs_properties_add_int(props, "text_box_width", obs_module_text("TextBoxWidth"), 1, 10000, 1);
	obs_properties_add_int(props, "text_box_height", obs_module_text("TextBoxHeight"), 1, 10000, 1);
	obs_properties_add_int(props, "min_font_size", obs_module_text("MinFontSize"), 1, 1000, 1);
	obs_properties_add_int(props, "max_font_size", obs_module_text("MaxFontSize"), 1, 1000, 1);
	
	return props;
}

#ifdef _WIN32
void free_gdiplus_objects(struct text_source *context)
{
	if (context->outline_pen) {
		delete context->outline_pen;
		context->outline_pen = NULL;
	}
	if (context->brush) {
		delete context->brush;
		context->brush = NULL;
	}
	if (context->font_obj) {
		delete context->font_obj;
		context->font_obj = NULL;
	}
	if (context->graphics) {
		delete context->graphics;
		context->graphics = NULL;
	}
	if (context->bitmap) {
		delete context->bitmap;
		context->bitmap = NULL;
	}
}

void render_text_gdiplus(struct text_source *context)
{
	if (!context->text || !*context->text) {
		context->cx = 0;
		context->cy = 0;
		if (context->tex) {
			gs_texture_destroy(context->tex);
			context->tex = NULL;
		}
		return;
	}
	
	free_gdiplus_objects(context);
	
	// Determine dimensions
	uint32_t width, height;
	if (context->use_auto_size) {
		width = context->text_box_width;
		height = context->text_box_height;
	} else {
		// Measure text to determine size
		measure_text(context->text, context->font, context->size, 
			context->bold, context->italic, &width, &height);
		width += context->outline ? context->outline_size * 2 : 0;
		height += context->outline ? context->outline_size * 2 : 0;
	}
	
	if (width == 0) width = 1;
	if (height == 0) height = 1;
	
	// Create bitmap
	context->bitmap = new Gdiplus::Bitmap(width, height, Gdiplus::PixelFormat32bppARGB);
	context->graphics = new Gdiplus::Graphics(context->bitmap);
	
	if (context->antialiasing) {
		context->graphics->SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAlias);
		context->graphics->SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
	} else {
		context->graphics->SetTextRenderingHint(Gdiplus::TextRenderingHintSystemDefault);
		context->graphics->SetSmoothingMode(Gdiplus::SmoothingModeNone);
	}
	
	// Create font
	const char *font_family_name = context->font ? context->font : "Arial";
	int len = MultiByteToWideChar(CP_UTF8, 0, font_family_name, -1, NULL, 0);
	wchar_t *wfont_name = (wchar_t *)malloc(len * sizeof(wchar_t));
	MultiByteToWideChar(CP_UTF8, 0, font_family_name, -1, wfont_name, len);
	
	Gdiplus::FontFamily font_family(wfont_name);
	if (font_family.GetLastStatus() != Gdiplus::Ok) {
		font_family = Gdiplus::FontFamily(L"Arial");
	}
	free(wfont_name);
	
	Gdiplus::FontStyle style = Gdiplus::FontStyleRegular;
	if (context->bold) style = (Gdiplus::FontStyle)(style | Gdiplus::FontStyleBold);
	if (context->italic) style = (Gdiplus::FontStyle)(style | Gdiplus::FontStyleItalic);
	if (context->underline) style = (Gdiplus::FontStyle)(style | Gdiplus::FontStyleUnderline);
	if (context->strikethrough) style = (Gdiplus::FontStyle)(style | Gdiplus::FontStyleStrikeout);
	
	context->font_obj = new Gdiplus::Font(&font_family, (Gdiplus::REAL)context->calculated_font_size, style, Gdiplus::UnitPixel);
	
	// Create brush
	uint32_t color = context->color;
	uint8_t r = (color >> 16) & 0xFF;
	uint8_t g = (color >> 8) & 0xFF;
	uint8_t b = color & 0xFF;
	uint8_t a = (uint8_t)((context->opacity * 255) / 100);
	context->brush = new Gdiplus::SolidBrush(Gdiplus::Color(a, r, g, b));
	
	// Create outline pen if needed
	if (context->outline) {
		uint32_t outline_color = context->outline_color;
		uint8_t or = (outline_color >> 16) & 0xFF;
		uint8_t og = (outline_color >> 8) & 0xFF;
		uint8_t ob = outline_color & 0xFF;
		uint8_t oa = (uint8_t)((context->outline_opacity * 255) / 100);
		context->outline_pen = new Gdiplus::Pen(Gdiplus::Color(oa, or, og, ob), (Gdiplus::REAL)context->outline_size);
		context->outline_pen->SetLineJoin(Gdiplus::LineJoinRound);
	}
	
	// Convert text to wide string
	const char *text_to_render = context->wrapped_text ? context->wrapped_text : context->text;
	len = MultiByteToWideChar(CP_UTF8, 0, text_to_render, -1, NULL, 0);
	wchar_t *wtext = (wchar_t *)malloc(len * sizeof(wchar_t));
	MultiByteToWideChar(CP_UTF8, 0, text_to_render, -1, wtext, len);
	
	// Set up string format
	Gdiplus::StringFormat format(Gdiplus::StringFormat::GenericTypographic());
	format.SetFormatFlags(format.GetFormatFlags() | Gdiplus::StringFormatFlagsMeasureTrailingSpaces);
	
	// Alignment
	switch (context->alignment) {
	case 0: // Left
		format.SetAlignment(Gdiplus::StringAlignmentNear);
		break;
	case 1: // Center
		format.SetAlignment(Gdiplus::StringAlignmentCenter);
		break;
	case 2: // Right
		format.SetAlignment(Gdiplus::StringAlignmentFar);
		break;
	}
	
	switch (context->valign) {
	case 0: // Top
		format.SetLineAlignment(Gdiplus::StringAlignmentNear);
		break;
	case 1: // Center
		format.SetLineAlignment(Gdiplus::StringAlignmentCenter);
		break;
	case 2: // Bottom
		format.SetLineAlignment(Gdiplus::StringAlignmentFar);
		break;
	}
	
	// Draw outline if enabled
	if (context->outline && context->outline_pen) {
		Gdiplus::GraphicsPath path;
		Gdiplus::RectF layout_rect(0, 0, (Gdiplus::REAL)width, (Gdiplus::REAL)height);
		path.AddString(wtext, -1, &font_family, style, (Gdiplus::REAL)context->calculated_font_size,
			layout_rect, &format);
		context->graphics->DrawPath(context->outline_pen, &path);
	}
	
	// Draw text
	Gdiplus::RectF layout_rect(0, 0, (Gdiplus::REAL)width, (Gdiplus::REAL)height);
	context->graphics->DrawString(wtext, -1, context->font_obj, layout_rect, &format, context->brush);
	
	free(wtext);
	
	// Get bitmap data
	Gdiplus::BitmapData bitmap_data;
	Gdiplus::Rect rect(0, 0, width, height);
	context->bitmap->LockBits(&rect, Gdiplus::ImageLockModeRead, Gdiplus::PixelFormat32bppARGB, &bitmap_data);
	
	// Create OBS texture
	if (context->tex) {
		gs_texture_destroy(context->tex);
	}
	context->tex = gs_texture_create(width, height, GS_BGRA, 1, 
		(const uint8_t **)&bitmap_data.Scan0, 0);
	
	context->bitmap->UnlockBits(&bitmap_data);
	
	context->cx = width;
	context->cy = height;
}
#endif

