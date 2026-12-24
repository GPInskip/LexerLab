#pragma once
#include "include.hpp"

struct SemanticError
{
	size_type line = 0;      
	size_type column = 0;
	IString message;        
};
