/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Factory
*/

#pragma once

#include "../Error/Error.hpp"
#include <memory>
#include <map>
#include <functional>
#include <string>
#include <stdlib.h>
#include <filesystem>
#include <string>
#include <sys/stat.h>

class Factory {
    private:

    public:
        Factory();
        ~Factory() = default;

        template<typename T>
        std::unique_ptr<T> create(const std::string& name, std::map<std::string, std::unique_ptr<T>(*)()> creatorMap) {
            auto it = creatorMap.find(name);
            if (it != creatorMap.end())
                return it->second();
            throw Utils::Error(Utils::ErrorType::UNKNOWN);
        }
};