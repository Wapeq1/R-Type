/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Error
*/

#pragma once
#include <exception>
#include <vector>
#include <iostream>
#include <map>
#include "../Enums.hpp"

namespace LobbyUtils {
    class Error : public std::exception {

        public:
            explicit Error (Utils::LobbyErrorType type);
            ~Error();
            const char *what() const noexcept override;
        private:
            std::map<Utils::LobbyErrorType, std::string> typeOfError;
            Utils::LobbyErrorType _type;
        protected:
    };
}
