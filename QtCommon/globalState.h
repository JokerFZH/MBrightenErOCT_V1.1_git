#pragma once

#ifndef  __GLOBAL_STATE_H__
#define __GLOBAL_STATE_H__


enum OCTFocus
{
	init = 0,
};

class globalState
{

public:
	static OCTFocus g_OCTFocusState;
};

#endif // ! __GLOBAL_STATE_H__