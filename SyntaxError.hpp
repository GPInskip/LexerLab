#pragma once
#include "include.hpp"

struct SyntaxError
{
	size_type line = 0;     
	size_type column = 0;
	IString expected;        
	IString found;           
	IString message;
	IString recovery;       
};
