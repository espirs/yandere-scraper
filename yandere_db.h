#include "yandere_scraper.h"

#include <libpq-fe.h>
#include <ctime>
#include <chrono>

namespace ynd {

typedef struct query_filter {
	std::string str;
	bool case_insensitive;
	bool negative;
} query_filter;

typedef struct yandere_query {
	bool case_insensitive;
	std::string start_date;
	std::string end_date;
	std::vector<query_filter> query_filters;
} yandere_query;

typedef struct query_result {
	std::string date;
	std::string post;
	std::string entry;
} query_result;

class YandereDB {
private:
	PGconn *conn;
public:
	YandereDB();
	~YandereDB();
	
	time_t last_sync_end();
	int start_sync();
	void finish_sync(int sync_id);

	void handle_page(const yandere_page& page);

	std::vector<query_result> query(yandere_query query_params);
};

}
