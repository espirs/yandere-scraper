#include "yandere_cli.h"

#include <iostream>


constexpr double day_seconds = 60 * 60 * 24.;

int main(int argc, char **argv)
{
	ynd::YandereCLI yandere_cli("https://yanderedev.wordpress.com");
	yandere_cli.run();
	return EXIT_SUCCESS;

	ynd::YandereDB yandere_db;
	ynd::YandereScraper scraper("https://yanderedev.wordpress.com");

	std::time_t last_sync = yandere_db.last_sync_end();
	std::time_t today = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());

	auto diff = std::difftime(today, last_sync);
	if (diff > day_seconds) {
		auto new_sync = yandere_db.start_sync();
		scraper.scrape_pages<ynd::YandereDB>(yandere_db);
		yandere_db.finish_sync(new_sync);
	}

	return EXIT_SUCCESS;
}
