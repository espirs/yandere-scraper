#include "yandere_cli.h"

#include <iostream>
#include <cstring>
#include <iterator>
#include <sstream>


namespace ynd {

YandereCLI::YandereCLI(std::string base_url) : yandereDB(YandereDB()), yandereScraper(YandereScraper(base_url)) {}

YandereCLI::~YandereCLI() = default;

constexpr int day_seconds = 60 * 60 * 24;

enum CLIOption {
	OptEmpty,
	OptInvalid,
	OptQuit,
	OptHelp,
	OptSearch,
	OptUpdate
};

CLIOption resolveCLIOpt(std::string input) {
	if (input.length() == 0) return OptEmpty;
	if (input.length() == 1) return OptInvalid;
	if (input[0] == '\\') {
		switch (input[1]) {
			case 'q': return OptQuit;
			case 'h': return OptHelp;
			case 's': return OptSearch;
			case 'u': return OptUpdate;
			default: return OptInvalid;
		}
	}
	if (input == "quit") return OptQuit;
	if (input == "help") return OptHelp;
	if (input == "search") return OptSearch;
	if (input == "update") return OptUpdate;
	return OptInvalid;
}

void YandereCLI::sync_db(bool force) {
	std::time_t last_sync = yandereDB.last_sync_end();
	std::time_t today = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());

	auto diff = std::difftime(today, last_sync);
	if (diff > day_seconds || force) {
		if (last_sync != (time_t)(0) && !force) {
			std::cout << "Old database backup, update now? (y/n)" << std::endl;
			char res;
			std::cin >> res;
			if (res != 'y' && res != 'Y') return;
		}

		std::cout << "Initializing database sync" << std::endl;
		auto new_sync = yandereDB.start_sync();
		yandereScraper.scrape_pages<ynd::YandereDB>(yandereDB);
		yandereDB.finish_sync(new_sync);
		std::cout << "Database sync completed successfully" << std::endl;
	}
}

constexpr char invalid_search_message[] = "Invalid 'search' usage. Type 'help search' for more info";
constexpr char space_escape_char = '"';
constexpr int iso_date_len = std::string("2026-09-27").length();
void YandereCLI::search(std::vector<std::string> args) {
	if (args.size() < 2) {
		std::cout << invalid_search_message << std::endl;
		return;
	}

	bool global_case_insensitive = false;
	std::string start_date("");
	std::string end_date("");

	bool case_insensitive = false;
	bool negative = false;
	std::string str("");

	bool parsing_spaces = false;
	bool expect_string = false;
	bool expect_date = false;
	bool global_params = true;

	std::vector<query_filter> query_filters{};
	for (auto arg_it = args.begin()+1; arg_it != args.end(); ++arg_it) {
		auto arg = *arg_it;
		if (arg.length() < 1) continue;
		bool filter_ready = false;
		if (parsing_spaces) {
			if (arg[arg.length() - 1] != space_escape_char) {
				str += " " + arg;
				continue;
			}
			str += " " + arg.substr(0, arg.length() - 1);
			filter_ready = true;
			parsing_spaces = false;
		}
		if (expect_date) {
			auto separator = arg.find(':');
			if (separator == std::string::npos) {
				std::cout << "Invalid dates format, should be [start]:[end]" << std::endl;
				return;
			}
			start_date = arg.substr(0, separator);
			end_date = arg.substr(separator + 1);
			expect_date = false;
			continue;
		}
		if (!filter_ready) {
			switch (arg[0]) {
				case space_escape_char: {
					if (arg.length() > 1 && parsing_spaces) {
						std::cout << invalid_search_message << std::endl;
						return;
					}
					str += arg.substr(1);
					parsing_spaces = true;
					break;
				}
				case '-': {
					if (expect_string) {
						std::cout << "Invalid 'search' usage, a string was expected after its options, got " << arg << std::endl;
						return;
					}
					for (int i = 1; i < arg.length(); ++i) {
						expect_string = !global_params;
						switch (arg[i]) {
							case 'i': {
								if (global_params) {
									global_case_insensitive = true;
								} else {
									case_insensitive = true;
								}
								break;
							}
							case 'd': {
								if (global_params) {
									expect_date = true;
								} else {
									std::cout << "Unknown option '-d' for string parameter" << std::endl;
									return;
								}
								break;
							}
							case 'n': {
								if (global_params) {
									std::cout << "Unknown option '-d' for string parameter" << std::endl;
									return;
								} else {
									negative = true;
								}
								break;
							}
							default: break;
						}
					}
					break;
				}
				default: {
					str += arg;
					filter_ready = true;
					break;
				}
			}
		}
		global_params = false;
		if (filter_ready) {
			query_filters.emplace_back(str, case_insensitive, negative);
			case_insensitive = false;
			negative = false;
			str = std::string("");
		}
	}
	if (parsing_spaces) {
		std::cout << "Invalid query: a string opened with \" was not closed properly" << std::endl;
		return;
	}
	yandere_query query{
			.case_insensitive = global_case_insensitive,
			.start_date = start_date,
			.end_date = end_date,
			.query_filters = query_filters};
	for (const query_result &res: yandereDB.query(query)) {
		printf("- %s | %s | %s\n", res.date.c_str(), res.post.c_str(), res.entry.c_str());
	}
}

