#include "orcus_lib_debug.hpp"
#include"../orcus.hpp"
#include"../orcus_error.hpp"
#include"../orcus_bytecode.hpp"

#include <malloc.h>

//dumps length and contents of stack
void orcus_lib_debug_stack_dbg(orcus_state* const ORCUS_CPP_restrict M, const orcus_int args_in, const orcus_int args_out) {
	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(M, args_in, 0);

	printf("current state: 0x%p size of stack: %zi (allocated: %zi)\n",M,M->sizeofstack,M->allocatedstacksize);
	for (orcus_uint i = 0; i < M->sizeofstack; i++) {
		orcus_variable v = M->stack[i];
		const char* typestr = "unknown";
		switch (v.type) {
		case ORCUS_TYPE_NIL:
			typestr = "nil";
			break;
		case ORCUS_TYPE_INT:
			typestr = "int";
			break;
		case ORCUS_TYPE_FLOAT:
			typestr = "float";
			break;
		case ORCUS_TYPE_BOOL:
			typestr = "bool";
			break;
		case ORCUS_TYPE_TABLE:
			typestr = "table";
			break;
		case ORCUS_TYPE_STRING:
			typestr = "string";
			break;
		case ORCUS_TYPE_CFUNC:
			typestr = "c function";
			break;
		case ORCUS_TYPE_ARRAY:
			typestr = "array";
			break;
		case ORCUS_TYPE_FUNCTION:
			typestr = "function";
			break;
		case ORCUS_TYPE_FILE:
			typestr = "file";
			break;
		case ORCUS_TYPE_THREAD:
			typestr = "thread";
			break;
		}
		printf("\t[%zu] = (%s %hhu) = i:%zi f:%f p:%p \n",i, typestr, v.type, v.data.i,v.data.f,v.data.p);
	}

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out);
}

void orcus_output_state(orcus_state* M, orcus_int* l,bool is_cur) {
	if (M->parentstate) {
		orcus_output_state(M->parentstate, l,false);
	}
	for (orcus_int i = 0; i < *l; i++) {
		putchar('\t');
	}
	printf("state 0x%p instruction pool: 0x%p [%zu/%zu] %s %s\n",M,M->bytecode->instructions,M->programcounter,M->bytecode->numberofinstructions,M==M->masterstate?"<MASTER> " :"", is_cur?"<CURRENT>" :"");
	(*l)++;
}

void orcus_lib_debug_state_dbg(orcus_state* const ORCUS_CPP_restrict M, const orcus_int args_in, const orcus_int args_out) {
	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(M, args_in, 0);

	orcus_int c = 0;
	orcus_output_state(M, &c,true);

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out);
}


void orcus_lib_debug_enviroment_dbg(orcus_state* const ORCUS_CPP_restrict M, const orcus_int args_in, const orcus_int args_out) {
	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(M, args_in, 0);
	const orcus_state* S = M;
	while (S) {
		orcus_table* e = S->enviroment;
		printf("state 0x%p, evniroment 0x%p\n", S, e);
		for (orcus_type t = 0; t < ORCUS_NUMBER_OF_TYPES; t++) {
			orcus_subtable st = e->data[t];
			for (orcus_int i = 0; i < st.size; i++) {
				orcus_string* key_ostring=orcus_tostring(st.keys+i);
				if (!key_ostring) {
					orcus_raise_error(M, ORCUS_ERROR_ALLOCATION);
					return;
				}
				char* key_str = orcus_mstring_to_cstring(key_ostring);
				if (!key_str) {
					orcus_mstring_delete(key_ostring);
					orcus_raise_error(M, ORCUS_ERROR_ALLOCATION);
					return;
				}
				orcus_mstring_delete(key_ostring);

				orcus_string* val_ostring = orcus_tostring(st.values + i);
				if (!val_ostring) {
					free(key_str);
					orcus_raise_error(M, ORCUS_ERROR_ALLOCATION);
					return;
				}
				char* val_str = orcus_mstring_to_cstring(val_ostring);
				if (!val_str) {
					orcus_mstring_delete(val_ostring);
					free(key_str);
					orcus_raise_error(M, ORCUS_ERROR_ALLOCATION);
					return;
				}
				orcus_mstring_delete(val_ostring);

				printf("\t%s = %s\n", key_str, val_str);

				free(key_str);
				free(val_str);
			}

		}
		S = S->parentstate;
	}

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out);
}


void orcus_lib_debug_constants_dbg(orcus_state* const ORCUS_CPP_restrict M, const orcus_int args_in, const orcus_int args_out) {
	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(M, args_in, 0);

	printf("state 0x%p has %zu constants\n", M,M->num_constants);

	for (orcus_uint i = 0; i < M->num_constants; i++) {
		orcus_string* val_ostring = orcus_tostring(M->constants + i);
		if (!val_ostring) {
			orcus_raise_error(M, ORCUS_ERROR_ALLOCATION);
			return;
		}
		char* val_str = orcus_mstring_to_cstring(val_ostring);
		if (!val_str) {
			orcus_mstring_delete(val_ostring);
			orcus_raise_error(M, ORCUS_ERROR_ALLOCATION);
			return;
		}
		orcus_mstring_delete(val_ostring);

		printf("\t%zu : %s\n", i, val_str);

		free(val_str);
	}

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out);
}



