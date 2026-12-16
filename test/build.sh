#!/bin/env sh

rule="cc -Wall -Werror -Wextra -g main.c ../scfp.a"

cd .. && make re && cd - && $rule
echo $rule