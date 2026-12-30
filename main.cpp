#include "yandere_cli.h"

#include <iostream>


constexpr double day_seconds = 60 * 60 * 24.;

int main(int argc, char **argv)
{
	ynd::YandereCLI yandere_cli("https://yanderedev.wordpress.com");
	yandere_cli.run();

	return EXIT_SUCCESS;
}
