#include <stdio.h>
#include <stdlib.h>

int main(void) {
  char *arr = (char *)calloc(4, 8);
  if (!arr)
    return 1;
  int sum = 0;
  for (int i = 0; i < 32; ++i) {
    arr[i] = (char)(i + 1);
    sum += arr[i];
  }
  printf("sum=%d last=%d\n", sum, (int)arr[31]);
  free(arr);
  return 0;
}
