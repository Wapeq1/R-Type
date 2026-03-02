/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** AGraphic
*/

#pragma once
#include "IGraphic.hpp"

extern "C" {
    class AGraphic : public IGraphic{
        public:
            AGraphic();
            ~AGraphic();
        private:
            std::string _name;
    };
}