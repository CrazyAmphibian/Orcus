#ifdef _WIN32
#include <WinSock2.h>
#include <Windows.h>
#else
#include <dlfcn.h>
#endif

#include "orcus.hpp"
#include "orcus_compiler.hpp"
#include "orcus_bytecode.hpp"

#include <stdio.h>
#include <malloc.h>
#include <string.h>


inline bool arg_is_string(const char* arg, const char* check) {
	return !strncmp(arg, check, strlen(check));
}

int main(int argc, char** argv) {
#ifdef _WIN32
	WSADATA wsa;
	int netres=WSAStartup(MAKEWORD(2, 2), &wsa);
	if (netres != 0) {
		printf("unable to start winsock.\n");
		return 0;
	}
#endif

	bool interactivemode = false;
	orcus_array* arg_arr=orcus_newarray();
	
	char* code=nullptr;// = (char*)"";
	orcus_int code_size = 0;
	const char* fpath = nullptr;

	int arg_offset = 1;
	bool fileread = false;
	for (int i = 1; i < argc; i++) { //start at 1 because 0 is the executable path.
		//printf("\t%i %s\n", i, argv[i]);
		arg_offset++;
		if (arg_is_string(argv[i],"--help") || arg_is_string(argv[i], "-?") || arg_is_string(argv[i], "-h") || arg_is_string(argv[i], "/?")) {
			printf("\nusage: orcus [options] <source file> [arguments]\n");
			printf("\nOrcus will load the first argument listed that is not in the [options] list as the input file. All arguments after will be passed to the runtime under the _ARGS global array starting at index 0.\n");
			printf("\n[options]\n");
			printf("%-20s Display this text, then exits\n", "-?, -h, --help, /?");
			printf("%-20s Displays the program version, then exits\n", "-v, --version, /v");
			printf("%-20s Enables interactive mode. Implied if no file is provided\n", "-i, --interactive, /i");
			printf("%-20s Starts Orcus with no input file, treating all following args as input args. Implies interactive mode.\n", "--no-file, -n, /n");
			return 0;
		}
		else if(arg_is_string(argv[i], "--version") || arg_is_string(argv[i], "-v") || arg_is_string(argv[i], "/v")){
			printf("Orcus version %i.%i, %u bit\n", ORCUS_VERSION, ORCUS_VERSION_PATCH, (unsigned int)(sizeof(orcus_int) << 3));
			return 0;
		}
		else if (arg_is_string(argv[i], "-i") || arg_is_string(argv[i], "--interactive") || arg_is_string(argv[i], "/i")) {
			interactivemode = true;
		}
		else if (arg_is_string(argv[i],"--no-file") || arg_is_string(argv[i], "-n") || arg_is_string(argv[i], "/n")) {
			interactivemode = true;
			break;
		}
		else {
			fpath = argv[i];
			break;
		}
		
	}

	for (int i = 0; i < argc; i++) {
		orcus_variable av;
		av.type = ORCUS_TYPE_STRING;
		av.data.p = orcus_cstring_to_mstring(argv[i], strlen(argv[i]));
		orcus_setarray(arg_arr, &av, (i- arg_offset) );
	}

	if (fpath) {
		//const char* fpath = argv[argc-1];
		FILE* f=fopen(fpath,"rb");
		if (!f) {
			printf("error opening file %s\n",fpath);
			if (!interactivemode)return 1;
		}
		else if (fseek(f, 0, SEEK_END)) {
			printf("error reading file (1).\n");
			fclose(f);
			if (!interactivemode)return 1;
		}
		else {
			orcus_int len = ftell(f);
			//printf("length is %lli\n",len);
			if (len == -1) {
				printf("error reading file (2).\n");
				if (!interactivemode)return 1;
			}
			else {
				char* s = (char*)malloc(sizeof(char) * (len+1) );
				if (!s) {
					printf("error reading file %s: unable to allocate memory.\n",fpath);
					if(!interactivemode)return 1;
				}
				else {
					rewind(f);
					fread(s, 1, len, f);
					s[len] = '\0';

					code = s;
					code_size = len;
				}
			}
			fclose(f);
		}
		

	}
	else {
		//printf("no file supplied.\n");
		//return -1;
		//code = (char*)"print(\"hello, world!\")";
		interactivemode = true;
	}

	if (interactivemode) {
		//printf("Orcus Alpha %i (c)2026 interactive mode\n",ORCUS_VERSION_PATCH);
		printf("Orcus %i.%i (c)2026 interactive mode\n",ORCUS_VERSION,ORCUS_VERSION_PATCH); //uncomment for later when this gets out of alpha (yeah right)
	}

	

	orcus_state* M=orcus_newstate();

	orcus_variable at_v;
	at_v.type = ORCUS_TYPE_ARRAY;
	at_v.data.p = arg_arr;
	orcus_table_set_cstring_keyvalue(M->enviroment,"_ARGS",&at_v);

	orcus_populate_table_with_libs(M->enviroment);

#ifdef ORCUS_DEBUG
	orcus_debugdumptable(M->enviroment);
#endif

	start:
	if (interactivemode && !code) {
		putchar('>');
		orcus_int sizec = 200;
		orcus_int len = 0;
		char* c = (char*)malloc(sizec);
		if (!c) {
			return -1;
		}


		int ch = 0;
		while ((ch = fgetc(stdin)) != EOF && ch != '\n' && ch != '\r') {
				c[len] = ch;
				len++;
				if (len >= sizec) {
					sizec += 200;
					void* n = realloc(c, sizec);
					if (!n) {
						return -1;
					}
					c = (char*)n;
				}
		}
		c[len] = '\0';
		code_size = len;
		code = c;
	}


	orcus_variable funcy;
	orcus_compile_cstring(code,code_size,&funcy);
	free(code);
	code = nullptr;
	if (funcy.type != ORCUS_TYPE_FUNCTION) {
		if (funcy.type == ORCUS_TYPE_STRING) {
			orcus_string* s = (orcus_string*)funcy.data.p;
			for (orcus_int n = 0; n < s->size; n++) {
				putchar(s->ptr[n]);
			}
			putchar('\n');
		}
		else {
			printf("failed to compile, unknown error\n");
		}
		if (!interactivemode)return 1;
	}
	else {

		orcus_function* compiled = (orcus_function*)funcy.data.p;

#ifdef ORCUS_DEBUG
		orcus_string* rs= orcus_get_bytecode_debug(compiled);
		if (rs) {
			const char* str = rs->ptr;
			for (orcus_int c = 0; c < (const orcus_int)rs->size; c++) {
				putchar(str[c]);
			}
		}
		orcus_mstring_delete(rs);
#endif
		M->errorcode = 0;
		M->programcounter = 0;
		compiled->references = 1;
		M->bytecode = compiled;
		/*
		M->bytecode.instructions = compiled->instructions;
		M->bytecode.numberofinstructions = compiled->numberofinstructions;
		M->bytecode.dbg_tokens = compiled->dbg_tokens;
		M->bytecode.num_dbg_tokens = compiled->num_dbg_tokens;
		M->bytecode.instruction_dbg_lookup = compiled->instruction_dbg_lookup;
		*/

		//printf("current stack: %i\n", M->sizeofstack);

		while (orcus_stepstate(M));
	}

	if (interactivemode) {
		if (funcy.type == ORCUS_TYPE_FUNCTION) { //cleanup the state partially
			M->programcounter = 0; //clear bytecode
			free(code);
			code = nullptr;

			orcus_clear_function(M->bytecode);
			free(M->bytecode);
			M->bytecode = nullptr;

			while (M->sizeofstack) { //clear stack
				orcus_discard_top_of_stack(M);
			}

			for (orcus_uint i = 0; i < M->num_constants; i++) { //clear constants
				orcus_decrement_variable_refrence_count(M->constants + i);
				orcus_release_var(M->constants + i);
			}
			M->num_constants = 0;
		}
		goto start;
	}

#ifdef _WIN32
	WSACleanup();
#endif
	return 0;
}