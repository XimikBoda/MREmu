add_library(lzma 
	LzmaDec.c LzmaDec.h 
	7zTypes.h 
	Precomp.h
	Compiler.h
)

target_include_directories(lzma PUBLIC ".")