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

namespace Utils {
    class Error : public std::exception {

        public:
            explicit Error (ErrorType type);
            ~Error();
            const char *what() const noexcept override;
        private:
            std::map<ErrorType, std::string> typeOfError;
            ErrorType _type;
        protected:
    };
}
