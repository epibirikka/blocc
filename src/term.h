#pragma once

#define TERM_MODE(code) "\033[" code "m"

#define TERM_ERROR(errorname) "[" TERM_MODE("1;31") errorname TERM_MODE("0") "]"
