#include <stdio.h>
#include "tictactoe.h"

int main(void) {
    char grid [3][3] = {
        {'1', '2', '3'},
        {'4', '5', '6'},
        {'7', '8', '9'},
    };

char current_player = 'X';
    int choice;
    int turns = 0;
    int game_over = 0;

    while (!game_over && turns < 9) {
        print_array((const char *)grid, 3, 3);

        printf("\nPlayer %c, enter position (1-9): ", current_player);
        if (scanf("%d", &choice) != 1) {
            break;
        }

        if (choice < 1 || choice > 9 || *(((char *)grid) + (choice - 1)) == 'X' || *(((char *)grid) + (choice - 1)) == 'O') {
            printf("Invalid move! Try again.\n\n");
            continue;
        }

        make_move((char *)grid, choice, current_player);
        turns++;

        if (check_win((const char *)grid)) {
            print_array((const char *)grid, 3, 3);
            printf("\nPlayer %c wins!\n", current_player);
            game_over = 1;
        } else if (turns == 9) {
            print_array((const char *)grid, 3, 3);
            printf("\nIt's a draw!\n");
        } else {
            current_player = (current_player == 'X') ? 'O' : 'X';
        }
    }

    return 0;
}