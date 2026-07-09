#!/usr/bin/env cscr

#include <stdio.h>
int main(int argc, char **argv) {
  printf("Hello, world!\n");
  if (argc > 1)
    printf("Foo bar %s!\n", argv[1]);

  return 0;
}
