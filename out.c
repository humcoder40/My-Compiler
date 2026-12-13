#include <stdio.h>

int qeemat1;
int qeemat2;
int t1;
int jama;

int main() {
    printf("%s\n", "Enter first number:");
    scanf("%d", &qeemat1);
    printf("%s\n", "Enter second number:");
    scanf("%d", &qeemat2);
    t1 = qeemat1 + qeemat2;
    jama = t1;
    printf("%s\n", "Total sum is:");
    printf("%d\n", jama);
    return 0;
}
