#include "interpreter.h"

#include "data.h"
#include "interpreter.h"
#include "term.h"
#include "variable.h"
#include "sprite.h"
#include <math.h>
#include <stdio.h>

#include <GLFW/glfw3.h>
#include <stdlib.h>
#include <string.h>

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
			case OPCODE_CONTROL_FOREVER:
				start_over = TRUE;
				(*can_faststep) = FALSE;
				break;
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

	// if (thread->stack_current == 0)
		// printf("realtime: %.3fs path: %p depth: %d | %s\n", thread->relate->timer, thread->path, thread->stack_current, debug_op(block->opcode));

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

			// look at this mess, could we get even more concise?
			if (message_exp->input_type == BLOCKINPUT_STATIC)
			{
				printf("%s[%s]%s -> %s%s%s\n", TERM_MODE("1"), sprite->name, TERM_MODE("0"), TERM_MODE("2"), blocc_variable_get_string_anyway(&message_exp->input_data, FALSE), TERM_MODE("0"));
			}
			else if (message_exp->input_type == BLOCKINPUT_EXPRESSION && message_exp->expression != NULL)
			{
				Variable tmp_say_exp = blocc_variable_new("");
				start_expression(thread, message_exp->expression, &tmp_say_exp);
				
				if (tmp_say_exp.string_length > 0)
				{
					long tmp_recommend = blocc_variable_recommend_size(&tmp_say_exp);
					char* tmp_char = malloc(sizeof(char) * tmp_say_exp.string_length+1);

					blocc_variable_get_string(&tmp_say_exp, tmp_char, tmp_recommend);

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
			exit(69);
			break;
		}
		case OPCODE_CONTROL_REPEATUNTIL:
		{
			BlockInput* substack_inp = get_input(block, 1);

			if (substack_inp == NULL || substack_inp->input_type != BLOCKINPUT_SUBSTACK) break;

			thread_jump(thread, substack_inp->path_ref);
			return;
		}
		case OPCODE_CONTROL_FOREVER:
		{
			BlockInput* substack_inp = get_input(block, 0);

			if (substack_inp == NULL || substack_inp->input_type != BLOCKINPUT_SUBSTACK) break;
			thread_jump(thread, substack_inp->path_ref);
			
			return;
		}
		case OPCODE_DATA_SETVARIABLETO:
		{
			BlockInput* assign_inp = get_input(block, 0);
			BlockData* d = &block->specific;
			
			if (assign_inp == NULL) break;
			if (d->set_variable == NULL) break;

			switch (assign_inp->input_type)
			{
				case BLOCKINPUT_EXPRESSION:
					start_expression(thread, assign_inp->expression, d->set_variable);
					break;
				case BLOCKINPUT_STATIC:
					blocc_variable_copy_data(&assign_inp->input_data, d->set_variable);
					break;
				default: break;
			}

			break;
		}

		default: break;
	}

	thread->read_index++;
};

bool number_is_floored(long double num)
{
	return fmodl(num, 1) == 0;
}

void start_expression(Thread* thread, ExpressionSequence* expression, Variable* return_data)
{
	if (thread == NULL)
		return;

	if (expression == NULL)
		return;

	if (return_data == NULL)
	{
		printf("return_data is null!!\n");
		return;
	}

	ThreadRelate* relate = thread->relate;

	for (int i=0; i<expression->sequence_size; ++i)
	{
		printf("current expression: %i = %s\n", i, debug_op(expression->sequence[i]->opcode));

		Block* block = expression->sequence[i];
		Block* lastblock = i <= 0 ? NULL : expression->sequence[i-1];

		Variable* assign_input_data = block->parent_input != NULL ? &block->parent_input->exp_data : return_data;
		// ^ a block's inputs can be all expressions so using return_variable as the only evaluator, isn't the only thing it needs

		switch (block->opcode)
		{
			case OPCODE_SENSING_USERNAME:
			{
				blocc_variable_set_string(assign_input_data, thread->relate->username);
				break;
			}
			case OPCODE_SENSING_KEYOPTIONS:
			{
				if (block->specific.keyoption != NULL)
					blocc_variable_set_string(assign_input_data, block->specific.keyoption);
				else
					blocc_variable_set_string(assign_input_data, "");

				break;
			}
			case OPCODE_SENSING_KEYPRESSED:
			{
				if (relate->window == NULL)
				{
					blocc_variable_set_boolean(assign_input_data, FALSE);
					break;
				}

				int glfw_key = lookup_glfw_key_from_block(blocc_variable_get_string_anyway(return_data, FALSE));
				int keystate = glfwGetKey(relate->window, glfw_key);

				blocc_variable_set_boolean(assign_input_data, keystate);

				break;
			}
			case OPCODE_OPERATOR_ADD:
			{
				BlockInput* first_inp = get_input(block, 0);
				BlockInput* second_inp = get_input(block, 1);

				if (first_inp == NULL) break;
				if (second_inp == NULL) break;

				blocc_variable_set_number(assign_input_data, blocc_variable_get_number(&first_inp->exp_data) + blocc_variable_get_number(&second_inp->exp_data));
				break;
			}
			case OPCODE_OPERATOR_RANDOM:
			{
				BlockInput* first_inp = get_input(block, 0);
				BlockInput* second_inp = get_input(block, 1);

				if (first_inp == NULL) break;
				if (second_inp == NULL) break;

				// no randomseed at the moment

				long double first_num = blocc_variable_get_number(&first_inp->exp_data);
				long double second_num = blocc_variable_get_number(&second_inp->exp_data);

				bool reversed_num = second_num > first_num;

				long double range = reversed_num ? (first_num - second_num) : (second_num - first_num);
				long double lerp_start = (reversed_num ? second_num : first_num);

				bool inp_floored = number_is_floored(first_num) || number_is_floored(second_num);

				blocc_variable_set_number(assign_input_data, inp_floored ? (lerp_start + (rand() % (long)range)) : (lerp_start + range * (((double)rand()) / (double)RAND_MAX) ));

				break;
			}
			case OPCODE_OPERATOR_JOIN:
			{
				BlockInput* first_inp = get_input(block, 0);
				BlockInput* second_inp = get_input(block, 1);

				if (first_inp == NULL) break;
				if (second_inp == NULL) break;

				char* inp_strings[2];
				char* join_out;

				for (int i=0; i<2; ++i)
				{
					Variable* var = &(i == 0 ? first_inp : second_inp)->exp_data;
					long size = blocc_variable_recommend_size(var);

					inp_strings[i] = malloc(sizeof(char) * size);
					blocc_variable_get_string(var, inp_strings[i], size);

					printf("inp_string[%d]: %s\n", i, inp_strings[i]);

				}

				join_out = malloc(sizeof(char) * (strlen(inp_strings[0]) + strlen(inp_strings[1]) + 1));
				// join_out[join_out_size-1] = '\0';
				sprintf(join_out, "%s%s\0", inp_strings[0], inp_strings[1]);

				blocc_variable_set_string(assign_input_data, join_out);

				for (int i=0; i<2; ++i)
					free(inp_strings[i]);
				free(join_out);

				break;
			}
			
			default: break;
		}
	}
}
