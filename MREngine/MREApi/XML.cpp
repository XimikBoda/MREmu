#include "XML.h"
#include "../AppContext.h"
#include "../App.h"
#include "../Log.h"
#include <expat.h>
#include <vmxml.h>
#include <memory.h>
#include <stack>

static std::string last_error = "";

class StringEmu {
    char* str_emu = 0;
public:
    StringEmu(const char* str, size_t len) {
        str_emu = (char*)Memory::shared_malloc(len + 1);
        if (str_emu) {
            memcpy(str_emu, str, len);
            str_emu[len] = '\0';
        }
    }

    StringEmu(const std::string& str) : StringEmu(str.data(), str.size()) {}

    char* get() {
        return str_emu;
    }

    ~StringEmu() {
        if (str_emu)
            Memory::shared_free(str_emu);
    }
};

VMINT vm_xml_new_parser(VM_XML_PARSER_STRUCT* parser) {
	if (!parser)
		return VM_XML_RESULT_FAIL;

    memset(parser, 0, sizeof(VM_XML_PARSER_STRUCT));
    return VM_XML_RESULT_OK;
}

void vm_xml_set_doctype_handlers(
    VM_XML_PARSER_STRUCT* parser,
    XML_start_doctype_hdlr start_hdlr,
    XML_end_doctype_hdlr end_hdlr) 
{
    if (!parser)
        return;

    parser->start_doctype_hdlr = start_hdlr;
    parser->end_doctype_hdlr = end_hdlr;
}

void vm_xml_set_element_handlers(
    VM_XML_PARSER_STRUCT* parser,
    XML_start_elem_hdlr start_hdlr,
    XML_end_elem_hdlr end_hdlr) 
{
    if (!parser)
        return;

    parser->start_elem_hdlr = start_hdlr;
    parser->end_elem_hdlr = end_hdlr;
}

void vm_xml_set_data_handler(VM_XML_PARSER_STRUCT* parser, XML_data_hdlr data_hdlr) {
    if (!parser)
        return;

    parser->data_hdlr = data_hdlr;
}

