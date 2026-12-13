#include "AppLoading.h"
#include "../../Logo.h"
#include "../../AppContext.h"
#include "../../AppManagerEvents.h"
#include <vmgraph_fix.h>
#include <vmmissing.h>
#include <vmio.h>
#include <vmpromng.h>
#include <memory>
#include <SFML/System/Sleep.hpp>

namespace NativeApps::Screen::AppLoading {
	bool vre = false;

	static void entry() {
		int s_w = vm_graphic_get_screen_width();
		int s_h = vm_graphic_get_screen_height();

		int screen_handle = vm_graphic_create_layer(0, 0, s_w, s_h, -1);
		auto screen_buffer = vm_graphic_get_layer_buffer(screen_handle);

		VMUINT8* img_prt = (VMUINT8*)(vre ? VREmu_png : MREmu_png); //TODO
		int img_size = vre ? VREmu_png_len : MREmu_png_len;
		int im_w = vre ? VREmu_png_w : MREmu_png_w;
		int im_h = vre ? VREmu_png_h : MREmu_png_h;

		int scale = s_w / im_w;
		if (scale < 1)
			scale = 1;

		im_w *= scale;
		im_h *= scale;

		int im_x = (s_w - im_w) / 2;
		int im_y = (s_h - im_h) / 2;

		auto im = vm_graphic_load_image_resized_FIX(img_prt, img_size, im_w, im_h);

		vm_graphic_fill_rect(screen_buffer, 0, 0, s_w, s_h, 0, 0);

		vm_graphic_blt(screen_buffer, im_x, im_y, (VMBYTE*)im, 0, 0, im_w, im_h, 1);
		{
			std::u16string text = u"Loading...";
			int text_w = vm_graphic_get_string_width((VMWCHAR*)text.c_str());
			int text_h = vm_graphic_get_string_height((VMWCHAR*)text.c_str());
			int text_x = (s_w - text_w) / 2;
			int text_y = im_y + im_h + text_h;
			vm_graphic_textout(screen_buffer, text_x, text_y, (VMWCHAR*)text.c_str(), text.length(), 0xFFFF);
		}
		{
			std::u16string text = u"Powered by:";
			int text_w = vm_graphic_get_string_width((VMWCHAR*)text.c_str());
			int text_h = vm_graphic_get_string_height((VMWCHAR*)text.c_str());
			int text_x = 0;
			int text_y = im_y - text_h - 2;
			vm_graphic_textout(screen_buffer, text_x, text_y, (VMWCHAR*)text.c_str(), text.length(), 0xFFFF);
		}

		vm_graphic_flush_layer(&screen_handle, 1);

		sf::sleep(sf::milliseconds(200));

		vm_exit_app();
	}

	void start(std::u8string name, bool vre_) {
		vre = vre_;
		AppContext::push_event(Event::launch{ Event::native_app{entry, name} }, true);
	}
}