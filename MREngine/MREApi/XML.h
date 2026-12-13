#pragma once
#include <vmxml.h>
#include "../Memory.h"

struct VM_XML_PARSER_STRUCT_EMU {
	uint32_t start_doctype_hdlr;
	uint32_t end_doctype_hdlr;
	uint32_t start_elem_hdlr;
	uint32_t end_elem_hdlr;
	uint32_t data_hdlr;
};

class XML_ParcerBridge {
	VM_XML_PARSER_STRUCT_EMU *parser = 0;
	VM_XML_PARSER_STRUCT parser_host = {};

public:
	XML_ParcerBridge(VM_XML_PARSER_STRUCT_EMU* parser) {
		this->parser = parser;
		if (parser) {
			parser_host.start_doctype_hdlr = (XML_start_doctype_hdlr)ADDRESS_FROM_EMU(parser->start_doctype_hdlr);
			parser_host.end_doctype_hdlr = (XML_end_doctype_hdlr)ADDRESS_FROM_EMU(parser->end_doctype_hdlr);
			parser_host.start_elem_hdlr = (XML_start_elem_hdlr)ADDRESS_FROM_EMU(parser->start_elem_hdlr);
			parser_host.end_elem_hdlr = (XML_end_elem_hdlr)ADDRESS_FROM_EMU(parser->end_elem_hdlr);
			parser_host.data_hdlr = (XML_data_hdlr)ADDRESS_FROM_EMU(parser->data_hdlr);
		}
	}

	VM_XML_PARSER_STRUCT* get() {
		return parser ? &parser_host : nullptr;
	}

	~XML_ParcerBridge() {
		if (parser) {
			parser->start_doctype_hdlr = ADDRESS_TO_EMU((void*)parser_host.start_doctype_hdlr);
			parser->end_doctype_hdlr = ADDRESS_TO_EMU((void*)parser_host.end_doctype_hdlr);
			parser->start_elem_hdlr = ADDRESS_TO_EMU((void*)parser_host.start_elem_hdlr);
			parser->end_elem_hdlr = ADDRESS_TO_EMU((void*)parser_host.end_elem_hdlr);
			parser->data_hdlr = ADDRESS_TO_EMU((void*)parser_host.data_hdlr);
		}
	}
};