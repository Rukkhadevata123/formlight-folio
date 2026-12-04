#pragma once

import std;
import formlight.folio.link_diagnostics;

namespace diagnostic_test
{
inline formlight::folio::PublishedTargets published_files(std::initializer_list<std::string_view> paths)
{
    formlight::folio::PublishedTargets targets;
    for (const auto path : paths)
        targets.add_file(std::string(path));
    return targets;
}

bool check_deployment_boundary();
bool check_invalid_local_urls();
bool check_heading_anchors();
} // namespace diagnostic_test
