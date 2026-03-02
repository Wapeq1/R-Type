/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Writer
*/

#include "Writer.hpp"

void Utils::Writer::writeHelp() {
    std::cout << "USAGE: ./rtype_client [options]\n" << std::endl;

    std::cout << "DESCRIPTION:" << std::endl;
    std::cout << "\tR-Type Client application. Connects to an R-Type server lobby to join and play games.\n" << std::endl;

    std::cout << "NETWORK OPTIONS:" << std::endl;
    std::cout << "\t-p <port>   \tSet the server port (Range: 1-65535, Default: 8080)" << std::endl;
    std::cout << "\t-i <ip>     \tSet the server IPv4 address (Default: 127.0.0.1)\n" << std::endl;

    std::cout << "LOGGING OPTIONS:" << std::endl;
    std::cout << "\t-v, -verbose\tEnable all log levels (Debug, Warning, Error)" << std::endl;
    std::cout << "\t-d, -debug  \tEnable specific debug messages" << std::endl;
    std::cout << "\t-w, -warning\tEnable specific warning messages" << std::endl;
    std::cout << "\t-e, -error  \tEnable specific error messages\n" << std::endl;

    std::cout << "GENERAL:" << std::endl;
    std::cout << "\t-h, -help   \tDisplay this help message and exit" << std::endl;
}

void Utils::Writer::badArguments()
{
    std::cout << "Bad arguments, for more help:" << std::endl;
    std::cout << "\t./bin/r-type_client -h" << std::endl;
    exit(84);
}
