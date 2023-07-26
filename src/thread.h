// functions for threads because of awful declaration order

#include "interpreter.h"
#include "sprite.h"
#include "project.h"

void blocc_thread_init(Thread* thread);
void blocc_thread_step(Project* project, Sprite* sprite, Thread* thread);
