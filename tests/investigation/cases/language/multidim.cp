#include <stdio.h>
#define N 32
static int grid[N][N];

int main(void) {
  int checksum = 0;
  for (int i = 0; i < N; i++) {
    for (int j = 0; j < N; j++) {
      grid[i][j] = (i * N + j) & 255;
      checksum += grid[i][j];
    }
  }
  printf("sum=%d corner=%d\n", checksum, grid[N - 1][N - 1]);
  return 0;
}
