#pragma once
#include "include.hpp"

struct LexError
{
	size_type line = 0;
	size_type column = 0;
	IString fragment;   
	IString message;    
};
