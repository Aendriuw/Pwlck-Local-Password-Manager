#include "command.h"

#include <iostream>

Command::Command(const std::vector<std::string> &argv) : options_(argv) {}

int Command::handle_command() {
	Scenario scenario = Scenario::NoArgs;

	for (const std::string &s : options_) {
		if (s == "-h" || s == "--help") {
			scenario = Scenario::Help;
		} else {
			scenario = Scenario::Other;

			print_other(s);
			break;
		}
	}

	switch (scenario) {
		case Scenario::Help:
			print_help();
			return 0;
		case Scenario::NoArgs:
			print_one_line_hint();
			return NOARGS_RET;
		case Scenario::Other:
			return UNKNOWN_OPT;
	}

	/* This should never happen. Added for compiler. */
	return INTERNAL_ERR_RET;
}

void Command::print_help() const {
	std::cout << "Usage: pwlck [options]\n"
	             "Options:\n"
	             "  -h, --help    Show this help and exit\n";
}

void Command::print_one_line_hint() const {
	std::cerr << "Usage: pwlck [options]. Try 'pwlck --help'\n";
}

void Command::print_other(const std::string &s) const {
	std::cerr << "Unknown option: \"" << s << "\".\n";
}
