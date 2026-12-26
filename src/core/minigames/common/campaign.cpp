#include "core/minigames/common/campaign.hpp"

#include <string>

namespace ce::core
{

void reject_loose_keys(const KvDocument& document, std::string_view section)
{
    const KvSection* root = document.first("");
    if (root != nullptr && !root->entries().empty())
    {
        throw KvError(root->entries().front().line,
                      "put keys under a section, e.g. [" + std::string{section} + "]");
    }
}

Campaign parse_campaign(const KvDocument& document, const std::filesystem::path& folder)
{
    reject_loose_keys(document, "level");

    Campaign campaign;
    for (const KvSection& section : document.sections)
    {
        if (section.name().empty())
        {
            continue;
        }
        if (section.name() != "level")
        {
            throw KvError(section.line(), "unknown section [" + section.name() + "]");
        }
        campaign.levels.push_back(folder / section.require_text("file"));
    }
    if (campaign.levels.empty())
    {
        throw KvError(0, "no levels: add a [level] section with file = ...");
    }
    return campaign;
}

Campaign load_campaign(const std::filesystem::path& path)
{
    return with_file_name(path,
                          [&path]
                          {
                              return parse_campaign(load_kv_file(path), path.parent_path());
                          });
}

std::filesystem::path campaign_path(const std::filesystem::path& assets, std::string_view id)
{
    return assets / "minigames" / std::filesystem::path{id} / "levels" / "campaign.txt";
}

} // namespace ce::core
