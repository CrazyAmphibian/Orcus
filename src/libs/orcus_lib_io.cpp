#include "../orcus.hpp"
#include "../orcus_error.hpp"
#include "orcus_lib_io.hpp"
#include <stdio.h>
#include <stdlib.h>
#include <cstring>
#include <climits>
#include <errno.h>
#include <math.h>

#ifdef _WIN32
#include <Windows.h>
#include <direct.h>
#include <conio.h>
#include <libloaderapi.h>
#include <Shlobj.h>
#include <Shlobj_core.h>
#else
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <termios.h>
#include <pwd.h>
#include <poll.h>
#endif




void orcus_lib_io_open(orcus_state* const ORCUS_CPP_restrict M, const orcus_int args_in, const orcus_int args_out) { //opens a file. nuff said.
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(M, args_in, 2)) {
		return;
	}
	if (!args_out) {
		orcus_discard_top_of_stack(M);
		orcus_discard_top_of_stack(M);
		return;
	};

	orcus_variable mode_var;
	orcus_popstack(M,&mode_var);
	if (mode_var.type != ORCUS_TYPE_STRING) {
		orcus_raise_error_firstargpointeronly(M, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &mode_var, ORCUS_TYPE_STRING, 2);
		orcus_release_var(&mode_var);
		return;
	}


	orcus_variable file_var;
	orcus_popstack(M,&file_var);
	if (file_var.type != ORCUS_TYPE_STRING) {
		orcus_raise_error_firstargpointeronly(M, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &file_var, ORCUS_TYPE_STRING, 1);
		orcus_release_var(&file_var);
		return;
	}

	orcus_variable out;

	char* file = orcus_mstring_to_cstring((orcus_string*)file_var.data.p);
	const char* mode = orcus_mstring_to_cstring((orcus_string*)mode_var.data.p);
	int mode_l = (int)strlen(mode);

	ORCUS_FILEFLAGS flags = ORCUS_FILEFLAG_NONE;

	if (mode_l == 1) {
		char c = mode[0];
		free((char*)mode);
		mode = nullptr;
		if (c == 'r') { mode = "rb"; flags = ORCUS_FILEFLAG_READ; }
		else if (c == 'w') { mode = "wb"; flags = ORCUS_FILEFLAG_WRITE; }
		else if (c == 'a') { mode = "ab"; flags = ORCUS_FILEFLAG_WRITE; }
	}
	else if (mode_l == 2) {
		char c = mode[0];
		char c2 = mode[1];
		free((char*)mode);
		mode = nullptr;
		if (c == 'r') {
			if (c2 == 'b') { mode = "rb"; flags = ORCUS_FILEFLAG_READ; }
			else if (c2 == '+') { mode = "rb+"; flags = ORCUS_FILEFLAG_READANDWRITE; }
		}
		else if (c == 'w') {
			if (c2 == 'b') { mode = "wb"; flags = ORCUS_FILEFLAG_WRITE; }
			else if (c2 == '+') { mode = "wb+"; flags = ORCUS_FILEFLAG_READANDWRITE; }
		}
		else if (c == 'a') {
			if (c2 == 'b') { mode = "ab"; flags = ORCUS_FILEFLAG_WRITE; }
			else if (c2 == '+') { mode = "ab+"; flags = ORCUS_FILEFLAG_READANDWRITE; }
		}
	}
	else if (mode_l == 3) {
		char c = mode[0];
		char c2 = mode[1];
		char c3 = mode[2];
		free((char*)mode);
		mode = nullptr;
		if (c2 == 'b' && c3=='+') {
			if (c == 'r') { mode = "rb+"; flags = ORCUS_FILEFLAG_READANDWRITE; }
			else if (c == 'w') { mode = "wb+"; flags = ORCUS_FILEFLAG_READANDWRITE; }
			else if (c == 'a') { mode = "ab+"; flags = ORCUS_FILEFLAG_READANDWRITE; }
		}
	}

	if (!mode) {
		orcus_release_var(&file_var);
		orcus_release_var(&mode_var);
		ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out, 0);
		return;
	}

	FILE* F=fopen(file,mode);
	if (F) {
		out.type = ORCUS_TYPE_FILE;
		

		orcus_filewrapper* fw = (orcus_filewrapper*)malloc(sizeof(orcus_filewrapper));
		if (!fw) {
			orcus_raise_error(M, ORCUS_ERROR_ALLOCATION);
			fclose(F);
			return;
		}
		fw->references = 0;
		fw->modeflags = flags;
		fw->file = F;

		out.data.p = fw;
	}
	else {
		out.type = ORCUS_TYPE_NIL;
		out.data.i = 0;
	}
	free(file);

	orcus_release_var(&file_var);
	orcus_release_var(&mode_var);

	orcus_pushstack(M, &out);

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out,1);
}



void orcus_lib_io_read(orcus_state* const ORCUS_CPP_restrict M, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(M, args_in, 1,3)) {
		return;
	}
	if (!args_out) {
		orcus_discard_top_of_stack(M);
		if (args_in > 1)orcus_discard_top_of_stack(M);
		if (args_in > 2)orcus_discard_top_of_stack(M);
		return;
	}

	orcus_variable offset_var;
	if (args_in > 2) {
		orcus_popstack(M, &offset_var);
		if (offset_var.type != ORCUS_TYPE_INT) {
			orcus_raise_error_firstargpointeronly(M, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &offset_var, ORCUS_TYPE_INT, 3);
			orcus_release_var(&offset_var);
			return;
		}
	}
	else {
		offset_var.type = ORCUS_TYPE_NIL;
		offset_var.data.i = 0;
	}

	orcus_variable length_var;
	if (args_in > 1) {
		orcus_popstack(M, &length_var);
		if (length_var.type != ORCUS_TYPE_INT && length_var.type) {
			orcus_raise_error_firstargpointeronly(M, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &length_var, ORCUS_TYPE_INT, 2);
			orcus_release_var(&length_var);
			return;
		}
		if (length_var.data.i < 0)length_var.data.i = 0;
	}
	else {
		length_var.type = ORCUS_TYPE_NIL;
		length_var.data.i = 0;
	}


	orcus_variable file_var;
	orcus_popstack(M, &file_var);
	if (file_var.type != ORCUS_TYPE_FILE) {
		orcus_raise_error_firstargpointeronly(M, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &file_var, ORCUS_TYPE_FILE, 1);
		orcus_release_var(&file_var);
		return;
	}

	orcus_variable out;

	orcus_filewrapper* fw= (orcus_filewrapper*)file_var.data.p;
	FILE* F = fw->file;

	if (F && (fw->modeflags&ORCUS_FILEFLAG_READ) ) {

		orcus_int len=length_var.data.i;
		if (!length_var.type) {
			fseek(F, 0, SEEK_END);
			len=ftell(F);
		}
		if (len == -1) {
			out.type = ORCUS_TYPE_NIL;
			out.data.i = 0;
		}
		else {
			char* s = (char*)malloc(sizeof(char) * len );
			if (!s) {
				orcus_raise_error(M, ORCUS_ERROR_ALLOCATION);
				return;
			}
			rewind(F);
			fseek(F, (long)offset_var.data.i, SEEK_SET);
			size_t num_r=fread(s, sizeof(char), len, F);
			orcus_string* str = (orcus_string*)malloc(sizeof(orcus_string));
			if (!str) {
				orcus_raise_error(M, ORCUS_ERROR_ALLOCATION);
				return;
			}
			str->ptr = s;
			str->size = num_r;
			str->references = 0;
			str->constant = false;
			out.type = ORCUS_TYPE_STRING;
			out.data.p = str;
		}
		
	}
	else {
		out.type = ORCUS_TYPE_NIL;
		out.data.i = 0;
	}

	orcus_release_var(&file_var);

	orcus_pushstack(M, &out);

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out, 1);
}

void orcus_lib_io_close(orcus_state* const ORCUS_CPP_restrict M, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(M, args_in, 1)) {
		return;
	}

	orcus_variable file_var;
	orcus_popstack(M, &file_var);
	if (file_var.type != ORCUS_TYPE_FILE) {
		orcus_raise_error_firstargpointeronly(M, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &file_var, ORCUS_TYPE_FILE, 1);
		orcus_release_var(&file_var);
		return;
	}


	orcus_filewrapper* fw = (orcus_filewrapper*)file_var.data.p;
	if (fw->modeflags) {
		fw->modeflags = ORCUS_FILEFLAG_NONE;
		if(fw->file)fclose(fw->file);
	}

	orcus_release_var(&file_var);

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out);
}

void orcus_lib_io_write(orcus_state* const ORCUS_CPP_restrict M, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(M, args_in, 2,3)) {
		return;
	}

	orcus_variable offset_var;
	if (args_in > 2) {
		orcus_popstack(M, &offset_var);
		if (offset_var.type != ORCUS_TYPE_INT) {
			orcus_raise_error_firstargpointeronly(M, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &offset_var, ORCUS_TYPE_INT, 3);
			orcus_release_var(&offset_var);
			return;
		}
	}
	else {
		offset_var.type = ORCUS_TYPE_NIL;
		offset_var.data.i = 0;
	}

	orcus_variable data_var;
	orcus_popstack(M, &data_var);
	if (data_var.type != ORCUS_TYPE_STRING) {
		orcus_raise_error_firstargpointeronly(M, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &data_var, ORCUS_TYPE_STRING, 2);
		orcus_release_var(&data_var);
		return;
	}

	orcus_variable file_var;
	orcus_popstack(M, &file_var);
	if (file_var.type != ORCUS_TYPE_FILE) {
		orcus_raise_error_firstargpointeronly(M, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &file_var, ORCUS_TYPE_FILE, 1);
		orcus_release_var(&file_var);
		return;
	}
	orcus_string* str = (orcus_string*)data_var.data.p;
	orcus_filewrapper* fw = (orcus_filewrapper*)file_var.data.p;

	orcus_variable out;
	out.type = ORCUS_TYPE_INT;
	out.data.i = 0;
	if (fw->modeflags&ORCUS_FILEFLAG_WRITE) {
		if (offset_var.type) {
			fseek(fw->file, (long)offset_var.data.i, SEEK_SET);
		}
		else {
			fseek(fw->file, 0, SEEK_END);
		}
		out.data.i = (orcus_int)fwrite(str->ptr, 1, str->size, fw->file);
		fflush(fw->file);
	}
	orcus_release_var(&data_var);
	orcus_release_var(&file_var);

	if (args_out)orcus_pushstack(M, &out);

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out,1);
}



void orcus_lib_io_getfiles(orcus_state* const ORCUS_CPP_restrict M, const orcus_int args_in, const orcus_int args_out) { //an array of strings
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(M, args_in, 1)) {
		return;
	}
	if (!args_out) {
		orcus_discard_top_of_stack(M);
		return;
	}

	orcus_variable dir_var;
	orcus_popstack(M,&dir_var);
	if (dir_var.type != ORCUS_TYPE_STRING) {
		orcus_raise_error_firstargpointeronly(M, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &dir_var, ORCUS_TYPE_STRING, 1);
		orcus_release_var(&dir_var);
		return;
	}

	orcus_string* mstr = (orcus_string*)dir_var.data.p;
#ifdef _WIN32
	if (mstr->size == 0) {
		orcus_mstring_addchars(mstr, (char*)"*", 1);
	}
	else {
		orcus_mstring_addchars(mstr, (char*)"/*", 2);
	}
#else
	if (mstr->size == 0) {
		orcus_mstring_addchars(mstr, (char*)".", 1);
	}
#endif
	char* dir = orcus_mstring_to_cstring(mstr);
	
	orcus_array* arr=orcus_newarray();

	orcus_int num_fs = 0;


