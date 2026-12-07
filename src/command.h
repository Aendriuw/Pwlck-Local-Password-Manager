#pragma once

#include <string>
#include <vector>

constexpr int UNKNOWN_OPT = 1;
constexpr int NOARGS_RET = 2;
constexpr int INTERNAL_ERR_RET = 166;

enum class Scenario { NoArgs, Help, Other };

class Command {
public:
	Command(const std::vector<std::string> &argv);

	/**
	 * Handles a given command.
	 */
	int handle_command();

private:
	/**
	 * Prints help message for `pwlck -h` or `pwlck --help`.
	 */
	void print_help() const;

	/**
	 * Prints one_line hint for `pwlck`.
	 */
	void print_one_line_hint() const;

	/**
	 * Prints error message for unknown options.
	 */
	void print_other(const std::string &s) const;

	std::vector<std::string> options_;
};
