#include <stdio.h>
#include "tictactoe.h"

void print_array(const char *arr, int width, int height) {
        for (int r = 0; r < height; r++) {
            for (int c = 0; c < width; c++) {
                printf("%c ", *(arr + r * width + c));
            }
            printf("\n");
        }
}    
void make_move (char *arr, int choice, char player) {
    if (choice >= 1 && choice <= 9) {
        *(arr + (choice - 1)) = player;
    }
}

int check_win(const char *arr) {
    int lines[8][3] = {
        {0, 1, 2}, {3, 4, 5}, {6, 7, 8}, 
        {0, 3, 6}, {1, 4, 7}, {2, 5, 8}, 
        {0, 4, 8}, {2, 4, 6}
    };

    for (int i = 0; i < 8; i++) {
        int a = lines[i][0];
        int b = lines[i][1];
        int c = lines[i][2];

        if (*(arr + a) == *(arr + b) && *(arr + b) == *(arr + c)) {
            return 1;
        }
    }
    return 0;
}