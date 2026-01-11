#include <stdio.h>

#include "cstring.h"

int main(int argc, char* argv[], char* envp[])
{
  printf("Arguments (%d): \n", argc);
  while (*argv)
  {
    printf(" %s\n", *argv);
    ++argv;
  }

  printf("Enviroment: \n");
  while (*envp)
  {
    printf(" %s\n", *envp);
    ++envp;
  }
  return (0);
}

// #include <stdio.h>

// int main(void)
// {
//   t_string str;
//   void* ptr;
//   str_init(&str, 0);
//   str_free(&str);

//   str_init(&str, 16);
//   ptr = (void*)str.s;
//   str_append(&str, "a");
//   printf("%s(%zu/%zu)\n", str.s, str.length, str.capacity);

//   str_append(&str, "b");
//   printf("%s(%zu/%zu)\n", str.s, str.length, str.capacity);

//   str_append(&str, "c");
//   printf("%s(%zu/%zu)\n", str.s, str.length, str.capacity);

//   str_append(&str, "d");
//   printf("%s(%zu/%zu)\n", str.s, str.length, str.capacity);

//   str_append(&str, "efgh");
//   printf("%s(%zu/%zu)\n", str.s, str.length, str.capacity);
//   printf("%p\n%p\n", (void*)str.s, ptr);

//   str_shrink(&str);
//   printf("%s(%zu/%zu)\n", str.s, str.length, str.capacity);
//   printf("%p\n%p\n", (void*)str.s, ptr);
//   str_free(&str);

//   return 0;
// }
