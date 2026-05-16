#include <stdio.h>
#include <string.h>

#define BUFFER_SIZE 1024

int main()
{
    char buffer[BUFFER_SIZE];

    while (fgets(buffer,
                 sizeof(buffer),
                 stdin) != NULL)
    {
        printf("Echo : %s", buffer);
        fflush(stdout);
    }

    return 0;
}

