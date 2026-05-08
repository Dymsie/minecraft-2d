#!/bin/zsh

rm ./game
g++ main.cpp -o game -lsfml-graphics -lsfml-window -lsfml-system
./game
