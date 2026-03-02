/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Error
*/

#include "Error.hpp"

namespace LobbyUtils {

Error::Error(Utils::LobbyErrorType type) : _type(type)
{
    typeOfError[Utils::A] = "Invalid arguments";
}

Error::~Error() {}

const char *Error::what() const noexcept
{
    return typeOfError.at(_type).c_str();
}

} // namespace LobbyUtils