VMINT vm_xml_parse(VM_XML_PARSER_STRUCT* parser, const VMCHAR* xmlsource, VMINT length) {
    if (!parser || !xmlsource)
        return VM_XML_RESULT_FAIL;

    if (!length) {
        spdlog::error("vm_xml_parse don`t support path for now ({})", xmlsource);
        return VM_XML_RESULT_FAIL;
    }

    struct UD {
        VM_XML_PARSER_STRUCT* parser;
        std::stack<std::string> elements;
    };

    UD ud = { parser };

    XML_Memory_Handling_Suite xml_mem =
    {
        [](size_t size) {return Memory::shared_malloc(size); },
        [](void* ptr, size_t size) {return Memory::shared_realloc(ptr, size); },
        [](void* ptr) {return Memory::shared_free(ptr); },
    };

    auto xml_parser = XML_ParserCreate_MM(NULL, &xml_mem, NULL);
    if (!xml_parser)
        return VM_XML_RESULT_FAIL;

    auto start_doctype_hdlr = [](void* userData, const XML_Char* doctypeName,
        const XML_Char* sysid, const XML_Char* pubid, int has_internal_subset) 
        {
            UD* ud = (UD*)userData;
            if (ud->parser->start_doctype_hdlr) {
                auto app = AppContext::get_executing_app();

                if (!app->is_native()) {
                    uint32_t* ptrs_emu = (uint32_t*)Memory::shared_malloc(2 * sizeof(uint32_t));

                    if (!ptrs_emu)
                        return;

                    ptrs_emu[0] = (uint32_t)ADDRESS_TO_EMU((void*)sysid);
                    ptrs_emu[1] = (uint32_t)ADDRESS_TO_EMU((void*)pubid);

                    app->run<true>(ud->parser->start_doctype_hdlr, nullptr, doctypeName, 
                        (const VMCHAR**)&ptrs_emu[0], (const VMCHAR**)&ptrs_emu[1], 
                        has_internal_subset, VM_XML_NO_ERROR);

                    Memory::shared_free(ptrs_emu);
                }
                else
                    app->run<true>(ud->parser->start_doctype_hdlr, nullptr, doctypeName, &sysid, &pubid, has_internal_subset, VM_XML_NO_ERROR);

            }
        };

    auto end_doctype_hdlr = [](void* userData) 
        {
            UD* ud = (UD*)userData;
            if (ud->parser->end_doctype_hdlr) {
                auto app = AppContext::get_executing_app();

                app->run<true>(ud->parser->end_doctype_hdlr, nullptr, VM_XML_NO_ERROR);
            }
        };

    auto start_elem_hdlr = [](void* userData, const XML_Char* name, const XML_Char** atts) 
        {
            UD* ud = (UD*)userData;
            ud->elements.push(name);

            if (ud->parser->start_elem_hdlr) {
                auto app = AppContext::get_executing_app();

                uint32_t* atts_emu = nullptr;
				if (!app->is_native()) {
					int atts_count = 0;
					for (atts_count = 0; atts[atts_count]; ++atts_count);
					atts_count++;

                    int alloc_count = std::max(atts_count, 8);
					atts_emu = (uint32_t*)Memory::shared_malloc(alloc_count * 4);

                    if (!atts_emu)
                        return;

                    memset(atts_emu, 0, alloc_count * 4);

					for (int i = 0; i < atts_count; ++i)
						atts_emu[i] = (uint32_t)ADDRESS_TO_EMU((void*)atts[i]);

					atts = (const XML_Char**)atts_emu;
				}

                app->run<true>(ud->parser->start_elem_hdlr, nullptr, name, atts, VM_XML_NO_ERROR);

                if (atts_emu) {
                    Memory::shared_free(atts_emu);
                }
            }
        };

    auto end_elem_hdlr = [](void* userData, const XML_Char* name) 
        {
            UD* ud = (UD*)userData;
            ud->elements.pop();

            if (ud->parser->end_elem_hdlr) {
                auto app = AppContext::get_executing_app();

                app->run<true>(ud->parser->end_elem_hdlr, nullptr, name, VM_XML_NO_ERROR);
            }
        };

    auto data_hdlr = [](void* userData, const XML_Char* s, int len) 
        {
            UD* ud = (UD*)userData;
            if (ud->parser->data_hdlr) {
                auto app = AppContext::get_executing_app();

                app->run<true>(ud->parser->data_hdlr, nullptr, StringEmu(ud->elements.top()).get(), StringEmu(s, len).get(), len, VM_XML_NO_ERROR);
            }
        };

    XML_SetDoctypeDeclHandler(xml_parser, start_doctype_hdlr, end_doctype_hdlr);
    XML_SetElementHandler(xml_parser, start_elem_hdlr, end_elem_hdlr);
    XML_SetCharacterDataHandler(xml_parser, data_hdlr);
    XML_SetUserData(xml_parser, &ud);

    auto status = XML_Parse(xml_parser, xmlsource, length, true);

    if (status == XML_STATUS_ERROR) {
        XML_Error err = XML_GetErrorCode(xml_parser);
        last_error = XML_ErrorString(err);
        XML_ParserFree(xml_parser);

        switch (err) {
        case XML_ERROR_NONE:
            return VM_XML_RESULT_OK;
        case XML_ERROR_NO_MEMORY:
            return VM_XML_RESULT_OUT_OF_MEMORY;
        case XML_ERROR_UNKNOWN_ENCODING:
        case XML_ERROR_INCORRECT_ENCODING:
        case XML_ERROR_INVALID_TOKEN:
            return VM_XML_RESULT_ENCODING_ERROR;
        default:
            return VM_XML_RESULT_FAIL;
        }
    }

    XML_ParserFree(xml_parser);
    return VM_XML_RESULT_OK;
}

VMCHAR* vm_xml_get_error(void) {
    auto str = last_error;
    last_error = "";
    return (VMCHAR*)StringEmu(str).get(); //TODO
}