#ifdef _WIN32 //windows
	WIN32_FIND_DATAA FindFileData;
	HANDLE hFind;

	hFind=FindFirstFileA(dir, &FindFileData);
	if (hFind != INVALID_HANDLE_VALUE) {
		while (true) {
			if (!(FindFileData.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DEVICE) )) {
				char* fn = FindFileData.cFileName;
				orcus_string* s = orcus_cstring_to_mstring(fn, strlen(fn));
				if (!s) {
					orcus_raise_error(M, ORCUS_ERROR_ALLOCATION);
					return;
				}
				orcus_variable v;
				
				v.type = ORCUS_TYPE_STRING;
				v.data.p = s;
				orcus_setarray(arr, &v, num_fs);
				num_fs++;
			}
			if (!FindNextFileA(hFind, &FindFileData))break;
		}
	}
	FindClose(hFind);

#else //linux and whatnot
	DIR* d = opendir(dir);
	if (d) {
		dirent* ent;
		while (true) {
			ent = readdir(d);
			if (!ent)break;
			if (ent->d_type == DT_REG) {
				orcus_string* s = orcus_cstring_to_mstring(ent->d_name, strlen(ent->d_name));
				if (!s) {
					orcus_raise_error(M, ORCUS_ERROR_ALLOCATION);
					return;
				}
				orcus_variable v;
				
				v.type = ORCUS_TYPE_STRING;
				v.data.p = s;
				orcus_setarray(arr, &v, num_fs);
				num_fs++;
			}
		}
		closedir(d);
	}
#endif
	orcus_release_var(&dir_var);
	dir_var.data.p = arr;
	dir_var.type = ORCUS_TYPE_ARRAY;
	orcus_pushstack(M, &dir_var);

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out,1);
}


void orcus_lib_io_getdirs(orcus_state* const ORCUS_CPP_restrict M, const orcus_int args_in, const orcus_int args_out) { //an array of strings
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(M, args_in, 1)) {
		return;
	}
	if (!args_out) {
		orcus_discard_top_of_stack(M);
		return;
	}

	orcus_variable dir_var;
	orcus_popstack(M, &dir_var);
	if (dir_var.type != ORCUS_TYPE_STRING) {
		orcus_raise_error_firstargpointeronly(M, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &dir_var, ORCUS_TYPE_STRING, 1);
		orcus_release_var(&dir_var);
		return;
	}

	orcus_string* mstr = (orcus_string*)dir_var.data.p;
#ifdef _WIN32
	if (mstr->size == 0) {
		orcus_mstring_addchars(mstr, (char*)"*", 1);
	}
	else {
		orcus_mstring_addchars(mstr, (char*)"/*", 2);
	}
#else
	if (mstr->size == 0) {
		orcus_mstring_addchars(mstr, (char*)".", 1);
	}
#endif
	char* dir = orcus_mstring_to_cstring(mstr);

	
	orcus_array* arr = orcus_newarray();

	orcus_int num_fs = 0;


#ifdef _WIN32 //windows
	WIN32_FIND_DATAA FindFileData;
	HANDLE hFind;

	hFind = FindFirstFileA(dir, &FindFileData);
	if (hFind != INVALID_HANDLE_VALUE) {
		while (true) {
			if ((FindFileData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && strcmp(FindFileData.cFileName,".") && strcmp(FindFileData.cFileName, "..")) {
				char* fn = FindFileData.cFileName;
				orcus_string* s = orcus_cstring_to_mstring(fn, strlen(fn));
				if (!s) {
					orcus_raise_error(M, ORCUS_ERROR_ALLOCATION);
					return;
				}
				orcus_variable v;
				
				v.type = ORCUS_TYPE_STRING;
				v.data.p = s;
				orcus_setarray(arr, &v, num_fs);
				num_fs++;
			}
			if (!FindNextFileA(hFind, &FindFileData))break;
		}
	}
	FindClose(hFind);

#else //linux and whatnot
	DIR* d = opendir(dir);
	if (d) {
		dirent* ent;
		while (true) {
			ent = readdir(d);
			if (!ent)break;
			if (ent->d_type == DT_DIR && strcmp(ent->d_name, ".") && strcmp(ent->d_name, "..")) {
				orcus_string* s = orcus_cstring_to_mstring(ent->d_name, strlen(ent->d_name));
				if (!s) {
					orcus_raise_error(M, ORCUS_ERROR_ALLOCATION);
					return;
				}
				orcus_variable v;
				
				v.type = ORCUS_TYPE_STRING;
				v.data.p = s;
				orcus_setarray(arr, &v, num_fs);
				num_fs++;
			}
		}
		closedir(d);
	}
#endif


	orcus_release_var(&dir_var);
	dir_var.data.p = arr;
	dir_var.type = ORCUS_TYPE_ARRAY;
	orcus_pushstack(M, &dir_var);

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out, 1);
}




void orcus_lib_io_lines(orcus_state* const ORCUS_CPP_restrict M, const orcus_int args_in, const orcus_int args_out) { //returns an array of the lines, sans newline characters.
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(M, args_in, 1)) {
		return;
	}
	if (!args_out) {
		orcus_discard_top_of_stack(M);
		return;
	}

	orcus_variable fil_var;
	orcus_popstack(M, &fil_var);
	if (fil_var.type != ORCUS_TYPE_FILE) {
		orcus_raise_error_firstargpointeronly(M, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &fil_var, ORCUS_TYPE_FILE, 1);
		orcus_release_var(&fil_var);
		return;
	}

	
	orcus_array* arr = orcus_newarray();
	orcus_int count = 0;

	orcus_filewrapper* fw = (orcus_filewrapper*)fil_var.data.p;
	if (fw->modeflags & ORCUS_FILEFLAG_READ) {
		FILE* f = fw->file;
		rewind(f);
		fseek(f, 0, SEEK_END);
		orcus_int total_len = ftell(f);
		rewind(f);
		char* buffer=(char*)malloc(total_len);
		if (!buffer && total_len) {
			orcus_raise_error(M, ORCUS_ERROR_ALLOCATION);
			return;
		}
		if (total_len) { //support for empty file reading
			fread(buffer, 1, total_len, f);
			rewind(f);
		}
		orcus_int run_end = 0;
		orcus_int run_start = 0;
		while (true) {
			if (run_end == total_len) { //end of file
				if (run_end - run_start) {
					orcus_string* s = orcus_cstring_to_mstring(buffer+ run_start, run_end -run_start);
					if (!s) {
						orcus_raise_error(M, ORCUS_ERROR_ALLOCATION);
						free(buffer);
						orcus_destroyarray(arr);
						return;
					}
					orcus_variable v;
					v.type = ORCUS_TYPE_STRING;
					v.data.p = s;
					orcus_setarray(arr, &v, count);
					count++;
				}
				break;
			}
			char cur_char=buffer[run_end];
			if (cur_char == '\n' || cur_char == '\r') {
				if (run_end - run_start) {
					orcus_string* s = orcus_cstring_to_mstring(buffer + run_start, run_end - run_start);
					if (!s) {
						orcus_raise_error(M, ORCUS_ERROR_ALLOCATION);
						free(buffer);
						orcus_destroyarray(arr);
						return;
					}
					orcus_variable v;
					v.type = ORCUS_TYPE_STRING;
					v.data.p = s;
					orcus_setarray(arr, &v, count);
					count++;
				}
				run_end++;
				run_start = run_end;
			}
			else {
				run_end++;
			}
		}
		free(buffer);

		
	}
	

	orcus_release_var(&fil_var);
	fil_var.type = ORCUS_TYPE_ARRAY;
	fil_var.data.p = arr;
	orcus_pushstack(M, &fil_var);

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out, 1);
}


void orcus_lib_io_post(orcus_state* const ORCUS_CPP_restrict M, const orcus_int args_in, const orcus_int args_out) { //send characters to stdout directly
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(M, args_in, 1)) {
		return;
	}

	orcus_variable str_var;
	orcus_popstack(M,&str_var);
	if (str_var.type != ORCUS_TYPE_STRING) {
		orcus_raise_error_nonpointer(M, ORCUS_ERROR_WRONG_TYPE, str_var.type, ORCUS_TYPE_STRING, 1);
		orcus_release_var(&str_var);
		return;
	}

	orcus_string* s = (orcus_string*)str_var.data.p;
	fwrite(s->ptr, 1, s->size, stdout);

	orcus_release_var(&str_var);

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out);
}

void orcus_lib_io_prompt(orcus_state* const ORCUS_CPP_restrict M, const orcus_int args_in, const orcus_int args_out) { //read a line from stdin
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(M, args_in, 0)) {
		return;
	}

	orcus_int sizec = 200;
	orcus_int len = 0;
	char* c = (char*)malloc(sizec);
	if (!c) {
		orcus_raise_error(M, ORCUS_ERROR_ALLOCATION);
		return;
	}


	int ch = 0;
	while ((ch = fgetc(stdin)) != EOF && ch!='\n' && ch != '\r') {
		c[len] = ch;
		len++;
		if (len >= sizec) {
			sizec += 200;
			void* n=realloc(c, sizec);
			if (!n) {
				orcus_raise_error(M, ORCUS_ERROR_ALLOCATION);
				return;
			}
			c = (char*)n;
		}
	}

	if (args_out) {
		orcus_string* s= orcus_cstring_promote_to_mstring(c, len);
		if (!s) {
			orcus_raise_error(M, ORCUS_ERROR_ALLOCATION);
			return;
		}
		orcus_variable v;
		
		v.type = ORCUS_TYPE_STRING;
		v.data.p = s;
		orcus_pushstack(M, &v);
	}
	else {
		free(c);
	}
	


	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out,1);
}



void orcus_lib_io_remove(orcus_state* const ORCUS_CPP_restrict M, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(M, args_in, 1)) {
		return;
	}

	orcus_variable dir_var;
	orcus_popstack(M, &dir_var);
	if (dir_var.type != ORCUS_TYPE_STRING) {
		orcus_raise_error_firstargpointeronly(M, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &dir_var, ORCUS_TYPE_STRING, 1);
		orcus_release_var(&dir_var);
		return;
	}
	orcus_string* fst = (orcus_string*)dir_var.data.p;

	char* cfilestr=orcus_mstring_to_cstring(fst);


	int r=remove(cfilestr);
	if (r == -1 && errno==ENOENT) {
		r = 0;
	}

	if (args_out) {
		orcus_variable out;
		out.type = ORCUS_TYPE_BOOL;
		out.data.i = r == 0 ? 1 : 0;
		orcus_pushstack(M, &out);
	}

	orcus_release_var(&dir_var);
	free(cfilestr);

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out,1);
}


void orcus_lib_io_removedir(orcus_state* const ORCUS_CPP_restrict M, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(M, args_in, 1)) {
		return;
	}

	orcus_variable dir_var;
	orcus_popstack(M, &dir_var);
	if (dir_var.type != ORCUS_TYPE_STRING) {
		orcus_raise_error_firstargpointeronly(M, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &dir_var, ORCUS_TYPE_STRING, 1);
		orcus_release_var(&dir_var);
		return;
	}
	orcus_string* fst = (orcus_string*)dir_var.data.p;

	char* cfilestr = orcus_mstring_to_cstring(fst);

#if defined(_WIN32) || defined(_WIN64)
	int r = _rmdir(cfilestr);
	if (r == -1 && errno == ENOENT) {
		r = 0;
	}
#else
	int r = rmdir(cfilestr);
	if (r == -1 && errno == ENOENT) {
		r = 0;
	}
#endif

	if (args_out) {
		orcus_variable out;
		out.type = ORCUS_TYPE_BOOL;
		out.data.i = r == 0 ? 1 : 0;
		orcus_pushstack(M, &out);
	}

	orcus_release_var(&dir_var);
	free(cfilestr);
	

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out, 1);
}




