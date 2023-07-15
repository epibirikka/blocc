#include "interpreter.h"

#include "data.h"
#include "interpreter.h"
#include "term.h"
#include "variable.h"
#include "sprite.h"
#include <stdio.h>

#include <GLFW/glfw3.h>
#include <stdlib.h>

void start_expression(Thread* thread, ExpressionSequence* expression, Variable* return_data);

void blocc_thread_init(Thread* thread, ThreadRelate* relate)
{
	if (thread == NULL)
		return;

	if (relate == NULL)
		fprintf(stderr, "threadrelate sent is NULL\n");

	for (int j=0; j<THREAD_DEPTH_LIMIT; ++j)
	{
		thread->origin_stack[j] = NULL;
		thread->origin_stack_index[j] = 0;
	}

	thread->relate = relate;
	thread->retired = TRUE;
	thread->path = NULL;
	thread->read_index = 0;
	thread->stack_current = 0;
}

BlockInput* get_input(Block* block, int index)
{
	if (index < 0 || index >= block->inputs_size)
	{
		return NULL;
	}

	return &block->inputs[index];
}

void thread_do_code(Sprite* sprite, Thread* thread, Block* block, bool *can_faststep);
void thread_release(Thread* thread, bool *can_faststep);

void blocc_thread_step(Sprite* sprite, Thread* thread)
{
	if (thread == NULL || thread->path == NULL || thread->retired)
		return;
	
	bool faststep = TRUE;

	do
	{
		if (thread->read_index >= thread->path->sequence_size)
		{
			if (thread->stack_current > 0)
			{
				thread_release(thread, &faststep);

				if (thread->path == NULL || thread->read_index >= thread->path->sequence_size)
				{
					thread->retired = TRUE;
					return;
				}
			}
			else
			{
				thread->retired = TRUE;
				return;
			}
		}

		Block* block = thread->path->sequence[thread->read_index];
		thread_do_code(sprite, thread, block, &faststep);
	} while(faststep);
}

void thread_jump(Thread* thread, ScriptPath* path)
{
	if (thread == NULL)
		return;

	if (path == NULL)
		return;

	if (thread->stack_current >= THREAD_DEPTH_LIMIT)
	{
		fprintf(stderr, "%s attempted to jump to path %p", TERM_ERROR("thread stack overflow"), path);
		return;
	}

	thread->origin_stack[thread->stack_current] = thread->path;
	thread->origin_stack_index[thread->stack_current] = thread->read_index;
	thread->read_index = 0;
	thread->path = path;
	thread->stack_current++;
}

void thread_release(Thread* thread, bool* can_faststep)
{
	if (thread->stack_current <= 0)
	{
		fprintf(stderr, "%s", TERM_ERROR("thread stack empty"));
		return;
	}

	Block* current_previous_stack_block = thread->origin_stack[thread->stack_current-1]->sequence[thread->origin_stack_index[thread->stack_current - 1]];

	if (current_previous_stack_block != NULL)
	{
		// some blocks require the stack to be done all over again:
		//
		// repeat 10:
		// repeat until
		// forever

		bool start_over = FALSE;

		switch (current_previous_stack_block->opcode)
		{
			case OPCODE_CONTROL_REPEATUNTIL:
			{
				BlockInput* condition_exp = get_input(current_previous_stack_block, 0);
				ExpressionSequence* expression = condition_exp->expression;

				if (condition_exp == NULL || condition_exp->input_type != BLOCKINPUT_EXPRESSION || expression == NULL) break;

				Variable var = blocc_variable_new("");
				start_expression(thread, expression, &var);
				start_over = !blocc_variable_get_boolean(&var);

				if (start_over)
					(*can_faststep) = FALSE;

				break;
			}
			default: break;
		}

		if (start_over)
		{
			thread->read_index = 0;
			return;
		}
	}

	thread->stack_current--;
	thread->path = thread->origin_stack[thread->stack_current];
	thread->read_index = thread->origin_stack_index[thread->stack_current] + 1;
}

