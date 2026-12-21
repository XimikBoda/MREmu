#include "Graphic.h"
#include "../AppContext.h"
#include <vmgraph_fix.h>
#include <vmgfxold.h>

void vm_graphic_lock(void) {
	MREApi::AppGraphic& gr = AppContext::get_executing_app_graphic();
	
	if (gr.old_layer == -1 && !gr.old_layer_inited) {
		int w = vm_graphic_get_screen_width();
		int h = vm_graphic_get_screen_height();

		gr.old_layer = vm_graphic_create_layer(0, 0, w, h, -1);

		vm_graphic_set_clip(0, 0, w, h);
	}
}

void vm_graphic_unlock(void) {
	MREApi::AppGraphic& gr = AppContext::get_executing_app_graphic();

	if (gr.old_layer != -1) {
		vm_graphic_flush_layer(&gr.old_layer, 1);

		if (!gr.old_layer_inited) {
			vm_graphic_delete_layer(gr.old_layer);
			gr.old_layer = -1;
		}
	}
}

VMUINT8* vm_graphic_get_buffer(void) {
	MREApi::AppGraphic& gr = AppContext::get_executing_app_graphic();

	if (gr.old_layer != -1)
		return vm_graphic_get_layer_buffer(gr.old_layer);
	else
		return 0;
}

void vm_graphic_flush_buffer(void) {
	MREApi::AppGraphic& gr = AppContext::get_executing_app_graphic();

	if (gr.old_layer != -1) {
		vm_graphic_flush_layer(&gr.old_layer, 1);
	}
}

void vm_initialize_screen_buffer(void) {
	MREApi::AppGraphic& gr = AppContext::get_executing_app_graphic();

	int w = vm_graphic_get_screen_width();
	int h = vm_graphic_get_screen_height();

	if (gr.old_layer == -1 && !gr.old_layer_inited) {
		gr.old_layer = vm_graphic_create_layer(0, 0, w, h, -1);

		if (gr.old_layer != -1)
			gr.old_layer_inited = true;
	}

	vm_graphic_set_clip(0, 0, w, h);
}

void vm_finalize_screen_buffer(void) {
	MREApi::AppGraphic& gr = AppContext::get_executing_app_graphic();

	if (gr.old_layer_inited) {
		if (gr.old_layer != -1) {
			vm_graphic_delete_layer(gr.old_layer);
			gr.old_layer = -1;
		}

		gr.old_layer_inited = false;
	}
}

//VMINT vm_graphic_draw_gif(VMUINT8* gif, VMINT gif_len, VMINT x, VMINT y, VMINT width, VMINT height, VMINT frame_index);

//VMINT vm_graphic_bitblt(VMINT resid, int x, int y);

void vm_graphic_drawtext(VMINT x, VMINT y, VMWSTR s, VMINT32 length, VMINT color) {
	MREApi::AppGraphic& gr = AppContext::get_executing_app_graphic();

	VMUINT8* disp_buf = 0;

	if (gr.old_layer != -1)
		disp_buf = vm_graphic_get_layer_buffer(gr.old_layer);
	else if(gr.layers.size())
		disp_buf = (VMUINT8*)gr.layers[0].buf;

	vm_graphic_textout(disp_buf, x, y, s, length, color);
}

void vm_graphic_setpixel(VMINT x, VMINT y, VMINT color) {
	MREApi::AppGraphic& gr = AppContext::get_executing_app_graphic();

	VMUINT8* disp_buf = 0;

	if (gr.old_layer != -1)
		disp_buf = vm_graphic_get_layer_buffer(gr.old_layer);
	else if (gr.layers.size())
		disp_buf = (VMUINT8*)gr.layers[0].buf;

	vm_graphic_set_pixel(disp_buf, x, y, color);
}

void vm_graphic_drawline(VMINT x0, VMINT y0, VMINT x1, VMINT y1, VMINT color) {
	MREApi::AppGraphic& gr = AppContext::get_executing_app_graphic();

	VMUINT8* disp_buf = 0;

	if (gr.old_layer != -1)
		disp_buf = vm_graphic_get_layer_buffer(gr.old_layer);
	else if (gr.layers.size())
		disp_buf = (VMUINT8*)gr.layers[0].buf;

	vm_graphic_line(disp_buf, x0, y0, x1, y0, color);
}