void YandereCLI::run_interactive() {
	sync_db(false);

	std::cout << "Type '\\h' or 'help' to display available commands" << std::endl;
	bool quit = false;
	while (!quit) {
		std::cout << "> ";
		std::string input;
		std::getline(std::cin, input);
		std::istringstream istream(input);
		std::vector<std::string> args{std::istream_iterator<std::string>(istream),{}};
		quit = run(args);
	}

}

bool YandereCLI::run(std::vector<std::string> args) {
	int argc = args.size();
	if (argc == 0) return false;

	switch (resolveCLIOpt(args[0])) {
		case OptHelp: {
			if (argc > 1 && resolveCLIOpt(args[1]) == OptSearch) {
				std::cout << "search - query the database for every entry that matches a set of parameters" << std::endl;
				std::cout << std::endl;
				std::cout << "Examples:" << std::endl;
				std::cout << "\tsearch - 200 puddles" << std::endl;
				std::cout << "\t\\s -id :2026-09-27 \"200 puddles\" -n blood" << std::endl;
				std::cout << "\t\\s -d 2026-01-01:2026-09-27 -i 200 -i puddles -n blood" << std::endl;
				std::cout << std::endl;
				std::cout << "The first set of parameters define the global configuration for the query, while every subsequent set of options only applies to the following (required) string" << std::endl;
				std::cout << "If no global parameter is intended to be passed, use '-' with no following option" << std::endl;
				std::cout << std::endl;
				std::cout << "Usage:\tsearch [options] [[options] string]..." << std::endl;
				std::cout << std::endl;
				std::cout << "Global query options:" << std::endl;
				std::cout << " -i                 : treat every string as case-insensitive" << std::endl;
				std::cout << " -d [start]:[end]   : provide a start and end date (both inclusive) as a filter for the entries" << std::endl;
				std::cout << "                      both start and end are optional and must follow ISO 8601 standard" << std::endl;
				std::cout << std::endl;
				std::cout << "Query string options:" << std::endl;
				std::cout << " -i                 : treat the next string as case-insensitive" << std::endl;
				std::cout << " -n                 : exclude entries containing the next string" << std::endl;
				std::cout << std::endl;
			} else {
				std::cout << " \\h | help:    show this message" << std::endl;
				std::cout << " \\q | quit:    quit the CLI application" << std::endl;
				std::cout << " \\s | search:  query the database. type 'help search' for more info" << std::endl;
			}
			break;
		}
		case OptSearch: {
			search(args);
			break;
		}
		case OptUpdate: {
			sync_db(true);
			break;
		}
		case OptQuit: return true;
		default: {
			std::cout << std::endl;
			break;
		}
	}
	return false;
}

}
