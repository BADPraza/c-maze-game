#include "header.h"

int main() {
    run_game();
    
    // to free dynamically allocated memory
    free(walls);
    free(stairs);
    free(poles);

    return 0;
}