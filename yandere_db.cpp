#include "yandere_db.h"

#include <cstdio>
#include <iostream>
#include <string>
#include <stdexcept>

#define POSTGRES_DB_KEY "POSTGRES_DB"
#define POSTGRES_USER_KEY "POSTGRES_USER"
#define POSTGRES_PASSWORD_KEY "POSTGRES_PASSWORD"
#define POSTGRES_PORT_KEY "POSTGRES_PORT"
#define POSTGRES_HOST_KEY "POSTGRES_HOST"

namespace ynd {

YandereDB::YandereDB() {
	char *name = getenv(POSTGRES_DB_KEY);
	char *user = getenv(POSTGRES_USER_KEY);
	char *pass = getenv(POSTGRES_PASSWORD_KEY);
	char *host = getenv(POSTGRES_HOST_KEY);
	char *port = getenv(POSTGRES_PORT_KEY);

	if (name == nullptr || user == nullptr || pass == nullptr || host == nullptr || port == nullptr) {
		throw std::invalid_argument("invalid postgres connection parameters passed through environment variables");
	}

	std::string conninfo = std::string("dbname=") + name + " user=" + user + " password=" + pass + " host=" + host + " port=" + port;

	conn = PQconnectdb(conninfo.c_str());
	auto status = PQstatus(conn);
	do {
		status = PQstatus(conn);
		if (status == CONNECTION_BAD) {
			throw std::runtime_error("DB connection failed");
		}
	} while (status != CONNECTION_OK);
};

YandereDB::~YandereDB() {
	PQfinish(conn);
}

time_t YandereDB::last_sync_end() {
	PGresult *res = PQexec(conn, "SELECT extract(epoch from finished) FROM sync_history ORDER BY started DESC LIMIT 1");
	if (PQntuples(res) < 1) {
		PQclear(res);
		return (time_t)(0);
	}

	unsigned char *data = (unsigned char*)PQgetvalue(res, 0, 0);
	time_t last_sync = (time_t)((data != nullptr) ? atoi((char*)data) : 0);

	PQclear(res);

	return last_sync;
}

int YandereDB::start_sync() {
	PGresult *res = PQexec(conn, "INSERT INTO sync_history DEFAULT VALUES RETURNING id");
	if (PQntuples(res) < 1) {
		if (PQresultStatus(res) != PGRES_COMMAND_OK) {
			printf("Error while executing the query: %s\n", PQerrorMessage(conn));
		}
		PQclear(res);
		PQfinish(conn);
		throw std::runtime_error("Failed creating data for a new sync operation");
	}
	unsigned char *data = (unsigned char*)PQgetvalue(res, 0, 0);
	int last_sync = (data != nullptr) ? atoi((char*)data) : 0;

	PQclear(res);

	return last_sync;
}

void YandereDB::finish_sync(int sync_id) {
	std::string query("UPDATE sync_history SET finished=now() WHERE id=");
	query += std::to_string(sync_id);
	PGresult *res = PQexec(conn, query.c_str());
	PQclear(res);
}

void YandereDB::handle_page(const yandere_page& page) {
	std::string query = "with post_id as (INSERT INTO yandere_post (post_date, title) VALUES ('" + page.date + "', $$" + page.title + "$$) ON CONFLICT DO NOTHING RETURNING id) INSERT INTO yandere_entry (post, idx, content) SELECT post_id.id, entry.idx, entry.content FROM post_id INNER JOIN (";

	if (page.content.size() > 0) {
		query += "VALUES ";
		for (int i = 0; i < page.content.size(); ++i) {
			query += (i > 0 ? ", (" : " (") + std::to_string(i) + ", $$" + page.content[i] + "$$)";
		}
	} else {
		query += "SELECT null, null FROM yandere_entry WHERE false";
	}

	query += ") AS entry (idx, content) ON true ON CONFLICT DO NOTHING";

	PGresult *res = PQexec(conn, query.c_str());
	if (PQresultStatus(res) != PGRES_COMMAND_OK) {
		printf("Error while executing the query: %s\n", PQerrorMessage(conn));
		PQclear(res);
		PQfinish(conn);
		throw std::runtime_error("Error while executing the query");
	}
	PQclear(res);
}

constexpr int iso_date_len = std::string("2026-09-27").length();
std::vector<query_result> YandereDB::query(yandere_query query_params) {
	auto start_date_len = query_params.start_date.length();
	auto end_date_len = query_params.end_date.length();
	if (start_date_len != iso_date_len
		&& end_date_len != iso_date_len
		&& query_params.query_filters.size() < 1) return {};

	std::string query("SELECT post.post_date, post.title, entry.content FROM yandere_post post INNER JOIN yandere_entry entry ON entry.post = post.id WHERE ");

	bool first_filter = true;
	// perhaps an unhortodox way to half-check it is actually a date while
	// delegating the last bit of validation to postgres
	if (start_date_len == iso_date_len) {
		query += "(post.post_date >= to_date('" + query_params.start_date + "', 'YYYY-MM-DD')::timestamp)";
		first_filter = false;
	}
	if (end_date_len == iso_date_len) {
		if (!first_filter) {
			query += " AND ";
		} else {
			first_filter = false;
		}
		query += "(post.post_date < (interval '1 day' + to_date('" + query_params.end_date + "', 'YYYY-MM-DD')::timestamp))";
	}
	for (const query_filter &filter : query_params.query_filters) {
		if (filter.str.length() < 1) continue;
		if (!first_filter) {
			query += " AND ";
		} else {
			first_filter = false;
		}
		query += "(entry.content ";
		if (filter.negative) query += "NOT ";
		query += (query_params.case_insensitive || filter.case_insensitive ? "ILIKE " : "LIKE ");
		query += "'%" + filter.str + "%')";
	}
	PGresult *res = PQexec(conn, query.c_str());
	if (PQresultStatus(res) != PGRES_TUPLES_OK) {
		printf("Error while executing the query: %s\n", PQerrorMessage(conn));
		PQclear(res);
		return {};
	}
	std::vector<query_result> result;
	for (int i = 0; i < PQntuples(res); ++i) {
		result.emplace_back(PQgetvalue(res, i, 0), PQgetvalue(res, i, 1), PQgetvalue(res, i, 2));
	}
	PQclear(res);
	return result;
}

}
