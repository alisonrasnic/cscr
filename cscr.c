#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc, char **argv) {
  if (argc == 1) {
    printf("Please give an input C Script: %s <input script>\n", argv[0]);
    return 1;
  } 
  int err = 0;

  const char *output_path = "tmp/c.c";
  const char *input_path = argv[1];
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
      
  //printf("\nContents: %s\n", out_contents);

  if (!fwrite(out_contents, sizeof(char), strlen(out_contents)-1, out_file)) return -2;
  fclose(out_file);

  char *cmd = (char*)malloc(sizeof(char)*28);
  if (argc == 2) {
    cmd = strcpy(cmd, "gcc -o main ");
  } else if (argc == 3) {
    cmd = strcpy(cmd, "gcc -o ");
    cmd = strcat(cmd, argv[2]);
    cmd = strcat(cmd, " ");
  } else {
    return -1;
  }
  cmd = strcat(cmd, output_path);
  printf("\n[cscr]: %s\n", cmd);
  err = system(cmd);

  if (err != 0) return err;

  char *run = (char*)malloc(sizeof(char)*32); 
  if (argc == 2)
    run = strcpy(run, "./main");
  else {
    run = strcpy(run, "./");
    run = strcat(run, argv[2]);
  }
  printf("[cscr]: RUNNING %s\n-------------------------\n", run);
  err = system(run);

  system("rm -r ./tmp");
  return err;
}
