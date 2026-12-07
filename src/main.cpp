#include "command.h"
#include "entry_list.h"
#include "vault_file.h"

#include <memory>
#include <string>
#include <vector>

int main(int argc, char *argv[]) {
	std::vector<std::string> args(argv + 1, argv + argc);
	auto command_ptr = std::make_unique<Command>(args);

	return command_ptr->handle_command();
}
