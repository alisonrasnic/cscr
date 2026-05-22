#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

typedef struct {
  char   **items;
  size_t count;
  size_t capacity;
} Args;

int resize_args(Args *args) {
  args->capacity *= 2;
  args->items = reallocarray(args->items, args->capacity, sizeof(char*));
  if (args->items)
    return 0;
  else
    return 1;
}

char *peek_arg(Args *args, int argc, char **argv) {
  if (args->count >= argc) return NULL; 
  return argv[args->count]; 
}

void shift_arg(Args *args, int argc) {
  if (args->count >= argc) return;

  args->count++;
}

void insert_arg(Args *args, char *item) {
  if (args->count == args->capacity) resize_args(args);

  args->items[args->count++] = item;
}

int consume_arg(Args *args, int argc, char **argv) {
  if (args->count >= argc) return -1; 

  if (args->count == args->capacity) resize_args(args);

  args->items[args->count] = (char*) malloc(sizeof(char)*strlen(argv[args->count])+1);
  strcpy(args->items[args->count], argv[args->count]); 
  if (args->items[args->count++] != NULL)
    return 0;
  else
    return 1;
}

void doArgs(Args *program_args, Args *script_args, int argc, char **argv) {
  // consume the input.c 
  int a = consume_arg(program_args, argc, argv);
  if (a != 0) {
    assert("HELLO?!");
  }
  shift_arg(script_args, argc);

  if (program_args->count >= argc) {
    // <program name> <input.c>
  } else if (strcmp(peek_arg(program_args, argc, argv), "--") == 0) {
    // This means it looks like <program name> <input.c> -- <args>
    shift_arg(script_args, argc);
    shift_arg(program_args, argc);

    while (consume_arg(script_args, argc, argv) == 0) { shift_arg(program_args, argc); }
  } else {
    // This means it looks like <program name> <input.c> <output> -- <args>
    //  or <program name> <input.c> <output>
    consume_arg(program_args, argc, argv);
    shift_arg(script_args, argc);

    if (program_args->count < argc) {
      char *peek = peek_arg(program_args, argc, argv);
      if (peek != NULL && strcmp(peek, "--") != 0) {
        printf("Error: Unknown argument %s\n", peek);
        assert(1);
        return;
      } else if (strcmp(peek, "--") == 0) {
        shift_arg(script_args, argc);
        shift_arg(program_args, argc);
      }

      while (consume_arg(script_args, argc, argv) == 0) { shift_arg(program_args, argc); }
    }
  }
}

int main(int argc, char **argv) {
  Args program_args = {
    .items = (char **)malloc(sizeof(char)*100*100),
    .count = 0,
    .capacity = 10
  };
  Args script_args  = {
    .items = (char **)malloc(sizeof(char)*100*100),
    .count = 0,
    .capacity = 10
  };

  consume_arg(&program_args, argc, argv);
  shift_arg(&script_args, argc);

  if (argc == 1) {
    printf("Usage: %s <input.c>\n", argv[0]);
    printf("Usage: %s <input.c> -- <arg1 arg2...argN>\n", argv[0]);
    printf("Usage: %s <input.c> <output> -- <arg1 arg2...argN>\n", argv[0]);
    return 1;
  } 
  int err = 0;

  doArgs(&program_args, &script_args, argc, argv);
  // Now program args contains inside items: <input.c> Option<output>
  // Script      args contains inside items: Option<arg1> Option<arg2> ... Option<argN>

  const char *output_path = "tmp/c.c";
  const char *input_path = program_args.items[1];
  char *app_path = (char*)malloc(sizeof(char)*100);
  if (program_args.items[2]) {
    strcpy(app_path, program_args.items[2]);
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
