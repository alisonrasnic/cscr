#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "inc/cargs.h"

enum CArgs_TokenType rules(char *literal, struct CArgs_Context *context) {
  return INVALID;
}

int main(int argc, char **argv) {
  if (argc == 1) {
    printf("Usage: %s <input.c>\n", argv[0]);
    printf("Usage: %s <input.c> -- <arg1 arg2...argN>\n", argv[0]);
    printf("Usage: %s <input.c> <output> -- <arg1 arg2...argN>\n", argv[0]);
    return 1;
  } 

  struct CArgs cargs = CArgs_new();
  CArgs_Rules_append(&cargs.info.rules, rules);
  int err = 0;

  CArgs_lex(&cargs, argc, argv);

  const char *output_path = "tmp/c.c";
  const char *input_path = cargs.items[1].literal;

  char *app_path = (char*)malloc(sizeof(char)*100);
  if (cargs.items[2]) {
    strcpy(app_path, cargs.items[2]);
  } else {
    app_path = "main";
  }

  FILE *in_file = {0};
  in_file = fopen(input_path, "r");
  system("mkdir -p tmp");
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
  printf("[cscr]: %s\n", cmd);
  err = system(cmd);

  if (err != 0) return err;

  char *run = (char*)malloc(sizeof(char)*64); 
  run = strcpy(run, "./");
  run = strcat(run, app_path);
  int i = 3;
  if (program_args.items[2])
    i = 4;
  while (i <= argc && i < script_args.count) {
    if (script_args.items[i]) {
      run = strcat(run, " ");
      run = strcat(run, script_args.items[i]);
    }
    i++;
  }

  printf("[cscr]: RUNNING %s\n-------------------------\n", run);
  err = system(run);

  system("rm -r ./tmp");
  return err;
}
