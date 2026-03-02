/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Error
*/

#include "Error.hpp"

Utils::Error::Error(ClientErrorType type) : _type(type)
{
    typeOfError[DIV_ZERO] = "Invalid division";
    typeOfError[UNKNOWN] = "Unknown error";
    typeOfError[INVALID_ARGUMENTS] = "Invalid arguments";
    typeOfError[INVALID_PORT] = "Invalid port";
    typeOfError[INVALID_IP] = "Invalid ip";
    typeOfError[INVALID_FILE] = "Invalid file";
    typeOfError[CORE_ERROR] = "Core error";
}

Utils::Error::~Error() {}

const char *Utils::Error::what() const noexcept
{
    return typeOfError.at(_type).c_str();
}