void orcus_lib_io_createdir(orcus_state* const ORCUS_CPP_restrict M, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(M, args_in, 1)) {
		return;
	}

	orcus_variable dir_var;
	orcus_popstack(M, &dir_var);
	if (dir_var.type != ORCUS_TYPE_STRING) {
		orcus_raise_error_firstargpointeronly(M, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &dir_var, ORCUS_TYPE_STRING, 1);
		orcus_release_var(&dir_var);
		return;
	}
	orcus_string* fst = (orcus_string*)dir_var.data.p;

	char* cfilestr = orcus_mstring_to_cstring(fst);
#if defined(_WIN32) || defined(_WIN64)
	int r = _mkdir(cfilestr);
	if (r == -1 && errno == EEXIST) {
		r = 0;
	}
#else
	int r = mkdir(cfilestr,0755); //rwxr-xr-x
	if (r == -1 && errno == EEXIST) {
		r = 0;
	}
#endif
	

	if (args_out) {
		orcus_variable out;
		out.type = ORCUS_TYPE_BOOL;
		out.data.i = r == 0 ? 1 : 0;
		orcus_pushstack(M, &out);
	}

	orcus_release_var(&dir_var);
	free(cfilestr);

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out, 1);
}



void orcus_lib_io_input(orcus_state* const ORCUS_CPP_restrict M, const orcus_int args_in, const orcus_int args_out) { //read a single char stdin. no newline required! (platform dependant, though. :/)
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(M, args_in, 0)) {
		return;
	}

	//got rid of it. should just be raw input. on the coder to not read it in a while loop (you can also manually check for ctrl+c)
	//orcus_variable* ck = orcus_popstack(M);

	unsigned char c[256];
	int desired_length = 1;
	int o;
#ifdef _WIN32
	o = _getch();
	c[0] = o;
	if (o == 0xE0 || 01 == 0x00) {
		desired_length = 2;
		o = _getch(); //this is a mess
		c[1] = o;
	}
#else
	termios oldt, newt;
	tcgetattr(STDIN_FILENO, &oldt);
	newt = oldt;
	newt.c_lflag &= ~(ICANON | ECHO | ISIG);
	tcsetattr(STDIN_FILENO, TCSANOW, &newt);
	desired_length = read(STDIN_FILENO, c, 0xff);
	tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
#endif

	//ctrl+c interuption.
	//if (c == '\3' ){//&& orcus_checkbool(ck) ) {
	//	M->programcounter = M->bytecode.numberofinstructions;
	//}

	//orcus_free_var(ck);

	if (args_out) {
		orcus_string* s = orcus_cstring_to_mstring((const char*)c, desired_length);
		if (!s) {
			orcus_raise_error(M, ORCUS_ERROR_ALLOCATION);
			return;
		}
		orcus_variable v;
		
		v.type = ORCUS_TYPE_STRING;
		v.data.p = s;
		orcus_pushstack(M, &v);
	}

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out, 1);
}


enum orcus_serialize_types:unsigned char{
	SERIALIZED_NIL = '\0',
	SERIALIZED_INT64,
	SERIALIZED_INT32,
	SERIALIZED_INT32UNSIGNED,
	SERIALIZED_INT16,
	SERIALIZED_INT16UNSIGNED,
	SERIALIZED_INT8,
	SERIALIZED_INT8UNSIGNED,
	SERIALIZED_FLOAT32,
	SERIALIZED_FLOAT64,
	SERIALIZED_BOOLTRUE,
	SERIALIZED_BOOLFALSE,
	SERIALIZED_STRING_SIZEEMPTY, //empty string
	SERIALIZED_STRING_SIZESINGLE, //1 character string
	SERIALIZED_STRING_SIZE8,
	SERIALIZED_STRING_SIZE16,
	SERIALIZED_STRING_SIZE32,
	SERIALIZED_STRING_SIZE64,
	SERIALIZED_ARRAY_SIZEEMPTY,
	SERIALIZED_ARRAY_SIZE8,
	SERIALIZED_ARRAY_SIZE16,
	SERIALIZED_ARRAY_SIZE32,
	SERIALIZED_ARRAY_SIZE64,
	SERIALIZED_TABLE_SIZEEMPTY,
	SERIALIZED_TABLE_SIZE8,
	SERIALIZED_TABLE_SIZE16,
	SERIALIZED_TABLE_SIZE32,
	SERIALIZED_TABLE_SIZE64,
	//SERIALIZED_PREP_FWD_REF, //store a variable for later re-use. the serializer needs to keep proper attention that these are ordered correctly. removed, this is now done automatically.
	SERIALIZED_READ_FWD_REF8, //read a stored variable, with a number of uint8
	SERIALIZED_READ_FWD_REF16,
	SERIALIZED_READ_FWD_REF32,
	SERIALIZED_READ_FWD_REF64, //god help you if you're somehow using this
};

const size_t char_array_blocksize = 16;
inline bool check_chars_preallocation(unsigned char** chars, orcus_int* num_chars, orcus_int* chars_allocated, orcus_int chars_requested) {
	orcus_int defecit = (*num_chars) + chars_requested - (*chars_allocated);
	if (defecit>0) {
		orcus_int blocks_needed = (defecit + char_array_blocksize - 1) / char_array_blocksize;
		void* nptr=realloc(*chars, (size_t)((*chars_allocated) + (char_array_blocksize * blocks_needed) ) );
		if (!nptr)return false;
		*chars = (unsigned char*)nptr;
		(*chars_allocated) += char_array_blocksize * blocks_needed;
	}
	return true;
}

//writes data, in little endian format. takes an 8-byte wide value pointer.
inline bool serial_write_var_64(const void* data, unsigned char** chars, orcus_int* num_chars, orcus_int* chars_allocated) {
	if (!check_chars_preallocation(chars, num_chars, chars_allocated, sizeof(uint64_t)))return false;
	uint64_t data_value; //want int so we can do bitmath on it.
	memcpy(&data_value, data, sizeof(uint64_t));
	for (size_t n = 0; n < sizeof(uint64_t); n++) {
		(*chars)[*num_chars] = (data_value>>(n<<3)) & 0xFF;//n*8
		(*num_chars)++;
	}
	return true;
}
//takes an 4-byte wide value pointer.
inline bool serial_write_var_32(const void* data, unsigned char** chars, orcus_int* num_chars, orcus_int* chars_allocated) {
	if (!check_chars_preallocation(chars, num_chars, chars_allocated, sizeof(uint32_t)))return false;
	uint32_t data_value; //want int so we can do bitmath on it.
	memcpy(&data_value, data, sizeof(uint32_t));
	for (size_t n = 0; n < sizeof(uint32_t); n++) {
		(*chars)[*num_chars] = (data_value >> (n << 3)) & 0xFF;//n*8
		(*num_chars)++;
	}
	return true;
}
//takes an 2-byte wide value pointer.
inline bool serial_write_var_16(const void* data, unsigned char** chars, orcus_int* num_chars, orcus_int* chars_allocated) {
	if (!check_chars_preallocation(chars, num_chars, chars_allocated, sizeof(uint16_t)))return false;
	uint16_t data_value; //want int so we can do bitmath on it.
	memcpy(&data_value, data, sizeof(uint16_t));
	for (size_t n = 0; n < sizeof(uint16_t); n++) {
		(*chars)[*num_chars] = (data_value >> (n << 3)) & 0xFF;//n*8
		(*num_chars)++;
	}
	return true;
}

inline orcus_uint check_pointer_serial(const orcus_variable* ptr, const orcus_uint* num_pointers_covered, orcus_variable** pointers_covered) {
	if (ptr->type == ORCUS_TYPE_STRING) {
		for (orcus_uint i = 0; i < (*num_pointers_covered); i++) {
			if ((*pointers_covered)[i].type == ORCUS_TYPE_STRING && orcus_mstrings_equal( (orcus_string*)((*pointers_covered)[i].data.p) , (orcus_string*)ptr->data.p)) {
				return i + 1;
			}
		}
	}
	else if (orcus_type_is_complex(ptr->type)) {
		for (orcus_uint i = 0; i < (*num_pointers_covered); i++) {
			if ((*pointers_covered)[i].type==ptr->type && (*pointers_covered)[i].data.p == ptr->data.p) {
				return i + 1;
			}
		}
	}
	
	return 0;
}

inline bool add_serial_pointer(const orcus_variable* ptr, orcus_uint* num_pointers_covered, orcus_variable** pointers_covered) {
	if ((*num_pointers_covered) % char_array_blocksize == 0) { //only reallocate every 16 to save speed, probly.
		void* nptr = realloc(*pointers_covered, sizeof(orcus_variable) * ((*num_pointers_covered) + char_array_blocksize));
		if (!nptr)return false;
		*pointers_covered = (orcus_variable*)nptr;
	}

	(*pointers_covered)[*num_pointers_covered] = *ptr;

	(*num_pointers_covered)++;
	return true;
}

inline bool can_serialize_var(const orcus_variable* var) {
	switch (var->type) {
	case ORCUS_TYPE_NIL:
	case ORCUS_TYPE_INT:
	case ORCUS_TYPE_FLOAT:
	case ORCUS_TYPE_BOOL:
	case ORCUS_TYPE_STRING:
	case ORCUS_TYPE_ARRAY:
	case ORCUS_TYPE_TABLE:
		return true;
	default:
		return false;
	}
}

inline bool serialize_var_isreferencable(const orcus_variable* var) {
	switch (var->type) {
	case ORCUS_TYPE_STRING:
	case ORCUS_TYPE_ARRAY:
	case ORCUS_TYPE_TABLE:
		return true;
	case ORCUS_TYPE_NIL:
	case ORCUS_TYPE_INT:
	case ORCUS_TYPE_FLOAT:
	case ORCUS_TYPE_BOOL:
	case ORCUS_TYPE_FILE:
	case ORCUS_TYPE_THREAD:
	case ORCUS_TYPE_FUNCTION:
	case ORCUS_TYPE_CFUNC:
		return false;
	default:
		return false;
	}
}

orcus_uint array_num_filled_elements(orcus_array* arr) {
	orcus_uint n = 0;
	if (arr->values) {
#ifdef ORCUS_64BIT
		for (int i1 = 0; i1 < ORCUS_SIZE_SUBARRAY_1; i1++) {
			orcus_variable***** const st1 = arr->values[i1];
			if (!st1)continue;
			for (int i2 = 0; i2 < ORCUS_SIZE_SUBARRAY_2; i2++) {
				orcus_variable**** const st2 = st1[i2];
				if (!st2)continue;
				for (int i3 = 0; i3 < ORCUS_SIZE_SUBARRAY_3; i3++) {
					orcus_variable*** const st3 = st2[i3];
					if (!st3)continue;
					for (int i4 = 0; i4 < ORCUS_SIZE_SUBARRAY_4; i4++) {
						orcus_variable** const st4 = st3[i4];
						if (!st4)continue;
						for (int i5 = 0; i5 < ORCUS_SIZE_SUBARRAY_5; i5++) {
							orcus_variable* const st5 = st4[i5];
							if (!st5)continue;
							for (int i6 = 0; i6 < ORCUS_SIZE_SUBARRAY_6; i6++) {
								orcus_variable const var = st5[i6];
#else
		for (int i1 = 0; i1 < ORCUS_SIZE_SUBARRAY_1; i1++) {
			orcus_variable** const st1 = arr->values[i1];
			if (!st1)continue;
			for (int i2 = 0; i2 < ORCUS_SIZE_SUBARRAY_2; i2++) {
				orcus_variable* const st2 = st1[i2];
				if (!st2)continue;
				for (int i3 = 0; i3 < ORCUS_SIZE_SUBARRAY_3; i3++) {
					orcus_variable const var = st2[i3];
#endif
					if (can_serialize_var(&var) && var.type) {
						n++;
					}

#ifdef ORCUS_64BIT
				}
			}
		}
							}
						}
					}
#else
				}
			}
		}
#endif				
	}
	return n;
}

