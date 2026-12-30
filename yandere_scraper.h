#include <vector>
#include <string>

namespace ynd {

typedef struct yandere_page {
	std::string date;
	std::string title;
	std::vector<std::string> content;
} yandere_page;


class YandereScraper {
public:
	YandereScraper(std::string base_url);
	template<typename T>
	void scrape_pages(T &handler) {
		std::string res = request(base_url);
  		const std::vector<std::string> archives = scrape_main_page(res);
		for (const std::string& archive : archives) {
 			const std::vector<std::string> pages = scrape_archive(request(archive));
			for (const std::string& page : pages) {
				handler.handle_page(scrape_page(page));
			}
	  	}
	}

private:
	std::string base_url;

	std::string request(std::string url);

	const std::vector<std::string> scrape_main_page(std::string markup);
	const std::vector<std::string> scrape_archive(std::string markup);
	const yandere_page scrape_page(std::string url);
};

}
