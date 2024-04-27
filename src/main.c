/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** main
*/

#include "../include/my_ftrace.h"

int main(int ac, char **av)
{
    if (ac != 2) {
        printf("Usage: ./ftrace [command]\n");
        return 84;
    }
    return ftrace(av[1], av);
}
