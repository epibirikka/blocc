#include "thread.h"

#include "interpreter.h"

#include "data.h"
#include "interpreter.h"
#include "term.h"
#include "variable.h"
#include "sprite.h"
#include "project.h"
#include <math.h>
#include <stdio.h>

#include <GLFW/glfw3.h>
#include <stdlib.h>
#include <string.h>

void start_expression(Project* project, Sprite* sprite, ExpressionSequence* expression, Variable* return_data);

void blocc_thread_init(Thread* thread)
{
	if (thread == NULL)
		return;

	for (int j=0; j<THREAD_DEPTH_LIMIT; ++j)
	{
		thread->origin_stack[j] = NULL;
		thread->origin_stack_index[j] = 0;
	}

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

void thread_do_code(Project* project, Sprite* sprite, Thread* thread, Block* block);
void thread_release(Project* project, Sprite* sprite, Thread* thread);

void blocc_thread_step(Project* project, Sprite* sprite, Thread* thread)
{
	if (thread == NULL || thread->path == NULL || thread->retired)
		return;
	
	thread->faststep = TRUE;

	do
	{
		if (thread->read_index >= thread->path->sequence_size)
		{
			if (thread->stack_current > 0)
			{
				thread_release(project, sprite, thread);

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
		thread_do_code(project, sprite, thread, block);
	} while(thread->faststep);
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

void thread_release(Project* project, Sprite* sprite, Thread* thread)
{
	if (project == NULL) return;
	if (sprite == NULL) return;

	if (thread == NULL || thread->stack_current <= 0)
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
				thread->faststep = FALSE;
				break;
			case OPCODE_CONTROL_REPEATUNTIL:
			{
				BlockInput* condition_exp = get_input(current_previous_stack_block, 0);
				ExpressionSequence* expression = condition_exp->expression;

				if (condition_exp == NULL || condition_exp->input_type != BLOCKINPUT_EXPRESSION || expression == NULL) break;

				Variable var;
				start_expression(project, sprite, expression, &var);
				start_over = !blocc_variable_get_boolean(&var);

				if (start_over)
					thread->faststep = FALSE;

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

void blockfunc_say(Project* project, Sprite* sprite, Block* block);

// blockfunc_wait = (true = good to go), (false = keep waiting)
bool blockfunc_wait(Project* project, Sprite* sprite, Block* block, int wait_input_index, double delta);
void blockfunc_spriteposition(Project* project, BlockData* data, double* ret_pos_x, double* ret_pos_y, bool* ret_has_sprite);

double blockfunc_arithmetic(Block* block);

void blockinput_variable(Variable* ret_var, Project* project, Sprite* sprite, Block* block, int index)
{
	if (block == NULL)
		return;

	if (ret_var == NULL)
		return;

	BlockInput* input = get_input(block, index);

	if (input == NULL)
		return;

	switch (input->input_type)
	{
		case BLOCKINPUT_EXPRESSION:
			start_expression(project, sprite, input->expression, ret_var);
			break;
		case BLOCKINPUT_STATIC:
			blocc_variable_copy_data(&input->input_data, ret_var);
			break;
		default:
			break;
	}
}

void thread_do_code(Project* project, Sprite* sprite, Thread* thread, Block* block)
{
	if (thread == NULL)
		return;

	if (block == NULL)
		return;
	
	// begin the list...

	// if (thread->stack_current == 0)
	// printf("[%s]: realtime: %.3Lfs pathindex: %ld depth: %d | %s\n", sprite->name, project->timer, thread->read_index, thread->stack_current, debug_op(block->opcode));

	BlockData* d = &block->specific;

	// TODO: that is ONE GIANT switch case, will separate category by file
	
	switch (block->opcode)
	{
		case OPCODE_MOTION_MOVESTEPS:
		{
			BlockInput* steps_inp = get_input(block, 0);

			if (steps_inp == NULL) break;

			double step_units = 0;

			switch (steps_inp->input_type)
			{
				case BLOCKINPUT_EXPRESSION:
				{
					Variable tmp;
					start_expression(project, sprite, steps_inp->expression, &tmp);

					step_units = blocc_variable_get_number(&tmp);
					break;
				}
				case BLOCKINPUT_STATIC:
				{
					step_units = blocc_variable_get_number(&steps_inp->input_data);
					break;
				}
				default: break;
			}

			// step_units *= .05;
			step_units = 5;

			double direction_radians = (M_PI * 0.5) - blocc_sprite_get_radians(sprite);

			blocc_sprite_set_position(sprite, sprite->x + (cos(direction_radians) * step_units), sprite->y + (sin(direction_radians) * step_units));

			// y position decides to curve itself to the voids
			
			printf("dir: %.3f - %.3f %3f\n", sprite->direction, sprite->x, sprite->y);

			break;
		}
		case OPCODE_MOTION_POINTTOWARDS:
		{
			
			double to_pos_x, to_pos_y;
			bool sprite_defined;

			blockfunc_spriteposition(project, d, &to_pos_x, &to_pos_y, &sprite_defined);

			if (!sprite_defined)
			{
				blocc_sprite_set_direction(sprite, 0);
				break;
			}

			double direction = atan2((to_pos_y - sprite->y), (to_pos_x - sprite->x));
			blocc_sprite_set_radians(sprite, direction);

			break;
		}
		case OPCODE_MOTION_GOTOXY:
		{
			Variable x_input, y_input;
			blocc_variable_init(&x_input);
			blocc_variable_init(&y_input);

			blockinput_variable(&x_input, project, sprite, block, 0);
			blockinput_variable(&y_input, project, sprite, block, 1);

			blocc_sprite_set_position(sprite, blocc_variable_get_number(&x_input), blocc_variable_get_number(&y_input));
			break;
		}
		case OPCODE_MOTION_GLIDESECSTOXY:
		{
			BlockData* specific = &block->specific;
			
			if (specific->wait_reactivate)
			{
				specific->origin_x = sprite->x;
				specific->origin_y = sprite->y;

				Variable x_input, y_input;
				blocc_variable_init(&x_input);
				blocc_variable_init(&y_input);

				blockinput_variable(&x_input, project, sprite, block, 1);
				blockinput_variable(&y_input, project, sprite, block, 2);

				specific->stop_x = blocc_variable_get_number(&x_input);
				specific->stop_x = blocc_variable_get_number(&y_input);
			}

			if (blockfunc_wait(project, sprite, block, 0, project->delta))
			{
				break;
			}
			else
			{
				double progress = specific->wait_current / specific->wait_target;
				blocc_sprite_set_position(
							sprite,
							specific->origin_x + (specific->stop_x - specific->origin_x) * progress,
							specific->origin_y + (specific->stop_y - specific->origin_y) * progress
						);
				
				thread->faststep = FALSE;
				return;
			}
		}
		case OPCODE_MOTION_POINTINDIRECTION:
		{
			Variable direction_var; blocc_variable_init(&direction_var);
			blockinput_variable(&direction_var, project, sprite, block, 0);

			blocc_sprite_set_direction(sprite, blocc_variable_get_number(&direction_var));
			break;
		}
		case OPCODE_LOOKS_SAY:
		{
			blockfunc_say(project, sprite, block);
			break;
		}
		case OPCODE_LOOKS_SAYFORSECS:
		{
			// name confusion

			if (block->specific.wait_reactivate)
				blockfunc_say(project, sprite, block);

			break;
			if (blockfunc_wait(project, sprite, block, 1, project->delta))
			{
				break;
			}
			else
			{
				thread->faststep = FALSE;
				return;
			}
		}
		case OPCODE_LOOKS_SETSIZETO:
		{
			Variable size_var;
			blocc_variable_init(&size_var);
			blockinput_variable(&size_var, project, sprite, block, 0);
			

			printf("TODO: OPCODE_LOOKS_SETSIZETO: %Lf  (implement fencing)\n", blocc_variable_get_number(&size_var));

			
			break;
		}
		case OPCODE_LOOKS_SWITCHCOSTUMETO:
		{
			break;
		}
		case OPCODE_LOOKS_NEXTCOSTUME:
		{
			break;
		}
		case OPCODE_LOOKS_CLEARGRAPHICEFFECTS:
		{
			printf("%d - TODO: OPCODE_LOOKS_CLEARGRAPHICEFFECTS\n", __LINE__);
			break;
		}
		case OPCODE_LOOKS_SWITCHBACKDROPTO:
		{
			
			break;
		}
		case OPCODE_CONTROL_WAIT:
		{
			if (blockfunc_wait(project, sprite, block, 0, project->delta))
			{
				break;
			}
			else
			{
				thread->faststep = FALSE;
				return;
			}
		}
		case OPCODE_CONTROL_WAITUNTIL:
		{
			BlockInput* condition_inp = get_input(block, 0);
			if (condition_inp == NULL) break;

			Variable result;
			start_expression(project, sprite, condition_inp->expression, &result);

			if (blocc_variable_get_boolean(&result))
			{
				break;
			}
			else
			{
				thread->faststep = FALSE;
				return;
			}
		}
		case OPCODE_CONTROL_REPEATUNTIL:
		{
			BlockInput* substack_inp = get_input(block, 1);

			if (substack_inp == NULL) break;

			if (substack_inp->input_type != BLOCKINPUT_SUBSTACK)
			{
				printf("opcode_control_repeatuntil not a substack????\n");
				break;
			};

			thread_jump(thread, substack_inp->path_ref);
			return;
		}
		case OPCODE_CONTROL_FOREVER:
		{
			BlockInput* substack_inp = get_input(block, 0);

			if (substack_inp == NULL || substack_inp->input_type != BLOCKINPUT_SUBSTACK) break;
			thread_jump(thread, substack_inp->path_ref);
			printf("first block in forever: %s\n", debug_op(substack_inp->path_ref->sequence[0]->opcode));
			
			return;
		}
		case OPCODE_DATA_SETVARIABLETO:
		{
			BlockInput* assign_inp = get_input(block, 0);
			
			if (assign_inp == NULL) break;
			if (d->set_variable == NULL) break;

			switch (assign_inp->input_type)
			{
				case BLOCKINPUT_EXPRESSION:
					start_expression(project, sprite, assign_inp->expression, d->set_variable);
					break;
				case BLOCKINPUT_STATIC:
					blocc_variable_copy_data(&assign_inp->input_data, d->set_variable);
					break;
				default: break;
			}

			break;
		}

		default:
		{
			printf("thread, unknown block opcode: %s\n", debug_op(block->opcode));
		};
	}

	thread->read_index++;
};

bool number_is_floored(long double num)
{
	return fmodl(num, 1) == 0;
}

void start_expression(Project* project, Sprite* sprite, ExpressionSequence* expression, Variable* return_data)
{
	if (expression == NULL)
		return;

	if (sprite == NULL)
		return;

	if (return_data == NULL)
	{
		printf("return_data is null!!\n");
		return;
	}

	for (int i=0; i<expression->sequence_size; ++i)
	{
		// printf("current expression: %i = %s\n", i, debug_op(expression->sequence[i]->opcode));

		Block* block = expression->sequence[i];
		Block* lastblock = i <= 0 ? NULL : expression->sequence[i-1];

		Variable* assign_input_data = block->parent_input != NULL ? &block->parent_input->exp_data : return_data;
		// ^ a block's inputs can be all expressions so using return_variable as the only evaluator, isn't the only thing it needs

		switch (block->opcode)
		{
			case OPCODE_SENSING_USERNAME:
			{
				blocc_variable_set_string(assign_input_data, project->username);
				break;
			}
			case OPCODE_SENSING_DISTANCETO:
			{
				double thing_x = 0;
				double thing_y = 0;
				bool sprite_defined = FALSE;

				blockfunc_spriteposition(project, &block->specific, &thing_x, &thing_y, &sprite_defined);

				if (!sprite_defined)
				{
					blocc_variable_set_number(assign_input_data, 10000.0f);
					break;
				}

				
				long double distance = fabsl(sqrtl(powl((thing_x - sprite->x), 2) + powl((thing_y - sprite->y), 2)));
				blocc_variable_set_number(assign_input_data, distance);
				
				printf("dist: %.3Lf\n", distance);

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
				if (project->window == NULL)
				{
					blocc_variable_set_boolean(assign_input_data, FALSE);
					break;
				}

				BlockInput* options_inp = get_input(block, 0);
				if (options_inp == NULL) break;

				char tmp_keyoption[100] = {0};
				blocc_variable_get_string(&options_inp->exp_data, (char*)(&tmp_keyoption), 100);

				int glfw_key = lookup_glfw_key_from_block((char*)(&tmp_keyoption));
				int keystate = glfwGetKey(project->window, glfw_key);
				blocc_variable_set_boolean(assign_input_data, keystate == GLFW_PRESS);

				break;
			}
			case OPCODE_OPERATOR_MODULO:
			case OPCODE_OPERATOR_DIVIDE:
			case OPCODE_OPERATOR_MULTIPLY:
			case OPCODE_OPERATOR_SUBTRACT:
			case OPCODE_OPERATOR_ADD:
			{
				blocc_variable_set_number(assign_input_data, blockfunc_arithmetic(block));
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

				long first_recommended_size = blocc_variable_recommend_size(&first_inp->exp_data);
				long second_recommended_size = blocc_variable_recommend_size(&second_inp->exp_data);


				long total_size = (first_recommended_size + second_recommended_size + 1);

				if (total_size <= 0)
				{
					blocc_variable_set_string(assign_input_data, "");
					break;
				}

				char* out_join = malloc(sizeof(char) * total_size);
				memset(out_join, 0, total_size);

				char* second_inp_exp = malloc(sizeof(char) * (second_recommended_size + 1));
				memset(second_inp_exp, 0, second_recommended_size + 1);
				
				blocc_variable_get_string(&first_inp->exp_data, out_join, first_recommended_size+1);
				blocc_variable_get_string(&second_inp->exp_data, second_inp_exp, second_recommended_size+1);

				strncat(out_join, second_inp_exp, total_size - 1);

				blocc_variable_set_string(assign_input_data, out_join);

				free(out_join);
				free(second_inp_exp);

				break;
			}
			case OPCODE_OPERATOR_AND:
			{
				BlockInput* first_inp = get_input(block, 0);
				BlockInput* second_inp = get_input(block, 1);

				if (first_inp == NULL)
				{
					blocc_variable_set_boolean(assign_input_data, FALSE);
					break;
				}

				if (second_inp == NULL)
				{
					blocc_variable_set_boolean(assign_input_data, FALSE);
					break;
				}

				blocc_variable_set_boolean(assign_input_data, blocc_variable_get_boolean(&first_inp->exp_data) && blocc_variable_get_boolean(&first_inp->exp_data));
				break;
			}
			case OPCODE_OPERATOR_NOT:
			{
				BlockInput* first_inp = get_input(block, 0);

				if (first_inp == NULL)
				{
					blocc_variable_set_boolean(assign_input_data, TRUE);
					break;
				}
			
				blocc_variable_set_boolean(assign_input_data, !blocc_variable_get_boolean(&first_inp->exp_data));
				break;
			}
			default:
				printf("thread, unknown block expression opcode: %s\n", debug_op(block->opcode));
				break;
		}
	}
}

/* shared block code right here... */

void blockfunc_say(Project* project, Sprite* sprite, Block* block)
{
	BlockInput* message_exp = get_input(block, 0);
	if (message_exp == NULL) return;

	// look at this mess, could we get even more concise?
	if (message_exp->input_type == BLOCKINPUT_STATIC)
	{
		printf("%s[%s]%s -> %s%s%s\n", TERM_MODE("1"), sprite->name, TERM_MODE("0"), TERM_MODE("2"), blocc_variable_get_string_anyway(&message_exp->input_data, FALSE), TERM_MODE("0"));
	}
	else if (message_exp->input_type == BLOCKINPUT_EXPRESSION && message_exp->expression != NULL)
	{
		Variable tmp_say_exp = blocc_variable_new("");
		start_expression(project, sprite, message_exp->expression, &tmp_say_exp);
		
		if (tmp_say_exp.string_length > 0)
		{
			long tmp_recommend = blocc_variable_recommend_size(&tmp_say_exp);
			char* tmp_char = malloc(sizeof(char) * (tmp_recommend+1));

			blocc_variable_get_string(&tmp_say_exp, tmp_char, tmp_recommend);

			printf("%s[%s]%s -> %s%s%s\n", TERM_MODE("1"), sprite->name, TERM_MODE("0"), TERM_MODE("2"), tmp_char, TERM_MODE("0"));

			free(tmp_char);
		}
	}
}

bool blockfunc_wait(Project* project, Sprite* sprite, Block* block, int wait_input_index, double delta)
{
	BlockData* d = &block->specific;

	BlockInput* duration_inp = get_input(block, wait_input_index);
	if (duration_inp == NULL) return TRUE;
	if (d == NULL) return TRUE;

	if (d->wait_reactivate)
	{
		Variable duration_exp;

		if (duration_inp->input_type == BLOCKINPUT_STATIC)
			blocc_variable_copy_data(&duration_inp->input_data, &duration_exp);
		else
			start_expression(project, sprite, duration_inp->expression, &duration_exp);

		d->wait_target = blocc_variable_get_number(&duration_exp);

		d->wait_current = 0;
		d->wait_reactivate = FALSE;
	}
	else
	{
		if (d->wait_current >= d->wait_target)
		{
			d->wait_reactivate = TRUE;
			return TRUE;
		}
		else
		{
			d->wait_current += delta;
		}
	}

	return FALSE;
}

void blockfunc_spriteposition(Project* project, BlockData* data, double* ret_pos_x, double* ret_pos_y, bool* ret_has_sprite)
{
	bool sprite_defined = FALSE;

	switch (data->sprite_type)
	{
		case SPRITETYPE_MOUSE:
		{
			(*ret_pos_x) = project->project_mouse_x;
			(*ret_pos_y) = project->project_mouse_y;

			sprite_defined = TRUE;
			break;
		}
		default: break;
	}

	(*ret_has_sprite) = sprite_defined;
}

double blockfunc_arithmetic(Block* block)
{
	if (block == NULL)
		return 0;

	BlockInput* first_inp = get_input(block, 0);
	BlockInput* second_inp = get_input(block, 1);

	if (first_inp == NULL) return 0;
	if (second_inp == NULL) return 0;

	switch (block->opcode)
	{
		case OPCODE_OPERATOR_ADD:
			return blocc_variable_get_number(&first_inp->exp_data) + blocc_variable_get_number(&second_inp->exp_data);
		case OPCODE_OPERATOR_SUBTRACT:
			return blocc_variable_get_number(&first_inp->exp_data) - blocc_variable_get_number(&second_inp->exp_data);
		case OPCODE_OPERATOR_MULTIPLY:
			return blocc_variable_get_number(&first_inp->exp_data) * blocc_variable_get_number(&second_inp->exp_data);
		default: break;
	}

	return 0;
}