orcus_uint table_num_filled_elements(orcus_table* tab) {
	orcus_uint n = 0;
	for (orcus_type t = 0; t < ORCUS_NUMBER_OF_TYPES; t++) {
		orcus_subtable st = tab->data[t];
		for (orcus_int i = 0; i < st.size; i++) {
			if(can_serialize_var(st.values+i) && can_serialize_var(st.keys + i) && st.values[i].type)n++;
		}
	}
	return n;
}

bool orcus_serialize_variable(const orcus_variable* var, unsigned char** chars,orcus_int* num_chars,orcus_int* chars_allocated, orcus_variable** pointerscovered,orcus_uint* num_pointers_covered) {
	
	switch (var->type) {
		case ORCUS_TYPE_INT:
			if (var->data.i<= SCHAR_MAX && var->data.i >= SCHAR_MIN) {
				if (!check_chars_preallocation(chars, num_chars, chars_allocated, 2))return false;
				(*chars)[*num_chars] = SERIALIZED_INT8;
				(*num_chars)++;
				(*chars)[*num_chars] = (signed char)var->data.i;
				(*num_chars)++;
				return true;
			}
			else if (var->data.i<=UCHAR_MAX && var->data.i>=0) {
				if (!check_chars_preallocation(chars, num_chars, chars_allocated, 2))return false;
				(*chars)[*num_chars] = SERIALIZED_INT8UNSIGNED;
				(*num_chars)++;
				(*chars)[*num_chars] = (unsigned char)var->data.i;
				(*num_chars)++;
				return true;
			}
			else if (var->data.i<= SHRT_MAX && var->data.i >= SHRT_MIN) {
				if (!check_chars_preallocation(chars, num_chars, chars_allocated, 3))return false;
				(*chars)[*num_chars] = SERIALIZED_INT16;
				(*num_chars)++;
				short data = (short)var->data.i;
				return serial_write_var_16(&data, chars, num_chars, chars_allocated);
			}
			else if (var->data.i <= USHRT_MAX && var->data.i >= 0) {
				if (!check_chars_preallocation(chars, num_chars, chars_allocated, 3))return false;
				(*chars)[*num_chars] = SERIALIZED_INT16UNSIGNED;
				(*num_chars)++;
				unsigned short data = (unsigned short)var->data.u;
				return serial_write_var_16(&data, chars, num_chars, chars_allocated);
			}
			else if (var->data.i<= INT_MAX && var->data.i >= INT_MIN) {
				if (!check_chars_preallocation(chars, num_chars, chars_allocated, 5))return false;
				(*chars)[*num_chars] = SERIALIZED_INT32;
				(*num_chars)++;
				int data = (int)var->data.i;
				return serial_write_var_32(&data, chars, num_chars, chars_allocated);
			}
			else if (var->data.i <= UINT_MAX && var->data.i >= 0) {
				if (!check_chars_preallocation(chars, num_chars, chars_allocated, 5))return false;
				(*chars)[*num_chars] = SERIALIZED_INT32UNSIGNED;
				(*num_chars)++;
				unsigned int data = (unsigned int)var->data.u;
				return serial_write_var_32(&data, chars, num_chars, chars_allocated);
			}
			else {
				if (!check_chars_preallocation(chars, num_chars, chars_allocated, 9))return false;
				(*chars)[*num_chars] = SERIALIZED_INT64;
				(*num_chars)++;
				return serial_write_var_64(&(var->data.u), chars, num_chars, chars_allocated);
			}
			return false;
		case ORCUS_TYPE_FLOAT:
#ifdef ORCUS_64BIT
			if (!check_chars_preallocation(chars, num_chars, chars_allocated, 9))return false;
			(*chars)[*num_chars] = SERIALIZED_FLOAT64;
			(*num_chars)++;
			return serial_write_var_64(&(var->data.f), chars, num_chars, chars_allocated);
#else
			if (!check_chars_preallocation(chars, num_chars, chars_allocated, 5))return false;
			(*chars)[*num_chars] = SERIALIZED_FLOAT32;
			(*num_chars)++;
			return serial_write_var_32(&(var->data.f), chars, num_chars, chars_allocated);
#endif
			return false;
		case ORCUS_TYPE_BOOL:
			if (!check_chars_preallocation(chars, num_chars, chars_allocated, 1))return false;
			(*chars)[*num_chars] = var->data.i ? SERIALIZED_BOOLTRUE : SERIALIZED_BOOLFALSE;
			(*num_chars)++;
			return true;
		case ORCUS_TYPE_STRING:
			{
			orcus_string* str=(orcus_string*)var->data.p;

			if (!add_serial_pointer(var, num_pointers_covered, pointerscovered))return false;
			//(*chars)[*num_chars] = SERIALIZED_PREP_FWD_REF;
			//(*num_chars)++;

			if (!str->size) {
				if (!check_chars_preallocation(chars, num_chars, chars_allocated, 1))return false;
				(*chars)[*num_chars] = SERIALIZED_STRING_SIZEEMPTY;
				(*num_chars)++;
				return true;
			}
			else if (str->size == 1) {
				if (!check_chars_preallocation(chars, num_chars, chars_allocated, 2))return false;
				(*chars)[*num_chars] = SERIALIZED_STRING_SIZESINGLE;
				(*num_chars)++;
				(*chars)[*num_chars] = str->ptr[0];
				(*num_chars)++;
				return true;
			}
			else if (str->size <= UCHAR_MAX) {
				if (!check_chars_preallocation(chars, num_chars, chars_allocated, str->size+2))return false;
				(*chars)[*num_chars] = SERIALIZED_STRING_SIZE8;
				(*num_chars)++;
				*(unsigned char*)(*chars + *num_chars) = (unsigned char)str->size;
				(*num_chars)++;
				memcpy(*chars + *num_chars, str->ptr, str->size);
				(*num_chars)+=str->size;
				return true;
			}
			else if (str->size <= USHRT_MAX) {
				if (!check_chars_preallocation(chars, num_chars, chars_allocated, str->size + 3))return false;
				(*chars)[*num_chars] = SERIALIZED_STRING_SIZE16;
				(*num_chars)++;
				unsigned short data = (unsigned short)str->size;
				serial_write_var_16(&data, chars, num_chars, chars_allocated);
				memcpy(*chars + *num_chars, str->ptr, str->size);
				(*num_chars) += str->size;
				return true;
			}
			else if (str->size <= UINT_MAX) {
				if (!check_chars_preallocation(chars, num_chars, chars_allocated, str->size + 5))return false;
				(*chars)[*num_chars] = SERIALIZED_STRING_SIZE32;
				(*num_chars)++;
				unsigned int data = (unsigned int)str->size;
				serial_write_var_32(&data, chars, num_chars, chars_allocated);
				memcpy(*chars + *num_chars, str->ptr, str->size);
				(*num_chars) += str->size;
				return true;
			}
			else {
				if (!check_chars_preallocation(chars, num_chars, chars_allocated, str->size + 9))return false;
				(*chars)[*num_chars] = SERIALIZED_STRING_SIZE64;
				(*num_chars)++;
				serial_write_var_64(&str->size, chars, num_chars, chars_allocated);
				memcpy(*chars + *num_chars, str->ptr, str->size);
				(*num_chars) += str->size;
				return true;
			}
			}
			return false;
		case ORCUS_TYPE_ARRAY:
			//if (check_pointer_serial(var->data.p, num_pointers_covered, pointerscovered))return true;
			{
			orcus_array* arr = (orcus_array*)var->data.p;
			orcus_uint num_elements= array_num_filled_elements(arr);
			if (!check_chars_preallocation(chars, num_chars, chars_allocated, 1 + sizeof(orcus_int) + (num_elements*2) ))return false;
			if (!add_serial_pointer(var, num_pointers_covered, pointerscovered))return false;
			//(*chars)[*num_chars] = SERIALIZED_PREP_FWD_REF;
			//(*num_chars)++;
			if (!num_elements) {//empty array
				(*chars)[*num_chars] = SERIALIZED_ARRAY_SIZEEMPTY;
				(*num_chars)++;
			}
			else if (num_elements <= UCHAR_MAX) {
				(*chars)[*num_chars] = SERIALIZED_ARRAY_SIZE8;
				(*num_chars)++;
				(*chars)[*num_chars] = (unsigned char)num_elements;
				(*num_chars)++;
			}
			else if (num_elements <= USHRT_MAX) {
				(*chars)[*num_chars] = SERIALIZED_ARRAY_SIZE16;
				(*num_chars)++;
				unsigned short data = (unsigned short)num_elements;
				if (!serial_write_var_16(&data, chars, num_chars, chars_allocated))return false;
			}
			else if (num_elements <= UINT_MAX) {
				(*chars)[*num_chars] = SERIALIZED_ARRAY_SIZE32;
				(*num_chars)++;
				unsigned int data = (unsigned int)num_elements;
				if (!serial_write_var_32(&data, chars, num_chars, chars_allocated))return false;
			}
			else {
				(*chars)[*num_chars] = SERIALIZED_ARRAY_SIZE64;
				(*num_chars)++;
				if (!serial_write_var_64(&num_elements, chars, num_chars, chars_allocated))return false;
			}
		
			
			if (arr->values) {
#ifdef ORCUS_64BIT
				for (int i1 = 0; i1 < ORCUS_SIZE_SUBARRAY_1; i1++) {
					orcus_variable***** const st1 = arr->values[i1];
					if (!st1)continue;
					for (int i2 = 0; i2 < ORCUS_SIZE_SUBARRAY_2; i2++) {
						orcus_variable**** const st2 = st1[i2];
						if (!st2)continue;
						for (int i3 = 0; i3 < ORCUS_SIZE_SUBARRAY_3; i3++) {
							orcus_variable*** const st3 = st2[i3];
							if (!st3)continue;
							for (int i4 = 0; i4 < ORCUS_SIZE_SUBARRAY_4; i4++) {
								orcus_variable** const st4 = st3[i4];
								if (!st4)continue;
								for (int i5 = 0; i5 < ORCUS_SIZE_SUBARRAY_5; i5++) {
									orcus_variable* const st5 = st4[i5];
									if (!st5)continue;
									for (int i6 = 0; i6 < ORCUS_SIZE_SUBARRAY_6; i6++) {
										orcus_variable const var = st5[i6];
										const orcus_int index = orcus_reconstruct_array_index(i1, i2, i3, i4, i5, i6);
#else
				for (int i1 = 0; i1 < ORCUS_SIZE_SUBARRAY_1; i1++) {
					orcus_variable** const st1 = arr->values[i1];
					if (!st1)continue;
					for (int i2 = 0; i2 < ORCUS_SIZE_SUBARRAY_2; i2++) {
						orcus_variable* const st2 = st1[i2];
						if (!st2)continue;
						for (int i3 = 0; i3 < ORCUS_SIZE_SUBARRAY_3; i3++) {
							orcus_variable const var = st2[i3];
							const orcus_int index = orcus_reconstruct_array_index(i1, i2, i3);
#endif
							if (can_serialize_var(&var) && var.type) {
								orcus_variable indexvar;
								indexvar.type = ORCUS_TYPE_INT;
								indexvar.data.i = index;

								if (!orcus_serialize_variable(&indexvar, chars, num_chars, chars_allocated, pointerscovered, num_pointers_covered))return false;

								if (serialize_var_isreferencable(&var)) {
									orcus_uint n = (check_pointer_serial(&var, num_pointers_covered, pointerscovered));
									if (n) {
										if (!check_chars_preallocation(chars, num_chars, chars_allocated, 9))return false;
										n--;
										if (n <= UCHAR_MAX) {
											unsigned char d = (unsigned char)n;
											(*chars)[*num_chars] = SERIALIZED_READ_FWD_REF8;
											(*num_chars)++;
											(*chars)[*num_chars] = d;
											(*num_chars)++;
										}else if (n <= USHRT_MAX) {
											unsigned short d = (unsigned short)n;
											(*chars)[*num_chars] = SERIALIZED_READ_FWD_REF16;
											(*num_chars)++;
											if (!serial_write_var_16(&d, chars, num_chars, chars_allocated))return false;
										}else if (n <= UINT_MAX) {
											unsigned int d = (unsigned int)n;
											(*chars)[*num_chars] = SERIALIZED_READ_FWD_REF32;
											(*num_chars)++;
											if (!serial_write_var_32(&d, chars, num_chars, chars_allocated))return false;
										}
										else {
											uint64_t d = (uint64_t)n;
											(*chars)[*num_chars] = SERIALIZED_READ_FWD_REF64;
											(*num_chars)++;
											if (!serial_write_var_64(&d, chars, num_chars, chars_allocated))return false;
										}
									}
									else {
										if (!orcus_serialize_variable(&var, chars, num_chars, chars_allocated, pointerscovered, num_pointers_covered))return false;
									}
								}
								else {

									if (!orcus_serialize_variable(&var, chars, num_chars, chars_allocated, pointerscovered, num_pointers_covered))return false;
								}
								
							}

#ifdef ORCUS_64BIT
						}
					}
				}
									}
								}
							}
#else
						}
					}
				}
#endif				
			}
			return true;
			}
			return false;
		case ORCUS_TYPE_TABLE:
			//if (check_pointer_serial(var->data.p, num_pointers_covered, pointerscovered))return true;
			{
				orcus_table* tab = (orcus_table*)var->data.p;
				orcus_uint num_elements = table_num_filled_elements(tab);

				if (!check_chars_preallocation(chars, num_chars, chars_allocated, 1 + sizeof(orcus_int) + (num_elements*2)))return false;
				if (!add_serial_pointer(var, num_pointers_covered, pointerscovered))return false;
				//(*chars)[*num_chars] = SERIALIZED_PREP_FWD_REF;
				//(*num_chars)++;

				if (!num_elements) {//empty array
					(*chars)[*num_chars] = SERIALIZED_TABLE_SIZEEMPTY;
					(*num_chars)++;
				}
				else if (num_elements <= UCHAR_MAX) {
					(*chars)[*num_chars] = SERIALIZED_TABLE_SIZE8;
					(*num_chars)++;
					(*chars)[*num_chars] = (unsigned char)num_elements;
					(*num_chars)++;
				}
				else if (num_elements <= USHRT_MAX) {
					(*chars)[*num_chars] = SERIALIZED_TABLE_SIZE16;
					(*num_chars)++;
					unsigned short data = (unsigned short)num_elements;
					if (!serial_write_var_16(&data, chars, num_chars, chars_allocated))return false;
				}
				else if (num_elements <= UINT_MAX) {
					(*chars)[*num_chars] = SERIALIZED_TABLE_SIZE32;
					(*num_chars)++;
					unsigned int data = (unsigned int)num_elements;
					if (!serial_write_var_32(&data, chars, num_chars, chars_allocated))return false;
				}
				else {
					(*chars)[*num_chars] = SERIALIZED_TABLE_SIZE64;
					(*num_chars)++;
					if (!serial_write_var_64(&num_elements, chars, num_chars, chars_allocated))return false;
				}

				for (orcus_type t = 0; t < ORCUS_NUMBER_OF_TYPES; t++) {
					orcus_subtable st = tab->data[t];
					for (orcus_int i = 0; i < st.size; i++) {
						if (can_serialize_var(st.values+i) && can_serialize_var(st.keys + i) && st.values[i].type) {
							if(serialize_var_isreferencable(st.keys+i)){
								orcus_uint n = (check_pointer_serial(st.keys+i, num_pointers_covered, pointerscovered));
								if (n) {
									if (!check_chars_preallocation(chars, num_chars, chars_allocated, 9))return false;
									n--;
									if (n <= UCHAR_MAX) {
										unsigned char d = (unsigned char)n;
										(*chars)[*num_chars] = SERIALIZED_READ_FWD_REF8;
										(*num_chars)++;
										(*chars)[*num_chars] = d;
										(*num_chars)++;
									}
									else if (n <= USHRT_MAX) {
										unsigned short d = (unsigned short)n;
										(*chars)[*num_chars] = SERIALIZED_READ_FWD_REF16;
										(*num_chars)++;
										if (!serial_write_var_16(&d, chars, num_chars, chars_allocated))return false;
									}
									else if (n <= UINT_MAX) {
										unsigned int d = (unsigned int)n;
										(*chars)[*num_chars] = SERIALIZED_READ_FWD_REF32;
										(*num_chars)++;
										if (!serial_write_var_32(&d, chars, num_chars, chars_allocated))return false;
									}
									else {
										uint64_t d = (uint64_t)n;
										(*chars)[*num_chars] = SERIALIZED_READ_FWD_REF64;
										(*num_chars)++;
										if (!serial_write_var_64(&d, chars, num_chars, chars_allocated))return false;
									}
								}
								else {
									if (!orcus_serialize_variable(st.keys + i, chars, num_chars, chars_allocated, pointerscovered, num_pointers_covered))return false;
								}
							}
							else {
								if (!orcus_serialize_variable(st.keys + i, chars, num_chars, chars_allocated, pointerscovered, num_pointers_covered))return false;
							}

							if (serialize_var_isreferencable(st.values + i)) {
								orcus_uint n = (check_pointer_serial(st.values+i, num_pointers_covered, pointerscovered));
								if (n) {
									if (!check_chars_preallocation(chars, num_chars, chars_allocated, 9))return false;
									n--;
									if (n <= UCHAR_MAX) {
										unsigned char d = (unsigned char)n;
										(*chars)[*num_chars] = SERIALIZED_READ_FWD_REF8;
										(*num_chars)++;
										(*chars)[*num_chars] = d;
										(*num_chars)++;
									}
									else if (n <= USHRT_MAX) {
										unsigned short d = (unsigned short)n;
										(*chars)[*num_chars] = SERIALIZED_READ_FWD_REF16;
										(*num_chars)++;
										if (!serial_write_var_16(&d, chars, num_chars, chars_allocated))return false;
									}
									else if (n <= UINT_MAX) {
										unsigned int d = (unsigned int)n;
										(*chars)[*num_chars] = SERIALIZED_READ_FWD_REF32;
										(*num_chars)++;
										if (!serial_write_var_32(&d, chars, num_chars, chars_allocated))return false;
									}
									else {
										uint64_t d = (uint64_t)n;
										(*chars)[*num_chars] = SERIALIZED_READ_FWD_REF64;
										(*num_chars)++;
										if (!serial_write_var_64(&d, chars, num_chars, chars_allocated))return false;
									}
								}
								else {
									if (!orcus_serialize_variable(st.values + i, chars, num_chars, chars_allocated, pointerscovered, num_pointers_covered))return false;
								}
							}
							else {
								if (!orcus_serialize_variable(st.values + i, chars, num_chars, chars_allocated, pointerscovered, num_pointers_covered))return false;
							}
							
							
						}

					}
				}

				return true;
			}
			return false;
		case ORCUS_TYPE_NIL:
		default:
			if (!check_chars_preallocation(chars, num_chars, chars_allocated, 1))return false;
			(*chars)[*num_chars] = SERIALIZED_NIL;
			(*num_chars)++;
			return true;
	}
	return false;
}


