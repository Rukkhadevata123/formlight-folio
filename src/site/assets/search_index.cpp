module;
#include <nlohmann/json.hpp>

module formlight.folio.asset_files;
import std;

namespace formlight::folio
{
FingerprintedFile make_search_index(std::vector<SearchDocument> documents)
{
    // Encoded site-relative URLs give equal-scoring matches a stable order.
    std::ranges::sort(documents, {}, &SearchDocument::url);
    auto entries = nlohmann::ordered_json::array();
    for (const auto& doc : documents)
        entries.push_back({{"title", doc.title}, {"tags", doc.tags}, {"text", doc.text}, {"url", doc.url}});

    const nlohmann::ordered_json index{{"version", 1}, {"documents", std::move(entries)}};
    auto bytes = index.dump(-1, ' ', false, nlohmann::ordered_json::error_handler_t::replace);
    return fingerprint_file("search-index.json", std::move(bytes));
}
}