void thread_do_code(Sprite* sprite, Thread* thread, Block* block, bool* can_faststep)
{
	if (thread == NULL)
		return;

	if (block == NULL)
		return;
	
	// begin the list...

	if (thread->stack_current == 0)
		printf("realtime: %.3fs path: %p depth: %d | %s\n", thread->relate->timer, thread->path, thread->stack_current, debug_op(block->opcode));

	switch (block->opcode)
	{
		case OPCODE_LOOKS_SAY:
		{
			// printf("say\n");
			break;
		}
		case OPCODE_LOOKS_SAYFORSECS:
		{
			// name confusion

			BlockData* d = &block->specific;


			BlockInput* message_exp = get_input(block, 0);
			if (message_exp == NULL) break;

			if (message_exp->input_type == BLOCKINPUT_STATIC)
			{
				printf("%s[%s]%s -> %s%s%s\n", TERM_MODE("1"), sprite->name, TERM_MODE("0"), TERM_MODE("2"), blocc_variable_get_string_anyway(&message_exp->input_data, FALSE), TERM_MODE("0"));
			}
			else if (message_exp->input_type == BLOCKINPUT_EXPRESSION && message_exp->expression != NULL)
			{
				Variable tmp_say_exp;
				start_expression(thread, message_exp->expression, &tmp_say_exp);
				
				if (tmp_say_exp.string_length > 0)
				{
					char* tmp_char = malloc(sizeof(char) * tmp_say_exp.string_length+1);
					printf("%s[%s]%s -> %s%s%s\n", TERM_MODE("1"), sprite->name, TERM_MODE("0"), TERM_MODE("2"), tmp_char, TERM_MODE("0"));
					free(tmp_char);
				}
			}

			BlockInput* duration_exp = get_input(block, 1);
			if (duration_exp == NULL) break;

			break;
		}
		case OPCODE_CONTROL_WAITUNTIL:
		{
			break;
		}
		case OPCODE_CONTROL_REPEATUNTIL:
		{
			BlockInput* substack_inp = get_input(block, 1);

			if (substack_inp == NULL) break;
			if (substack_inp->input_type != BLOCKINPUT_SUBSTACK) break;

			thread_jump(thread, substack_inp->path_ref);
			return;
		}

		default: break;
	}

	thread->read_index++;
};

void start_expression(Thread* thread, ExpressionSequence* expression, Variable* return_data)
{
	if (thread == NULL)
		return;

	if (expression == NULL)
		return;

	ThreadRelate* relate = thread->relate;

	for (int i=0; i<expression->sequence_size; ++i)
	{
		printf("current expression: %i = %s\n", i, debug_op(expression->sequence[i]->opcode));

		Block* block = expression->sequence[i];
		Block* lastblock = i <= 0 ? NULL : expression->sequence[i-1];

		switch (block->opcode)
		{
			case OPCODE_OPERATOR_JOIN:
			{
				BlockInput* first_inp = get_input(block, 0);
				BlockInput* second_inp = get_input(block, 0);

				if (first_inp == NULL) break;
				if (second_inp == NULL) break;

				// TODO: later

				break;
			}
			case OPCODE_SENSING_USERNAME:
			{
				blocc_variable_set_string(return_data, thread->relate->username);
				break;
			}
			case OPCODE_SENSING_KEYOPTIONS:
			{
				if (block->specific.keyoption != NULL)
					blocc_variable_set_string(return_data, block->specific.keyoption);
				else
					blocc_variable_set_string(return_data, "");

				break;
			}
			case OPCODE_SENSING_KEYPRESSED:
			{
				if (relate->window == NULL)
				{
					blocc_variable_set_boolean(return_data, FALSE);
					break;
				}

				int glfw_key = lookup_glfw_key_from_block(blocc_variable_get_string_anyway(return_data, FALSE));
				int keystate = glfwGetKey(relate->window, glfw_key);

				blocc_variable_set_boolean(return_data, keystate);

				break;
			}
			
			default: break;
		}
	}
}