void orcus_lib_io_serialize(orcus_state* const ORCUS_CPP_restrict M, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(M, args_in, 1)) {
		ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out);
		return;
	}
	if (!args_out) {
		orcus_discard_top_of_stack(M);
		return;
	}

	orcus_variable in;
	orcus_popstack(M, &in);
	orcus_variable out;

	unsigned char* chars = nullptr;
	orcus_int num_chars=0;
	orcus_int chars_allocated=0;
	orcus_variable* pointerscovered = nullptr;
	orcus_uint num_pointers_covered = 0;


	if (orcus_serialize_variable(&in, &chars, &num_chars, &chars_allocated, &pointerscovered, &num_pointers_covered)) {
		orcus_string* str=(orcus_string*)malloc(sizeof(orcus_string));
		if (!str) {
			free(chars);
			free(pointerscovered);
			orcus_raise_error_nonpointer(M, ORCUS_ERROR_ALLOCATION);
			return;
		}
		str->ptr = (char*)chars;
		str->constant = false;
		str->references = 1;
		str->size = num_chars;
		out.data.p = str;
		out.type = ORCUS_TYPE_STRING;
	}
	else {
		free(chars);
		free(pointerscovered);
		out.type = ORCUS_TYPE_NIL;
		out.data.i = 0;
	}

	orcus_pushstack(M,&out);

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out, 1);
}


inline bool deser_chars_avalible(orcus_int size,orcus_int position,orcus_int requested) {
#ifdef ORCUS_DEBUG 
	if (!(position + requested <= size)) {
		printf("deserialize failed to find needed chars! we need %zi more, but only have %zi remaining\n",requested,size-position);
	}
#endif
	return position + requested <= size;
}

inline bool deserial_add_variable_ref(orcus_variable* var, orcus_variable** storedvars, orcus_uint* num_stored_vars, orcus_uint* position_set_out=nullptr) {
	if (((*num_stored_vars) % 0xFF) == 0) {
		orcus_variable* nptr = (orcus_variable*)realloc(*storedvars, sizeof(orcus_variable) * ((*num_stored_vars) + 0xFF));
		if (!nptr)return false;
		*storedvars = nptr;
	}

	if(position_set_out)*position_set_out = *num_stored_vars;

	(*storedvars)[*num_stored_vars] = *var;
	(*num_stored_vars)++;
	return true;
}

//reads data, in little endian format. sets the variable's integer data to this.
inline bool deserial_read_var_64(void* out, const unsigned char* chars, const orcus_int size, orcus_int* position) {
	if (!deser_chars_avalible(size,*position,sizeof(uint64_t) ))return false;
	uint64_t data=0;
	for (size_t n = sizeof(uint64_t); n > 0; n--) {
		data <<= 8;
		data |= chars[(*position)+n-1];
	}
	(*position) += sizeof(uint64_t);
	memcpy(out, &data, sizeof(uint64_t));
	return true;
}
inline bool deserial_read_var_32(void* out, const unsigned char* chars, const orcus_int size, orcus_int* position) {
	if (!deser_chars_avalible(size, *position, sizeof(uint32_t)))return false;
	uint32_t data = 0;
	for (size_t n = sizeof(uint32_t); n > 0; n--) {
		data <<= 8;
		data |= chars[(*position) + n - 1];
	}
	(*position) += sizeof(uint32_t);
	memcpy(out, &data, sizeof(uint32_t));
	return true;
}
inline bool deserial_read_var_16(void* out, const unsigned char* chars, const orcus_int size, orcus_int* position) {
	if (!deser_chars_avalible(size, *position, sizeof(uint16_t)))return false;
	uint16_t data = 0;
	for (size_t n = sizeof(uint16_t); n > 0; n--) {
		data <<= 8;
		data |= chars[(*position) + n - 1];
	}
	(*position) += sizeof(uint16_t);
	memcpy(out, &data, sizeof(uint16_t));
	return true;
}

