#include <stdio.h>
#include <stdlib.h>
#include "global.h"
void manager(int nfoocars, int nbarcars, char *foofile, char *barfile);

int main(int argc, char *argv[])
{
    if(argc != 5){
        printf("Usage: %s <#foocars> <#barcars> <foo_file> <bar_file>\n", argv[0]);
        return 1;
    }
    manager(atoi(argv[1]), atoi(argv[2]), argv[3], argv[4]);
    return 0;
}