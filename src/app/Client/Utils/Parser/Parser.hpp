/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Parser
*/

#pragma once
#include <iostream>
#include <fstream>
#include <map>
#include <vector>
#include "../Error/Error.hpp"

namespace Utils {
    class Parser {
        private:
        public:
            class ErrorParser : public Error {
                public:
                    ErrorParser(ClientErrorType type);
                    ~ErrorParser();
            };
            static void openfile(std::string fileName);
        protected:
    };
}