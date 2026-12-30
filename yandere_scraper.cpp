#include "yandere_scraper.h"

#include <algorithm>
#include <curl/curl.h>
#include <cstring>
#include <vector>
#include <sstream>
#include <libxml/HTMLparser.h>
#include <libxml/xpath.h>

namespace ynd {

YandereScraper::YandereScraper(std::string base_url) : base_url(base_url) {}

typedef size_t (*curl_write)(char *, size_t, size_t, std::string *);

std::string YandereScraper::request(std::string url)
{
  CURLcode res_code = CURLE_FAILED_INIT;
  CURL *curl = curl_easy_init();
  std::string result;

  curl_global_init(CURL_GLOBAL_ALL);

  if (curl)
  {
    curl_easy_setopt(
		curl,
		CURLOPT_WRITEFUNCTION,
		static_cast<curl_write>([](char *contents, size_t size, size_t nmemb, std::string *data) -> size_t
			{
				size_t new_size = size * nmemb;
                if (data == NULL) {
                	return 0;
                }
                data->append(contents, new_size);
                return new_size;
			})
	);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &result);
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "yandere scraper");

    res_code = curl_easy_perform(curl);

    if (res_code != CURLE_OK)
    {
		return curl_easy_strerror(res_code);
    }

    curl_easy_cleanup(curl);
  }

  curl_global_cleanup();

  return result;
}

const std::vector<std::string> YandereScraper::scrape_main_page(std::string markup)
{
  // Parse
  htmlDocPtr doc = htmlReadMemory(markup.data(), markup.length(), NULL, NULL, HTML_PARSE_NOERROR);

  // Instantiate XPath context
  xmlXPathContextPtr context = xmlXPathNewContext(doc);

  // Fetch all elements matching the given XPath and iterate over them
  xmlXPathObjectPtr definitionSpanElements = xmlXPathEvalExpression((xmlChar *)"//aside[@id='archives']/ul/li/a[@href]", context);
  if (definitionSpanElements->nodesetval == NULL) {
	xmlFreeDoc(doc);
	xmlCleanupParser();
	return {};
  }
  std::vector<std::string> archives;
  archives.reserve(definitionSpanElements->nodesetval->nodeNr);
  for (int i = 0; i < definitionSpanElements->nodesetval->nodeNr; ++i)
  {
    auto prop = definitionSpanElements->nodesetval->nodeTab[i]->properties;
	while (prop != nullptr && strcmp(reinterpret_cast<const char*>(prop->name), "href") != 0) {
		prop = prop->next;
	}
	if (prop == nullptr) continue;

    archives.emplace_back(reinterpret_cast<const char*>(prop->children->content));
  }
  archives.shrink_to_fit();

  xmlFreeDoc(doc);
  xmlCleanupParser();

  return archives;
}

const std::vector<std::string> YandereScraper::scrape_archive(std::string markup)
{
	htmlDocPtr doc = htmlReadMemory(markup.data(), markup.length(), nullptr, nullptr, HTML_PARSE_NOERROR);
	xmlXPathContextPtr context = xmlXPathNewContext(doc);
	xmlXPathObjectPtr definitionSpanElements = xmlXPathEvalExpression((xmlChar *)"//article/header[@class='entry-header']/h1[@class='entry-title']/a[@href]", context);
	std::vector<std::string> pages;
	pages.reserve(definitionSpanElements->nodesetval->nodeNr);
	for (int i = 0; i < definitionSpanElements->nodesetval->nodeNr; ++i)
	{
		auto prop = definitionSpanElements->nodesetval->nodeTab[i]->properties;
		while (prop != nullptr && strcmp(reinterpret_cast<const char*>(prop->name), "href") != 0) {
			prop = prop->next;
		}
		if (prop == nullptr) continue;

		pages.emplace_back(reinterpret_cast<const char*>(prop->children->content));
	}
	pages.shrink_to_fit();

	xmlFreeDoc(doc);
	xmlCleanupParser();

	return pages;
}

const yandere_page YandereScraper::scrape_page(std::string url)
{
	std::string markup = request(url);

	htmlDocPtr doc = htmlReadMemory(markup.data(), markup.length(), nullptr, nullptr, HTML_PARSE_NOERROR);
	xmlXPathContextPtr context = xmlXPathNewContext(doc);
	
	// title
	xmlXPathObjectPtr titleElements = xmlXPathEvalExpression((xmlChar *)"//article/header[@class='entry-header']/h1[@class='entry-title']", context);
	std::string title;
	if (titleElements->nodesetval->nodeNr == 0) {
		title = std::string("");
	} else {
		auto title_content = reinterpret_cast<const char*>(xmlNodeGetContent(titleElements->nodesetval->nodeTab[0]));
		title = title_content != nullptr ? std::string(title_content) : std::string("");
	}

	// contents
	xmlXPathObjectPtr contentElements = xmlXPathEvalExpression((xmlChar *)"//article/*[@class='entry-content']/*[not(@id='jp-post-flair')]", context);
	std::vector<std::string> content;
	content.reserve(contentElements->nodesetval->nodeNr);
	for (int i = 0; i < contentElements->nodesetval->nodeNr; ++i) {
		auto maybe_content = reinterpret_cast<const char*>(xmlNodeGetContent(contentElements->nodesetval->nodeTab[i]));
		if (maybe_content != nullptr) {
			content.emplace_back(maybe_content);
		}
	}
	content.shrink_to_fit();

	// date
	std::string date("");
	if (url.starts_with(base_url)) {
		std::stringstream date_stream(url.substr(base_url.length()));
		std::string segment;
		unsigned char count = 0;
		while(std::getline(date_stream, segment, '/')) {
			if (segment.length() == 0) continue;
			date += segment;
			if (count++ < 2) {
				date += '-';
			} else break;
		}
	}

	return {.date = date, .title = title, .content = content};
}

}
