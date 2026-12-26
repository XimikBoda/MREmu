#include <gtest/gtest.h>
#include <MREngine.h>
#include <AppContext.h>
#include <vmio.h>
#include <vmpromng.h>
#include <string>

static std::u16string TextInput_result;
static int TextInput_state;

static void type_and_confirm(std::u32string text) {
	for (char32_t c : text)
		AppContext::push_event(Event::input{ Event::unicode{ c } });

	AppContext::push_event(Event::input{ Event::keyboard{ VM_KEY_EVENT_DOWN, VM_KEY_OK } });
	AppContext::push_event(Event::input{ Event::keyboard{ VM_KEY_EVENT_UP, VM_KEY_OK } });
}

static void on_text(VMINT state, VMWSTR text) {
	TextInput_state = state;
	TextInput_result = (char16_t*)text;
	vm_exit_app();
}

TEST(TextInput, ControlCharactersAreNotText) {
	MREngine mrengine(false);

	auto entry = [] {
		EXPECT_EQ(vm_input_text3((VMWSTR)u"", 100, VM_INPUT_METHOD_TEXT, on_text), 0);
		type_and_confirm(U"a\rb\x1B\x7F\tc");
	};

	AppContext::push_event(Event::launch{ Event::native_app{entry, u8"TextInput"} });
	mrengine.appManager.start_local(true);

	EXPECT_EQ(TextInput_state, VM_INPUT_OK);
	EXPECT_EQ(TextInput_result, u"abc");
}

TEST(TextInput, NewLineIsText) {
	MREngine mrengine(false);

	auto entry = [] {
		EXPECT_EQ(vm_input_text3((VMWSTR)u"", 100, VM_INPUT_METHOD_TEXT, on_text), 0);
		type_and_confirm(U"a\nb");
	};

	AppContext::push_event(Event::launch{ Event::native_app{entry, u8"TextInput"} });
	mrengine.appManager.start_local(true);

	EXPECT_EQ(TextInput_state, VM_INPUT_OK);
	EXPECT_EQ(TextInput_result, u"a\nb");
}
