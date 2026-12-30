#include "yandere_cli.h"

#include <iostream>


int main(int argc, char **argv)
{	
	ynd::YandereCLI yandere_cli("https://yanderedev.wordpress.com");

	if (argc > 1) {
		std::vector<std::string> args;
		args.reserve(argc - 1);
		for (int i = 1; i < argc; ++i) {
			args.emplace_back(argv[i]);
		}

		yandere_cli.run(args);
	} else {
		yandere_cli.run_interactive();
	}

	return EXIT_SUCCESS;
}
