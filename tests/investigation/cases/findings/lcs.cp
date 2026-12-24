#include <stdio.h>
#include <string.h>

static int lcs_length(const char *a, const char *b) {
  int la = (int)strlen(a);
  int lb = (int)strlen(b);
  int dp[64][64] = {0};
  for (int i = 1; i <= la; i++) {
    for (int j = 1; j <= lb; j++) {
      if (a[i - 1] == b[j - 1]) {
        dp[i][j] = dp[i - 1][j - 1] + 1;
      } else {
        dp[i][j] = dp[i - 1][j] > dp[i][j - 1] ? dp[i - 1][j] : dp[i][j - 1];
      }
    }
  }
  return dp[la][lb];
}

int main(void) {
  char a[64];
  char b[64];
  if (scanf("%63s %63s", a, b) != 2) {
    return 1;
  }
  printf("%d\n", lcs_length(a, b));
  return 0;
}
