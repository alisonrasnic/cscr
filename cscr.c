#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "inc/cargs.h"

const char *app_path = "a.out";
bool next_is_out = false;

enum CArgs_TokenType rules(char *str, struct CArgs_Context *context) {
  if (next_is_out) {
    CArgs_Context_append(context, FLAGPOLE);
    app_path = str;
    next_is_out = false;
    return FLAGPOLE;
  }

  if (strncmp(str, "-", 1) == 0) {
    if (strcmp(str, "--") == 0) {
      next_is_out = false;
      if (context->current_group == 0) {
        context->current_group++;
        return IGNORE; 
      } else {
        CArgs_Context_append(context, IDENTIFIER);
        return IDENTIFIER;
      }
    } else if (context->current_group == 0 && strncmp(str, "-o", 2) == 0) {
      next_is_out = true;
      CArgs_Context_append(context, FLAGPOLE);
      return FLAGPOLE;
    }  

    CArgs_Context_append(context, FLAGPOLE);
    return FLAGPOLE;
  }

  if (context->token_types_count > 0 && context->token_types[context->token_types_count-1] != INVALID) {
    if (context->token_types[context->token_types_count-1] == FLAGPOLE) {
      CArgs_Context_append(context, FLAG);
      return FLAG;
    }
  }

  CArgs_Context_append(context, IDENTIFIER);
  return IDENTIFIER;
}

bool group_zero(struct CArgs_Token token) {
  return (token.token_type == FLAG || token.token_type == FLAGPOLE) && token.group_number == 0;
}

int main(int argc, char **argv) {
  if (argc == 1) {
    printf("Usage: %s <input.c>\n", argv[0]);
    printf("Usage: %s <input.c> <gcc args> -- <args2> -- <argsN> ...\n", argv[0]);
    return 1;
  } 

  struct CArgs cargs = CArgs_new();
  CArgs_Rules_append(&cargs.context.rules, rules);
  int err = 0;

  CArgs_lex(&cargs, argc, argv);

  if (cargs.count < 1) {
    fprintf(stderr, "CArgs failure.\n");
    assert(false);
  }

  const char *output_path = "tmp_main.c";
  const char *input_path = cargs.items[1].literal;

  FILE *in_file = {0};
  in_file = fopen(input_path, "r");
  FILE *out_file = fopen(output_path, "w");
  char *out_contents = (char*)malloc(sizeof(char)*30000000 /*30 MB*/);

  char cur_char = fgetc(in_file);
  if (cur_char == '#') {
    char old_char = cur_char;
    cur_char = fgetc(in_file);
    if (cur_char == '!') {
      while (cur_char != '\n') {
        cur_char = fgetc(in_file);
      }
    } else {
      strncat(out_contents, &old_char, 1);
      strncat(out_contents, &cur_char, 1);
    }
  }

  cur_char = fgetc(in_file);
  while (cur_char != EOF) {
    strncat(out_contents, &cur_char, 1);

    cur_char = fgetc(in_file); 
  }

  strncat(out_contents, "\0", 1);
  if (!fwrite(out_contents, sizeof(char), strlen(out_contents)-1, out_file)) return -2;
  fclose(out_file);

  char *cmd = (char*)malloc(sizeof(char)*100);
  cmd = strcpy(cmd, "gcc");
  struct CArgs_Tokens compile_tokens = CArgs_new_tokens();
  compile_tokens = CArgs_filter(&cargs, group_zero);
  for (size_t i = 0; i < compile_tokens.count; i++) {
    cmd = strcat(cmd, " ");
    char *s = compile_tokens.items[i].literal;
    if (s) {
      cmd = strcat(cmd, s);
    }
  }
  cmd = strcat(cmd, " ");

  cmd = strcat(cmd, output_path);
  printf("[cscr]: %s\n", cmd);
  err = system(cmd);

  if (err != 0) return err;

  char *run = (char*)malloc(sizeof(char)*64); 
  run = strcpy(run, "./");
  run = strcat(run, app_path);
  
  int i = 0;
  while (i < cargs.count) {
    if (cargs.items[i].group_number == 1) {
      run = strcat(run, " ");
      run = strcat(run, cargs.items[i].literal);
    }
    i++;
  }

  printf("[cscr]: RUNNING %s\n-------------------------\n", run);
  printf("[cscr]: Starting run. app_path: %s\n", app_path);
  err = system(run);
  if (err != 0) return err;
  printf("[cscr]: Returning from run. app_path: %s\n", app_path);

  system("rm -f ./tmp_main.c");
  char *delete_executable;
  if (0 > asprintf(&delete_executable, "rm -f ./%s", app_path)) return -1;
  system(delete_executable);
  free(delete_executable);
  return err;
}
