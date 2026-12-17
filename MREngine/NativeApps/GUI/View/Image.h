#pragma once
#include "View.h"
#include <string>
#include <vmgraph.h>
#include <vmgraph_fix.h>

namespace GUI::View {
	class Image : public View {
	public:
		VMINT_CANVAS img = 0;
		std::vector<uint8_t> img_vec;
		bool vec = false;

		Image(VMINT_CANVAS img, int w, int h) {
			this->img = img;
			this->w = w, this->h = h;
		}

		Image(std::vector<uint8_t> img_vec, int w, int h) {
			this->img_vec = img_vec;
			this->w = w, this->h = h;
			vec = true;
		}

		void update_size() override {}

		void draw(const Layer& layer, bool focused) override {
			if (focused)
				draw_focused(layer);
			if (vec)
				vm_graphic_blt(layer.buf, rb.x, rb.y, (VMBYTE*)img_vec.data(), 0, 0, w, h, 1);
			else if (img)
				vm_graphic_blt(layer.buf, rb.x, rb.y, (VMBYTE*)img, 0, 0, w, h, 1);
		};

		~Image() {
			if (!vec)
				vm_graphic_release_canvas_FIX(img);
		}
	};
}