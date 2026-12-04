#ifndef TICTACTOE_H
#define TICTACTOE_H

void print_array(const char *arr, int width, int height);
void make_move (char *arr, int choice, char player);
int check_win(const char *arr);

#endif