void orcus_lib_debug_bytecode_dbg(orcus_state* const ORCUS_CPP_restrict M, const orcus_int args_in, const orcus_int args_out) {
	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(M, args_in, 0,1);

	if (args_in) { //read bytecode from function
		orcus_variable in;
		orcus_popstack(M,&in);
		if (in.type == ORCUS_TYPE_FUNCTION) {
			printf("variable function %p bytecode (%zu)\n", in.data.p, ((orcus_function*)in.data.p)->numberofinstructions );
			orcus_string* l = orcus_get_bytecode_debug( ((orcus_function*)in.data.p) );
			for (orcus_int i = 0; i < l->size; i++) {
				putchar(l->ptr[i]);
			}
			putchar('\n');
		}
		else {
			printf("variable (type %hhu) is not a function (type %hhu). failed to dump bytecode.",in.type,ORCUS_TYPE_FUNCTION);
		}
		orcus_release_var(&in);
	}
	else {

		printf("state %p bytecode (%zi/%zu)\n", M, M->programcounter, M->bytecode->numberofinstructions);
		orcus_string* l = orcus_get_bytecode_debug(M->bytecode);
		for (orcus_int i = 0; i < l->size; i++) {
			putchar(l->ptr[i]);
		}
		putchar('\n');
	}

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out);
}


void orcus_lib_debug_bytecode_rawbinary_dbg(orcus_state* const ORCUS_CPP_restrict M, const orcus_int args_in, const orcus_int args_out) {
	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(M, args_in, 0, 1);

	if (args_in == 1) { //read bytecode from function
		orcus_variable in;
		orcus_popstack(M, &in);
		if (in.type == ORCUS_TYPE_FUNCTION) {
			printf("variable function %p bytecode (%zu)\n", in.data.p, ((orcus_function*)in.data.p)->numberofinstructions);
			orcus_string* l = orcus_get_bytecode_rawbinary_debug(((orcus_function*)in.data.p));
			for (orcus_int i = 0; i < l->size; i++) {
				putchar(l->ptr[i]);
			}
			putchar('\n');
		}
		else {
			printf("variable (type %hhu) is not a function (type %hhu). failed to dump bytecode.", in.type, ORCUS_TYPE_FUNCTION);
		}
		orcus_release_var(&in);
	}
	else {

		printf("state %p bytecode (%zi/%zu)\n", M, M->programcounter, M->bytecode->numberofinstructions);
		orcus_string* l = orcus_get_bytecode_rawbinary_debug(M->bytecode);
		for (orcus_int i = 0; i < l->size; i++) {
			putchar(l->ptr[i]);
		}
		putchar('\n');
	}

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out);
}


void orcus_lib_debug_refcount_dbg(orcus_state* const ORCUS_CPP_restrict M, const orcus_int args_in, const orcus_int args_out) {
	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(M, args_in, 1);
	orcus_variable in;
	orcus_popstack(M, &in);

	switch (in.type) {
		case ORCUS_TYPE_STRING:
			printf("string has %zu references.\n", ((orcus_string*)in.data.p)->references);
			break;
		case ORCUS_TYPE_TABLE:
			printf("table has %zu references.\n", ((orcus_table*)in.data.p)->references);
			break;
		case ORCUS_TYPE_ARRAY:
			printf("array has %zu references.\n", ((orcus_array*)in.data.p)->references);
			break;
		case ORCUS_TYPE_FUNCTION:
			printf("function has %zu references.\n", ((orcus_function*)in.data.p)->references);
			break;
		case ORCUS_TYPE_THREAD:
			printf("thread has %zu references.\n", ((orcus_threadholder*)in.data.p)->references);
			break;
		case ORCUS_TYPE_FILE:
			printf("file has %zu references.\n", ((orcus_filewrapper*)in.data.p)->references);
			break;
		default:
			printf("type is not refcounted.\n");
	}
	orcus_release_var(&in);


	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out);
}



void orcus_lib_debug_dump_debug_info_dbg(orcus_state* const ORCUS_CPP_restrict M, const orcus_int args_in, const orcus_int args_out) {
	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(M, args_in, 0, 1);

	if (args_in) { //read from function
		orcus_variable in;
		orcus_popstack(M, &in);
		if (in.type == ORCUS_TYPE_FUNCTION) {
			orcus_function* func = (orcus_function*)in.data.p;
			orcus_debug_token* toks = func->dbg_tokens;
			printf("variable function %p debug info:\n", in.data.p);

			if (toks) {
				for (orcus_uint i = 0; i < func->num_dbg_tokens; i++) {
					orcus_debug_token t = toks[i];
					printf("%zu] ln:%zi col:%zi ", i,t.line,t.col);
					for (orcus_int c = 0; c < t.num_chars; c++) {
						putchar(t.chars[c]);
					}
					putchar('\n');
				}

			}

		}
		else {
			printf("variable (type %hhu) is not a function (type %hhu). failed to dump bytecode.",in.type, ORCUS_TYPE_FUNCTION);
		}
		orcus_release_var(&in);
	}
	else {

		orcus_debug_token* toks = M->bytecode->dbg_tokens;
		printf("state %p debug info:\n", M);
		if (toks) {
			for (orcus_uint i = 0; i < M->bytecode->num_dbg_tokens; i++) {
				orcus_debug_token t = toks[i];
				printf("%zu] ln:%zi col:%zi ", i, t.line, t.col);
				for (orcus_int c = 0; c < t.num_chars; c++) {
					putchar(t.chars[c]);
				}
				putchar('\n');
			}

		}
		
	}

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out);
}


void orcus_lib_debug_get_traceback(orcus_state* const ORCUS_CPP_restrict M, const orcus_int args_in, const orcus_int args_out) {
	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(M, args_in, 0);
	if (!args_out)return;

	orcus_variable out;
	out.type = ORCUS_TYPE_STRING;
	out.data.p=orcus_get_state_traceback(M);
	if (!out.data.p) {
		orcus_raise_error_nonpointer(M, ORCUS_ERROR_ALLOCATION);
		return;
	}
	orcus_pushstack(M, &out);

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out, 1);
}
