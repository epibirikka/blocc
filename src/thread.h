// functions for threads because of awful declaration order

#include "interpreter.h"
#include "sprite.h"

void blocc_thread_init(Thread* thread, ThreadRelate* relate);
void blocc_thread_step(Project* project, Sprite* sprite, Thread* thread);
