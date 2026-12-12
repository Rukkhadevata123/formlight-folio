export module formlight.folio.asset_files;

import formlight.folio.site_assets;
import std;

namespace formlight::folio
{
export FingerprintedFile fingerprint_file(std::string_view filename, std::string bytes);

// Views borrow article metadata and parsed content until the index is serialized.
export struct SearchDocument
{
    std::string_view title, text, url;
    std::span<const std::string> tags;
};

export FingerprintedFile make_search_index(std::vector<SearchDocument> documents);
}
