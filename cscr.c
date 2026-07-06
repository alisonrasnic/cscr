#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "inc/cargs.h"

enum CArgs_TokenType rules(char *str, struct CArgs_Context *context) {
  if (strncmp(str, "-", 1) == 0) {
    if (strcmp(str, "-b") == 0 || strcmp(str, "-d") == 0) {
      CArgs_Context_append(context, FLAG);
      return FLAG;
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

  CArgs_Context_append(context, OSFILE);
  return OSFILE;
}

int main(int argc, char **argv) {
  if (argc == 1) {
    printf("Usage: %s <input.c>\n", argv[0]);
    printf("Usage: %s <input.c> -- <arg1 arg2...argN>\n", argv[0]);
    printf("Usage: %s <input.c> <output> -- <arg1 arg2...argN>\n", argv[0]);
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

  char *app_path = (char*)malloc(sizeof(char)*100);
  if (cargs.count > 2) {
    strcpy(app_path, cargs.items[2].literal);
  } else {
    app_path = "main";
  }

  FILE *in_file = {0};
  in_file = fopen(input_path, "r");
  FILE *out_file = fopen(output_path, "w");
  char *out_contents = (char*)malloc(sizeof(char)*30000000 /* 30 MB */);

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

  char *cmd = (char*)malloc(sizeof(char)*28);
  cmd = strcpy(cmd, "gcc -o ");
  cmd = strcat(cmd, app_path);
  cmd = strcat(cmd, " ");

  cmd = strcat(cmd, output_path);
  for (size_t i = 0; i < cargs.info.flagpoles.count; i++) {
    cmd = strcat(cmd, " ");
    struct CArgs_Flag fgp = {0};
    fgp = cargs.info.flagpoles.flagpoles[i];
    cmd = strcat(cmd, fgp.flagpole);
    if (fgp.flag) {
      cmd = strcat(cmd, " ");
      cmd = strcat(cmd, fgp.flag);
    }
  }
  printf("[cscr]: %s\n", cmd);
  err = system(cmd);

  if (err != 0) return err;

  char *run = (char*)malloc(sizeof(char)*64); 
  run = strcpy(run, "./");
  run = strcat(run, app_path);
  int i = 3;
  if (cargs.items[2].literal)
    i = 4;
  
  // TODO: Add check for flag '--' and append all items after '--' to the running command
  while (i <= argc && i < cargs.count) {
    if (cargs.items[i].literal) {
      run = strcat(run, " ");
      run = strcat(run, cargs.items[i].literal);
    }
    i++;
  }

  printf("[cscr]: RUNNING %s\n-------------------------\n", run);
  err = system(run);

  system("rm ./tmp_main.c");
  return err;
}