void vm_graphic_drawrect(VMINT x, VMINT y, VMINT width, VMINT height, VMINT color) {
	MREApi::AppGraphic& gr = AppContext::get_executing_app_graphic();

	VMUINT8* disp_buf = 0;

	if (gr.old_layer != -1)
		disp_buf = vm_graphic_get_layer_buffer(gr.old_layer);
	else if (gr.layers.size())
		disp_buf = (VMUINT8*)gr.layers[0].buf;

	vm_graphic_rect(disp_buf, x, y, width, height, color);
}

void vm_graphic_fillrect(VMINT x, VMINT y, int width, int height, int color) {
	MREApi::AppGraphic& gr = AppContext::get_executing_app_graphic();

	VMUINT8* disp_buf = 0;

	if (gr.old_layer != -1)
		disp_buf = vm_graphic_get_layer_buffer(gr.old_layer);
	else if (gr.layers.size())
		disp_buf = (VMUINT8*)gr.layers[0].buf;

	vm_graphic_fill_rect(disp_buf, x, y, width, height, color, color);
}

void vm_dd_initialize_clip_rect(void) {
	int w = vm_graphic_get_screen_width();
	int h = vm_graphic_get_screen_height();

	vm_graphic_set_clip(0, 0, w, h);
}

void vm_dd_set_clip(VMINT x, VMINT y, VMINT width, VMINT height) {
	vm_graphic_set_clip(x, y, x + width - 1, y + height - 1);
}

void vm_dd_reset_clip(void) {
	vm_dd_initialize_clip_rect();
}

//void vm_dd_blt_all_cutting_frames(VMBYTE *buf, VMBYTE *source_surface, VMINT x_num, VMINT y_num, VMINT width, VMINT height);

//void vm_dd_img_flood(VMBYTE *buf, VMINT x_dst, VMINT y_dst,VMBYTE *source_surface,  VMINT width, VMINT height, VMINT frame_index);

//void vm_dd_copy(VMBYTE *buf, VMINT x_dest, VMINT y_dest, VMBYTE *source_surface,  VMINT x_src, VMINT y_src, VMINT width, VMINT height, VMINT frame_index, VMINT direction);

//void vm_dd_flood_4_regional(VMBYTE *buf, VMINT x_dst, VMINT y_dst,VMBYTE *source_surface, VMINT width, VMINT height, VMINT frame_index);

VMUINT8* vm_dd_load_image(VMUINT8* img, VMINT img_len) {
	return (VMUINT8*)vm_graphic_load_image_FIX(img, img_len);
}

struct frame_prop* vm_dd_get_img_property(VMUINT8* img, VMUINT8 frame_index) {
	return vm_graphic_get_img_property_FIX(img, frame_index);
}

VMINT vm_dd_get_frame_number(VMUINT8* img) {
	return vm_graphic_get_frame_number_FIX(img);
}

void vm_dd_clean(VMUINT8* buf, VMUINT16 color16) {
	vm_graphic_fill_rect(buf, 0, 0, 1000, 1000, color16, color16);
}

void vm_dd_active_layer(VMINT handle) {
	vm_graphic_active_layer(handle);
}

void vm_graph_drawtext(VMINT x, VMINT y, VMWSTR s, VMINT32 length, VMUINT16 color) {
	MREApi::AppGraphic& gr = AppContext::get_executing_app_graphic();

	VMUINT8* disp_buf = 0;

	if (gr.old_layer != -1)
		disp_buf = vm_graphic_get_layer_buffer(gr.old_layer);
	else if (gr.layers.size())
		disp_buf = (VMUINT8*)gr.layers[0].buf;

	vm_graphic_textout(disp_buf, x, y, s, length, color);
}

void vm_graph_release_surface(VMUINT8* off_surface) {
	vm_graphic_release_canvas_FIX(off_surface);
}

VMUINT8* vm_graph_create_custom_buf(VMINT width, VMINT height) {
	return (VMUINT8*)vm_graphic_create_canvas_FIX(width, height);
}

void vm_graph_delete_custom_buf(VMUINT8* off_surface) {
	vm_graphic_release_canvas_FIX(off_surface);
}

void vm_graph_move(VMBYTE* screen_buf, VMINT x_dest, VMINT y_dest, VMBYTE* custom_buf, VMINT x_src, VMINT y_src, VMINT width, VMINT height) {
	vm_graphic_blt(screen_buf, x_dest, y_dest, custom_buf, x_src, y_src, width, height, 1);
}