bool orcus_deserialize_variable(orcus_variable* out,const unsigned char* chars,const orcus_int size,orcus_int* position, orcus_variable** storedvars,orcus_uint* num_stored_vars) {
	if (!deser_chars_avalible(size, *position, 1))return false;
	unsigned char cur_char = chars[*position];
	switch (cur_char) {
		case SERIALIZED_NIL:
			out->data.i = 0;
			out->type = ORCUS_TYPE_NIL;
			(*position)++;
			return true;
		case SERIALIZED_BOOLFALSE:
			out->data.i = 0;
			out->type = ORCUS_TYPE_BOOL;
			(*position)++;
			return true;
		case SERIALIZED_BOOLTRUE:
			out->data.i = 1;
			out->type = ORCUS_TYPE_BOOL;
			(*position)++;
			return true;
		case SERIALIZED_INT8:
			(*position)++;
			if(!deser_chars_avalible(size, *position, 1))return false;
			out->data.i = *(signed char*)(chars+*position);
			out->type = ORCUS_TYPE_INT;
			(*position)++;
			return true;
		case SERIALIZED_INT8UNSIGNED:
			(*position)++;
			if (!deser_chars_avalible(size, *position, 1))return false;
			out->data.u = *(unsigned char*)(chars + *position);
			out->type = ORCUS_TYPE_INT;
			(*position)++;
			return true;
		case SERIALIZED_INT16:
			(*position)++;
			{
				short data;
				if (!deserial_read_var_16(&data, chars, size, position))return false;
				out->type = ORCUS_TYPE_INT;
				out->data.i = data;
			}
			return true;
		case SERIALIZED_INT16UNSIGNED:
			(*position)++;
			{
				unsigned short data;
				if (!deserial_read_var_16(&data, chars, size, position))return false;
				out->type = ORCUS_TYPE_INT;
				out->data.u = data;
			}
			return true;
		case SERIALIZED_INT32:
			(*position)++;
			{
				int data;
				if (!deserial_read_var_32(&data, chars, size, position))return false;
				out->type = ORCUS_TYPE_INT;
				out->data.i = data;
			}
			return true;
		case SERIALIZED_INT32UNSIGNED:
			(*position)++;
			{
				unsigned int data;
				if (!deserial_read_var_32(&data, chars, size, position))return false;
				out->type = ORCUS_TYPE_INT;
				out->data.u = data;
			}
			return true;
		case SERIALIZED_INT64:
			(*position)++;
			{
				int64_t data;
				if (!deserial_read_var_64(&data, chars, size, position))return false;
				out->type = ORCUS_TYPE_INT;
				out->data.i = data;
			}
			return true;
		case SERIALIZED_FLOAT32:
			(*position)++;
			{
				float data;
				if (!deserial_read_var_32(&data, chars, size, position))return false;
				out->type = ORCUS_TYPE_FLOAT;
				out->data.f = data;
			}
			return true;
		case SERIALIZED_FLOAT64:
			(*position)++;
			{
				double data;
				if (!deserial_read_var_64(&data, chars, size, position))return false;
				out->type = ORCUS_TYPE_FLOAT;
				out->data.f = data;
			}
			return true;
		case SERIALIZED_STRING_SIZEEMPTY:
			{
			(*position)++;
			orcus_string* str = (orcus_string*)malloc(sizeof(orcus_string));
			if (!str)return false;
			memset(str, 0, sizeof(orcus_string));
			str->references = 0;
			out->type = ORCUS_TYPE_STRING;
			out->data.p = str;
			}
			if (!deserial_add_variable_ref(out, storedvars, num_stored_vars))return false;
			return true;
		case SERIALIZED_STRING_SIZESINGLE:
		{
			(*position)++;
			if (!deser_chars_avalible(size, *position, 1))return false;
			orcus_string* str = (orcus_string*)malloc(sizeof(orcus_string));
			if (!str)return false;
			memset(str, 0, sizeof(orcus_string));
			str->references = 0;
			str->size = 1;
			str->ptr = (char*)malloc(1);
			if (!str->ptr) { free(str); return false; }
			str->ptr[0] = chars[*position];
			(*position)++;
			out->type = ORCUS_TYPE_STRING;
			out->data.p = str;
		}
			if (!deserial_add_variable_ref(out, storedvars, num_stored_vars))return false;
			return true;
		case SERIALIZED_STRING_SIZE8:
		{
			(*position)++;

			if (!deser_chars_avalible(size, *position, 1))return false;
			orcus_int needed_size=*(unsigned char*)(chars+*position);
			(*position)++;

			if (!deser_chars_avalible(size, *position, needed_size))return false;
			orcus_string* str = (orcus_string*)malloc(sizeof(orcus_string));
			if (!str)return false;
			memset(str, 0, sizeof(orcus_string));
			str->references = 0;
			str->size = needed_size;
			str->ptr = (char*)malloc(needed_size);
			if (!str->ptr) { free(str); return false; }
			memcpy(str->ptr, chars + *position, needed_size);
			(*position) += needed_size;
			out->type = ORCUS_TYPE_STRING;
			out->data.p = str;
		}
		if (!deserial_add_variable_ref(out, storedvars, num_stored_vars))return false;
			return true;
		case SERIALIZED_STRING_SIZE16:
		{
			(*position)++;

			unsigned short data;
			if (!deserial_read_var_16(&data, chars, size, position))return false;
			orcus_int needed_size = data;
			(*position)+= sizeof(short);

			if (!deser_chars_avalible(size, *position, needed_size))return false;
			orcus_string* str = (orcus_string*)malloc(sizeof(orcus_string));
			if (!str)return false;
			memset(str, 0, sizeof(orcus_string));
			str->references = 0;
			str->size = needed_size;
			str->ptr = (char*)malloc(needed_size);
			if (!str->ptr) { free(str); return false; }
			memcpy(str->ptr, chars + *position, needed_size);
			(*position) += needed_size;
			out->type = ORCUS_TYPE_STRING;
			out->data.p = str;
		}
		if (!deserial_add_variable_ref(out, storedvars, num_stored_vars))return false;
			return true;
		case SERIALIZED_STRING_SIZE32:
		{
			(*position)++;

			unsigned int data;
			if (!deserial_read_var_32(&data, chars, size, position))return false;
			orcus_int needed_size = data;
			(*position) += sizeof(int);

			if (!deser_chars_avalible(size, *position, needed_size))return false;
			orcus_string* str = (orcus_string*)malloc(sizeof(orcus_string));
			if (!str)return false;
			memset(str, 0, sizeof(orcus_string));
			str->references = 0;
			str->size = needed_size;
			str->ptr = (char*)malloc(needed_size);
			if (!str->ptr) { free(str); return false; }
			memcpy(str->ptr, chars + *position, needed_size);
			(*position) += needed_size;
			out->type = ORCUS_TYPE_STRING;
			out->data.p = str;
		}
			if (!deserial_add_variable_ref(out, storedvars, num_stored_vars))return false;
			return true;
#ifdef ORCUS_64BIT //a 32 bit system won't be able to handle this, so we don't include this, which will result in it failing, which it will either way.
		case SERIALIZED_STRING_SIZE64:

		{
			(*position)++;

			uint64_t data;
			if (!deserial_read_var_64(&data, chars, size, position))return false;
			orcus_int needed_size = data;
			(*position) += sizeof(uint64_t);

			if (!deser_chars_avalible(size, *position, needed_size))return false;
			orcus_string* str = (orcus_string*)malloc(sizeof(orcus_string));
			if (!str)return false;
			memset(str, 0, sizeof(orcus_string));
			str->references = 0;
			str->size = needed_size;
			str->ptr = (char*)malloc(needed_size);
			if (!str->ptr) { free(str); return false; }
			memcpy(str->ptr, chars + *position, needed_size);
			(*position) += needed_size;
			out->type = ORCUS_TYPE_STRING;
			out->data.p = str;
		}
			if (!deserial_add_variable_ref(out, storedvars, num_stored_vars))return false;
			return true;
#endif
		{
			orcus_int asize;
		case SERIALIZED_ARRAY_SIZEEMPTY:
			(*position)++;
			asize = 0;
			goto array_shared_code;
		case SERIALIZED_ARRAY_SIZE8:
			(*position)++;
			asize = (orcus_int)chars[*position];
			(*position)++;
			goto array_shared_code;
		case SERIALIZED_ARRAY_SIZE16:
			(*position)++;
			{
				unsigned short data;
				if (!deserial_read_var_16(&data, chars, size, position))return false;
				asize = data;
			}
			goto array_shared_code;
		case SERIALIZED_ARRAY_SIZE32:
			(*position)++;
			{
				unsigned int data;
				if (!deserial_read_var_32(&data, chars, size, position))return false;
				asize = data;
			}
			goto array_shared_code;
#ifdef ORCUS_64BIT
		case SERIALIZED_ARRAY_SIZE64:
			(*position)++;

			if (!deserial_read_var_64(&asize, chars, size, position))return false;
#endif
				array_shared_code:
				
				orcus_array* arr=orcus_newarray();
				if (!arr)return false;
				out->type = ORCUS_TYPE_ARRAY;
				out->data.p = arr;
				if (!deserial_add_variable_ref(out, storedvars, num_stored_vars))return false;

				while (asize) {
					orcus_variable key;
					orcus_variable value;
					if (!orcus_deserialize_variable(&key, chars, size, position, storedvars, num_stored_vars))return false;
					if (key.type != ORCUS_TYPE_INT) {
						orcus_release_var(&key);
						return false;
					}
					if (!orcus_deserialize_variable(&value, chars, size, position, storedvars, num_stored_vars))return false;
					if (!orcus_setarray(arr, &value, key.data.i)) {
						orcus_release_var(&value);
						return false;
					}
					asize--;
				}
				
		}
			return true;


		{
			orcus_int asize;
		case SERIALIZED_TABLE_SIZEEMPTY:
			(*position)++;
			asize = 0;
			goto table_shared_code;
		case SERIALIZED_TABLE_SIZE8:
			(*position)++;
			asize = (orcus_int)chars[*position];
			(*position)++;
			goto table_shared_code;
		case SERIALIZED_TABLE_SIZE16:
			(*position)++;
			{
				unsigned short data;
				if (!deserial_read_var_16(&data, chars, size, position))return false;
				asize = data;
			}
			goto table_shared_code;
		case SERIALIZED_TABLE_SIZE32:
			(*position)++;
			{
				unsigned int data;
				if (!deserial_read_var_32(&data, chars, size, position))return false;
				asize = data;
			}
			goto table_shared_code;
#ifdef ORCUS_64BIT
		case SERIALIZED_TABLE_SIZE64:
			(*position)++;
			if (!deserial_read_var_64(&asize, chars, size, position))return false;
#endif
			table_shared_code:

			orcus_table* arr = orcus_newtable();
			if (!arr)return false;
			out->type = ORCUS_TYPE_TABLE;
			out->data.p = arr;
			if (!deserial_add_variable_ref(out, storedvars, num_stored_vars))return false;

			while (asize) {
				orcus_variable key;
				orcus_variable value;
				if (!orcus_deserialize_variable(&key, chars, size, position, storedvars, num_stored_vars))return false;
				if (!orcus_deserialize_variable(&value, chars, size, position, storedvars, num_stored_vars)) {
					orcus_release_var(&key);
					return false;
				};
				if (orcus_setkey(arr, &key,&value)==-1) {
					orcus_release_var(&key);
					orcus_release_var(&value);
					return false;
				}
				asize--;
			}
			
		}	
			return true;
			/*
		case SERIALIZED_PREP_FWD_REF:
			{
			(*position)++;
			if ( ((*num_stored_vars) % 0xFF) == 0) {
				orcus_variable* nptr = (orcus_variable*)realloc(*storedvars, sizeof(orcus_variable) * ((*num_stored_vars) + 0xFF));
				if (!nptr)return false;
				*storedvars = nptr;
			}
			orcus_uint storage_point = *num_stored_vars;
			(*num_stored_vars)++;
			orcus_variable tempdata;
			bool result= orcus_deserialize_variable( (*storedvars)+ storage_point, chars, size, position, storedvars, num_stored_vars);
			//(*storedvars)[(*num_stored_vars) - 1] = tempdata;
			*out = *((*storedvars) + storage_point);
			return result;
			}
			*/
			{
				orcus_uint var_index;
		case SERIALIZED_READ_FWD_REF8:
			(*position)++;
			var_index = (orcus_int)chars[*position];
			(*position)++;
			goto read_forward_var;
		case SERIALIZED_READ_FWD_REF16:
			(*position)++;
			{
				unsigned short d;
				if (!deserial_read_var_16(&d, chars, size, position))return false;
				var_index = d;
			}
			goto read_forward_var;
		case SERIALIZED_READ_FWD_REF32:
			(*position)++;
			{
				unsigned int d;
				if (!deserial_read_var_32(&d, chars, size, position))return false;
				var_index = d;
			}
			goto read_forward_var;
#ifdef ORCUS_64BIT
		case SERIALIZED_READ_FWD_REF64:
			(*position)++;
			{
				uint64_t d;
				if (!deserial_read_var_64(&d, chars, size, position))return false;
				var_index = d;
			}
#endif
			read_forward_var:
			*out = (*storedvars)[var_index];
			}
			return true;
		default:
			return false;
	}
}

