/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Writer
*/

#include "Writer.hpp"

void Utils::Writer::writeHelp() {
}

void Utils::Writer::badArguments()
{
    std::cout << "Bad arguments, for more help:" << std::endl;
    std::cout << "\t./bin/r-type_server -h" << std::endl;
    exit(84);
}