#include "yandere_db.h"

namespace ynd {
	
class YandereCLI {
private:
	YandereDB yandereDB;
	YandereScraper yandereScraper;

	void sync_db();
	void search(std::vector<std::string> args);

public:
	YandereCLI(std::string base_url);
	~YandereCLI();
	
	void run_interactive();
	bool run(std::vector<std::string> args);
};

}