void orcus_lib_io_deserialize(orcus_state* const ORCUS_CPP_restrict M, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(M, args_in, 1)) {
		ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out);
		return;
	}
	if (!args_out) {
		orcus_discard_top_of_stack(M);
		return;
	}

	orcus_variable in;
	orcus_popstack(M, &in);

	if (in.type != ORCUS_TYPE_STRING) {
		orcus_release_var(&in);
		orcus_raise_error_firstargpointeronly(M, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &in, ORCUS_TYPE_STRING, 1);
		return;
	}

	orcus_variable out;
	out.data.i = 0;
	out.type = ORCUS_TYPE_NIL;

	orcus_int pos = 0;
	orcus_string* str = (orcus_string*)in.data.p;

	orcus_variable* var_storage=nullptr;
	orcus_uint num_var_stored = 0;

	if (!orcus_deserialize_variable(&out, (unsigned char*)str->ptr, str->size, &pos,&var_storage,&num_var_stored)) {
		orcus_release_var(&out);
		out.data.i = 0;
		out.type = ORCUS_TYPE_NIL;
	}

	free(var_storage);

	orcus_release_var(&in);
	orcus_pushstack(M, &out);

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out, 1);
}



void orcus_lib_io_cwd(orcus_state* const ORCUS_CPP_restrict M, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(M, args_in, 0)) {
		return;
	}

	if (args_out) {
		char* buffer=nullptr;
		#ifdef _WIN32
		buffer=_getcwd(buffer, 0);
		#else
		buffer = getcwd(buffer, 0);
		#endif
		if (!buffer) {
			orcus_raise_error(M, ORCUS_ERROR_ALLOCATION);
			ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out, 0);
			return;
		}

		orcus_string* str = (orcus_string*)malloc(sizeof(orcus_string));
		if (!str) {
			free(buffer);
			orcus_raise_error(M, ORCUS_ERROR_ALLOCATION);
			ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out);
			return;
		}
		str->constant = false;
		str->ptr = buffer;
		str->references = 0;
		str->size = strlen(buffer);

		orcus_variable nvar;
		nvar.type = ORCUS_TYPE_STRING;
		nvar.data.p = str;
		orcus_pushstack(M, &nvar);
	}

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out, 1);
}


void orcus_lib_io_executabledirectory(orcus_state* const ORCUS_CPP_restrict M, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(M, args_in, 0)) {
		return;
	}

	if (args_out) {
#ifdef _WIN32
		char* buffer = (char*)malloc(_MAX_PATH + 2);
#else
		char* buffer = (char*)malloc(PATH_MAX + 2);
#endif
		if (!buffer) {
			orcus_raise_error(M, ORCUS_ERROR_ALLOCATION);
			ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out, 0);
			return;
		}
#ifdef _WIN32
		GetModuleFileNameA(0, buffer, _MAX_PATH + 1);
#else
		ssize_t len = readlink("/proc/self/exe", buffer, PATH_MAX + 1);
		if (len == -1) {
			buffer[0] = '\0';
		}
		else {
			buffer[len] = '\0';
		}
#endif
		for (int ptr = (int)strlen(buffer); ptr >= 0; ptr--) { //remove the executable itself from the path.
			if (buffer[ptr] == '/' || buffer[ptr] == '\\') {
				buffer[ptr] = '\0';
				break;
			}
		}

		orcus_string* str = (orcus_string*)malloc(sizeof(orcus_string));
		if (!str) {
			free(buffer);
			orcus_raise_error(M, ORCUS_ERROR_ALLOCATION);
			ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out);
			return;
		}
		str->constant = false;
		str->ptr = buffer;
		str->references = 0;
		str->size = strlen(buffer);

		orcus_variable nvar;
		nvar.type = ORCUS_TYPE_STRING;
		nvar.data.p = str;
		orcus_pushstack(M, &nvar);
	}

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out, 1);
}


void orcus_lib_io_filelength(orcus_state* const ORCUS_CPP_restrict M, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(M, args_in, 1)) {
		return;
	}
	if (!args_out) {
		orcus_discard_top_of_stack(M);
		return;
	}

	orcus_variable file_var;
	orcus_popstack(M, &file_var);
	if (file_var.type != ORCUS_TYPE_FILE) {
		orcus_raise_error_firstargpointeronly(M, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &file_var, ORCUS_TYPE_FILE, 1);
		orcus_release_var(&file_var);
		return;
	}
	orcus_filewrapper* fw = (orcus_filewrapper*)file_var.data.p;

	
	orcus_variable out;
	out.type = ORCUS_TYPE_INT;

	if (fw->modeflags) {
		fseek(fw->file, 0, SEEK_END);
		out.data.i = ftell(fw->file);
		rewind(fw->file);
	}
	else {
		out.data.i = 0;
	}

	orcus_release_var(&file_var);

	orcus_pushstack(M, &out);

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out, 1);
}


void orcus_lib_io_userdirectory(orcus_state* const ORCUS_CPP_restrict M, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(M, args_in, 0)) {
		return;
	}

	if (args_out) {
#ifdef _WIN32
		char* buffer = (char*)malloc(_MAX_PATH + 2);
#else
		char* buffer = (char*)malloc(PATH_MAX + 2);
#endif
		if (!buffer) {
			orcus_raise_error(M, ORCUS_ERROR_ALLOCATION);
			ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out, 0);
			return;
		}

		orcus_string* str = (orcus_string*)malloc(sizeof(orcus_string));
		if (!str) {
			free(buffer);
			orcus_raise_error(M, ORCUS_ERROR_ALLOCATION);
			ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out);
			return;
		}
		str->references = 0;

#ifdef _WIN32
		str->constant = false;
		if (SHGetFolderPathA(NULL, CSIDL_PROFILE, NULL, 0, buffer) != S_OK) { //on faliure, return relative directory so that a user will see it as ./
			buffer[0] = '.'; 
			buffer[1] = '\0';
		}
		str->ptr = buffer;
		str->size = strlen(buffer);
#else
		if ((str->ptr=getenv("HOME")) ==nullptr) {
			str->ptr = getpwuid(getuid())->pw_dir;
			str->constant = true;
			str->size = strlen(str->ptr);
		}
		else {
			str->size = strlen(str->ptr);
			str->constant = true;
			free(buffer);
		}
#endif

	
		orcus_variable nvar;
		nvar.type = ORCUS_TYPE_STRING;
		nvar.data.p = str;
		orcus_pushstack(M, &nvar);
	}

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out, 1);
}



void orcus_lib_io_set_cwd(orcus_state* const ORCUS_CPP_restrict M, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(M, args_in, 1)) {
		return;
	}

	orcus_variable pathvar;
	orcus_popstack(M,&pathvar);

	if (pathvar.type != ORCUS_TYPE_STRING) {
		orcus_raise_error_firstargpointeronly(M, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &pathvar, ORCUS_TYPE_STRING, 1);
		orcus_release_var(&pathvar);
		return;
	}

	char* cstring = orcus_mstring_to_cstring((orcus_string*)pathvar.data.p);

	if (!cstring) {
		orcus_raise_error(M, ORCUS_ERROR_ALLOCATION);
		orcus_release_var(&pathvar);
		return;
	}

	bool success = false;

#ifdef _WIN32
	success = _chdir(cstring) == 0;
#else
	success = chdir(cstring) == 0;
#endif

	free(cstring);
	orcus_release_var(&pathvar);

	if (args_out) {
		pathvar.type = ORCUS_TYPE_BOOL;
		pathvar.data.i = success ? 1 : 0;
		orcus_pushstack(M, &pathvar);
	}

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out, 1);
}


//takes a cstring (null terminated) as the last parameter
bool can_read_and_advance_string(const char* chars, const orcus_int num_chars, orcus_int* char_offset, const char* cstr) {
	orcus_int n = 0;
	while (cstr[n]) {
		if ((num_chars - (*char_offset) - n) < 1)return false;
		if (chars[(*char_offset)+n]!=cstr[n])return false;
		n++;
	}
	*char_offset += n;
	return true;
}

void skip_whitespace(const char* chars, const orcus_int num_chars, orcus_int* char_offset) {
	if ((num_chars - (*char_offset)) < 1)return;
	char c = chars[*char_offset];
	while (c) {
		if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
			if ((num_chars - (*char_offset)) < 1)return;
			(*char_offset)++;
			c = chars[*char_offset];
		}
		else {
			break;
		}
	}
}

int twochar_to_int(char c1,char c2) {
	int result = 0;
	if (c1 >= '0' && c1 <= '9') {
		result |= c1 - '0';
	}
	else if (c1 >= 'a' && c1 <= 'f') {
		result |= c1 - 'a' + 10;
	}
	else if (c1 >= 'A' && c1 <= 'F') {
		result |= c1 - 'A' + 10;
	}
	result <<= 4;
	if (c2 >= '0' && c2 <= '9') {
		result |= c2 - '0';
		return result;
	}
	else if (c2 >= 'a' && c2 <= 'f') {
		result |= c2 - 'a' + 10;
		return result;
	}
	else if (c2 >= 'A' && c2 <= 'F') {
		result |= c2 - 'A' + 10;
		return result;
	}
	return -1;
}

