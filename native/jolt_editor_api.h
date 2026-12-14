#pragma once
#include "core.h"
extern "C" bool novaJoltStart(const Scene*);
extern "C" void novaJoltStop();
extern "C" bool novaJoltStep(Scene*,float gravity,float friction,float bounce);
extern "C" bool novaJoltKick(unsigned,unsigned,float);