bool parse_json_chunk(const char* chars, const orcus_int num_chars,orcus_int* char_offset,orcus_variable* var_out) {
	skip_whitespace(chars, num_chars, char_offset);
	if ((num_chars - (*char_offset)) < 1)return false;
	char cur_char = chars[*char_offset];
	if (can_read_and_advance_string(chars,num_chars,char_offset,"null")) {
		var_out->type = ORCUS_TYPE_NIL;
		var_out->data.i = 0;
		return true;
	}else if (can_read_and_advance_string(chars, num_chars, char_offset, "true")) {
		var_out->type = ORCUS_TYPE_BOOL;
		var_out->data.i = 1;
		return true;
	} else if (can_read_and_advance_string(chars, num_chars, char_offset, "false")) {
		var_out->type = ORCUS_TYPE_BOOL;
		var_out->data.i = 0;
		return true;
	} else if (cur_char == '\"') { //string
		(*char_offset)++;
		orcus_string* str = (orcus_string*)malloc(sizeof(orcus_string));
		if (!str) { return false; }
		memset(str, 0, sizeof(orcus_string));
		while (true) {
			if ((num_chars - (*char_offset)) < 1) { return false; }
			cur_char = chars[*char_offset];
			(*char_offset)++;
			if (cur_char == '\"') {
				break;
			}
			else if (cur_char=='\\') { //the annoying part
				if ((num_chars - (*char_offset)) < 1) { return false; }
				cur_char = chars[*char_offset];
				(*char_offset)++;
				switch (cur_char) {
					case '\\':
					case '/': //why is this an escape????
					case '\"':
						orcus_mstring_addchars(str, &cur_char, 1);
						break;
					case 'n':
						orcus_mstring_addchars(str, "\n", 1);
						break;
					case 't':
						orcus_mstring_addchars(str, "\t", 1);
						break;
					case 'b':
						orcus_mstring_addchars(str, "\b", 1);
						break;
					case 'f':
						orcus_mstring_addchars(str, "\f", 1);
						break;
					case 'u': //oh boy, unicode
						{
							if ((num_chars - (*char_offset)) < 4) { orcus_mstring_delete(str); return false; }
							int i1 = twochar_to_int(chars[*char_offset], chars[(*char_offset) + 1]);
							int i2 = twochar_to_int(chars[(*char_offset) + 2], chars[(*char_offset) + 3]);
							if (i1 == -1 || i2 == -1) { 
								orcus_mstring_delete(str);
								return false;
							}
							i1 = (i1 << 8) | i2;
							(*char_offset)+=4;
							if (i1 >= 0xD800 && i1 <= 0xDBFF) { //amazing, surogate pairs! that means we get to do this again!
								if ((num_chars - (*char_offset)) < 6) { orcus_mstring_delete(str); return false; }
								if (chars[(*char_offset)] != '\\' || chars[(*char_offset) + 1] != 'u') { //since we need another \uxxxx
									orcus_mstring_delete(str);
									return false;
								}
								(*char_offset) += 2;
								int i3 = twochar_to_int(chars[*char_offset], chars[(*char_offset) + 1]);
								int i4 = twochar_to_int(chars[(*char_offset) + 2], chars[(*char_offset) + 3]);
								if (i3 == -1 || i4 == -1) {
									orcus_mstring_delete(str);
									return false;
								}
								i3 = (i3 << 8) | i4;
								(*char_offset) += 4;
								if (i3 >= 0xDC00 && i3 <= 0xDFFF) { //low surogate
									int codepoint = 0x10000 + ((i1- 0xD800)<<10) + (i3 - 0xDC00);
									if (codepoint <= 0x7F) {
										cur_char = (char)codepoint;
										orcus_mstring_addchars(str, &cur_char, 1);
									}
									else if (codepoint <= 0x7FF) {
										cur_char = (char)(0xC0|(codepoint>>6));
										orcus_mstring_addchars(str, &cur_char, 1);
										cur_char = (char)(0x80 | (codepoint &0x3F));
										orcus_mstring_addchars(str, &cur_char, 1);
									}
									else if (codepoint <= 0xFFFF) {
										cur_char = (char)(0xE0 | (codepoint >> 12));
										orcus_mstring_addchars(str, &cur_char, 1);
										cur_char = (char)(0x80 | ( (codepoint>>6) & 0x3F));
										orcus_mstring_addchars(str, &cur_char, 1);
										cur_char = (char)(0x80 | (codepoint & 0x3F));
										orcus_mstring_addchars(str, &cur_char, 1);
									}
									else if (codepoint <= 0x10FFFF) {
										cur_char = (char)(0xF0 | (codepoint >> 18));
										orcus_mstring_addchars(str, &cur_char, 1);
										cur_char = (char)(0x80 | ((codepoint >> 12) & 0x3F));
										orcus_mstring_addchars(str, &cur_char, 1);
										cur_char = (char)(0x80 | ((codepoint >> 6) & 0x3F));
										orcus_mstring_addchars(str, &cur_char, 1);
										cur_char = (char)(0x80 | (codepoint & 0x3F));
										orcus_mstring_addchars(str, &cur_char, 1);
									}
									else { //one must wonder if sysiphus is happy...
										orcus_mstring_delete(str);
										return false;
									}
								}
								else {
									orcus_mstring_delete(str);
									return false;
								}
							}else if(i1 >= 0xDC00 && i1 <= 0xDFFF) {//bad code, you should feel bad
								orcus_mstring_delete(str);
								return false;
							}
							else {//regular unicode. we can just use the raw chars.
								cur_char =(char)((unsigned char)(i1>>8));
								orcus_mstring_addchars(str, &cur_char, 1);
								cur_char = (char)((unsigned char)(i1&0xff));
								orcus_mstring_addchars(str, &cur_char, 1);
							}

						}
						break;
					default:
						orcus_mstring_delete(str);
						return false;
				}
			}
			else {
				orcus_mstring_addchars(str, &cur_char, 1);
			}		
		}
		var_out->data.p = str;
		var_out->type = ORCUS_TYPE_STRING;
		return true;
	}
	else if (cur_char == '[') { //array
		(*char_offset)++;
		orcus_array* narr = orcus_newarray();
		if (!narr) { return false; }
		orcus_int n = 0;
		orcus_variable intermediate;

		read_var_array:
		skip_whitespace(chars, num_chars, char_offset);
		if ((num_chars - (*char_offset)) < 1) {
			orcus_destroyarray(narr);
			return false;
		}
		cur_char = chars[*char_offset];
		if (cur_char == ']') {
			var_out->data.p = narr;
			var_out->type = ORCUS_TYPE_ARRAY;
			(*char_offset)++;
			return true;
		}

		if (parse_json_chunk(chars, num_chars, char_offset, &intermediate)) {
			orcus_setarray(narr,&intermediate,n);
			n++;
		}
		else {
			orcus_destroyarray(narr);
			return false;
		}
		skip_whitespace(chars, num_chars, char_offset);

		if ((num_chars - (*char_offset)) < 1) {
			orcus_destroyarray(narr);
			return false;
		}
		cur_char = chars[*char_offset];
		if (cur_char == ',') {
			(*char_offset)++;
			goto read_var_array;
		}
		else if (cur_char == ']') {
			var_out->data.p = narr;
			var_out->type = ORCUS_TYPE_ARRAY;
			(*char_offset)++;
			return true;
		}
	}
	else if (cur_char == '{') { //object
	(*char_offset)++;
	orcus_table* ntab = orcus_newtable();
	if (!ntab) { return false; }
	orcus_variable intermediate_key;
	orcus_variable intermediate_value;

	read_var:
	skip_whitespace(chars, num_chars, char_offset);
	if ((num_chars - (*char_offset)) < 1) {
		orcus_destroytable(ntab);
		return false;
	}
	cur_char = chars[*char_offset];
	if (cur_char == '}') {
		var_out->data.p = ntab;
		var_out->type = ORCUS_TYPE_TABLE;
		(*char_offset)++;
		return true;
	}
	
	if (!parse_json_chunk(chars, num_chars, char_offset, &intermediate_key)) {
		orcus_destroytable(ntab);
		return false;
	}
	skip_whitespace(chars, num_chars, char_offset);
	if ( ((num_chars - (*char_offset)) < 1) || intermediate_key.type!=ORCUS_TYPE_STRING) {
		orcus_release_var(&intermediate_key);
		orcus_destroytable(ntab);
		return false;
	}
	cur_char = chars[*char_offset];
	if (cur_char != ':') {
		orcus_release_var(&intermediate_key);
		orcus_destroytable(ntab);
		return false;
	}
	(*char_offset)++;
	if (!parse_json_chunk(chars, num_chars, char_offset, &intermediate_value)) {
		orcus_release_var(&intermediate_key);
		orcus_destroytable(ntab);
		return false;
	}
	orcus_setkey(ntab, &intermediate_key, &intermediate_value);
	skip_whitespace(chars, num_chars, char_offset);
	if ((num_chars - (*char_offset)) < 1) {
		orcus_destroytable(ntab);
		return false;
	}
	cur_char = chars[*char_offset];
	if (cur_char == ',') {
		(*char_offset)++;
		goto read_var;
	}
	else if (cur_char == '}') {
		var_out->data.p = ntab;
		var_out->type = ORCUS_TYPE_TABLE;
		(*char_offset)++;
		return true;
	}
	}
	else { //number
		bool number_set=false;
		bool negative=false;
		bool decimal_set=false;
		bool notation_set=false;
		bool notation_negative=false;
		orcus_int n_i=0;
		orcus_int n_d=0;
		orcus_int decimal_digits=0;
		orcus_int n_e=0;

		if (cur_char=='-') {
			negative = true;
			(*char_offset)++;
		}else if (cur_char == '+') {
			negative = false;
			(*char_offset)++;
		}

		while (true) {
			if ((num_chars - (*char_offset)) < 1) {
				if (number_set)goto finalize_number;
				return false;
			}
			cur_char = chars[*char_offset];

			switch (cur_char) {
				case '0':
				case '1':
				case '2':
				case '3':
				case '4':
				case '5':
				case '6':
				case '7':
				case '8':
				case '9':
					number_set = true;
					if (notation_set) {
						n_e *= 10;
						n_e += cur_char - '0';
					}
					else if (decimal_set) {
						n_d *= 10;
						n_d += cur_char - '0';
						decimal_digits++;
					}
					else {
						n_i *= 10;
						n_i += cur_char - '0';
					}
					break;
				case '.':
					if (!decimal_set) {
						number_set = true;
						decimal_set = true;
						break;
					}
					else {
						if (number_set)goto finalize_number;
						return false;
					}
				case 'e':
				case 'E':
					if (!notation_set && number_set) {
						notation_set = true;
						(*char_offset)++;
						if ((num_chars - (*char_offset)) < 1)return false;
						cur_char = chars[*char_offset];
						if (cur_char == '-') {
							notation_negative = true;
						}
						else if (cur_char != '+') {
							(*char_offset)--;
						}
						break;
					}
					else {
						if (number_set)goto finalize_number;
						return false;
					}
				default:
					if (number_set)goto finalize_number;
					return false;
			}

			(*char_offset)++;
		}
		finalize_number:
		if (decimal_set || notation_set) {//float
			var_out->type = ORCUS_TYPE_FLOAT;
			var_out->data.f = (orcus_float)n_i * (negative ? -1 : 1);
			var_out->data.f += (orcus_float)n_d * pow(10.0,-(orcus_float)decimal_digits);
			var_out->data.f *= pow(10.0, notation_negative ? -(orcus_float)n_e : (orcus_float)n_e);
		}
		else { //int
			var_out->type = ORCUS_TYPE_INT;
			var_out->data.i = n_i * (negative ? -1 : 1);
		}
		return true;
		
		
	}
	return false;
}


void orcus_lib_io_read_json(orcus_state* const ORCUS_CPP_restrict M, const orcus_int args_in, const orcus_int args_out) {
	if (ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_INPUT_ARGS(M, args_in, 1)) {
		return;
	}

	orcus_variable str_var;
	orcus_popstack(M, &str_var);

	if (str_var.type != ORCUS_TYPE_STRING) {
		orcus_raise_error_firstargpointeronly(M, ORCUS_ERROR_WRONG_TYPE_VARIABLEPROVIDED, &str_var, ORCUS_TYPE_STRING, 1);
		orcus_release_var(&str_var);
		return;
	}

	if (!args_out) {
		orcus_release_var(&str_var);
		return;
	}

	orcus_string* str = (orcus_string*)str_var.data.p;

	orcus_variable out;
	orcus_int offset = 0;
	if (!parse_json_chunk(str->ptr, str->size, &offset, &out)) {
		out.type = ORCUS_TYPE_NIL;
		out.data.i = 0;
	}
	
	skip_whitespace(str->ptr, str->size, &offset);
	if (offset != str->size) { //some sort of error occured where we did not read the full json but still got some amount of data
		orcus_release_var(&out);
		out.type = ORCUS_TYPE_NIL;
		out.data.i = 0;
	}

	orcus_pushstack(M, &out);

	ORCUS_CFUNCTION_ENSURE_CORRECT_NUMBER_OUTPUT_ARGS(M, args_out, 1);
}