#pragma once

#include <juce_core/juce_core.h>
#include <map>
#include <vector>
#include <initializer_list>

// Lightweight ccMixter Query API adapter. No audio processing or extra dependencies.
namespace CCMixter
{
    // ccMixter currently returns malformed oversized HTTP headers for large
    // JSON result pages. Three uploads per request is verified to work.
    static constexpr int pageSize = 3;

    struct Upload
    {
        int remoteId = 0;
        juce::String title, author, username, licenseUrl, pageUrl, tags;
        juce::String audioUrl, extension;
        double duration = 0.0;
    };

    inline juce::String field (const juce::var& value, std::initializer_list<const char*> keys)
    {
        auto* object = value.getDynamicObject();
        if (object == nullptr)
            return {};
        for (auto* key : keys)
        {
            auto v = object->getProperty (juce::Identifier (key));
            if (!v.isVoid() && v.toString().trim().isNotEmpty())
                return v.toString().trim();
        }
        return {};
    }

    inline juce::String normaliseUrl (juce::String url)
    {
        url = url.trim();
        if (url.startsWith ("//"))
            url = "https:" + url;
        else if (url.startsWith ("/"))
            url = "https://ccmixter.org" + url;
        else if (url.startsWithIgnoreCase ("http://ccmixter.org/"))
            url = "https://" + url.substring (7);
        else if (url.startsWithIgnoreCase ("http://www.ccmixter.org/"))
            url = "https://" + url.substring (7);
        return url;
    }

    inline int audioRank (juce::String extension)
    {
        extension = extension.trimCharactersAtStart (".").toLowerCase();
        if (extension == "mp3") return 1; // progressive preview, same file for drag
        if (extension == "ogg") return 2;
        if (extension == "wav" || extension == "wave") return 3;
        if (extension == "flac") return 4;
        if (extension == "aiff" || extension == "aif") return 5;
        return 100; // skip archives and other unplayable formats
    }

    inline juce::String fileExtension (const juce::var& file, const juce::String& url)
    {
        auto filename = field (file, { "file_name", "filename", "name" });
        auto fmt = field (file, { "file_format", "format" });
        if (auto* object = file.getDynamicObject())
        {
            auto info = object->getProperty ("file_format_info");
            if (auto* formatInfo = info.getDynamicObject())
            {
                auto n = formatInfo->getProperty ("format-name").toString();
                if (n.isNotEmpty())
                    fmt = n;
            }
        }

        auto path = filename.isNotEmpty() ? filename : url.upToFirstOccurrenceOf ("?", false, false);
        auto ext = path.fromLastOccurrenceOf (".", false, false).toLowerCase();
        if (audioRank (ext) < 100)
            return ext;

        fmt = fmt.toLowerCase();
        for (auto* accepted : { "mp3", "ogg", "wav", "flac", "aiff", "aif" })
            if (fmt.contains (accepted))
                return accepted;
        return {};
    }

    inline double parseDuration (juce::String value)
    {
        value = value.trim();
        if (value.isEmpty())
            return 0.0;
        if (!value.containsChar (':'))
            return juce::jmax (0.0, value.getDoubleValue());

        juce::StringArray sections;
        sections.addTokens (value, ":", "");
        double seconds = 0.0;
        for (const auto& part : sections)
            seconds = seconds * 60.0 + part.getDoubleValue();
        return juce::jmax (0.0, seconds);
    }

    inline void considerFile (const juce::var& file, Upload& upload, int& bestRank)
    {
        auto url = normaliseUrl (field (file, { "download_url", "file_url", "url" }));
        if (!url.startsWithIgnoreCase ("https://"))
            return;
        auto extension = fileExtension (file, url);
        int rank = audioRank (extension);
        if (rank >= bestRank || rank >= 100)
            return;
        upload.audioUrl = url;
        upload.extension = extension;
        if (upload.duration <= 0.0)
            upload.duration = parseDuration (field (file, { "file_duration", "duration", "length" }));
        bestRank = rank;
    }

    inline juce::String makeQueryUrl (const juce::String& search, int content, int voice,
                                      int style, int page, bool filesView = false,
                                      const juce::String& ids = {})
    {
        // The default view returns complete result sets including each upload's files[].
        // dataview=info is intended for upload details and truncates broad searches.
        juce::String url = "https://ccmixter.org/api/query?f=json";
        if (filesView)
            url += "&dataview=files";
        if (ids.isNotEmpty())
            return url + "&ids=" + juce::URL::addEscapeChars (ids, true);

        juce::StringArray tags;
        if (content == 1) tags.add ("acappella");
        if (content == 2) tags.add ("spoken_word");
        if (voice == 2) tags.add ("female_vocals");
        if (voice == 3) tags.add ("male_vocals");
        static const char* styles[] = { "", "", "soul", "jazz", "hip_hop", "downtempo", "ambient" };
        if (style >= 2 && style <= 6)
            tags.add (styles[style]);

        if (!tags.isEmpty())
            url += "&tags=" + tags.joinIntoString ("+") + "&type=all";
        if (search.trim().isNotEmpty())
            url += "&search=" + juce::URL::addEscapeChars (search.trim(), true) + "&search_type=all";
        url += "&limit=" + juce::String (pageSize) + "&offset=" + juce::String (juce::jmax (0, page - 1) * pageSize)
             + "&sort=date&ord=desc";
        return url;
    }

    inline std::vector<Upload> parseUploads (const juce::var& infoJson, const juce::var& fileJson)
    {
        std::vector<Upload> parsed;
        const auto* info = infoJson.getArray();
        if (info == nullptr)
            return parsed;

        std::map<int, std::vector<juce::var>> extraFiles;
        if (auto* files = fileJson.getArray())
        {
            for (const auto& f : *files)
            {
                int id = field (f, { "upload_id", "file_upload_id", "file_upload", "id" }).getIntValue();
                if (id <= 0)
                    continue;
                if (auto* obj = f.getDynamicObject())
                {
                    auto nested = obj->getProperty ("files");
                    if (auto* inner = nested.getArray())
                    {
                        for (const auto& item : *inner)
                            extraFiles[id].push_back (item);
                        continue;
                    }
                }
                extraFiles[id].push_back (f);
            }
        }

        for (const auto& row : *info)
        {
            Upload u;
            u.remoteId = field (row, { "upload_id", "id" }).getIntValue();
            if (u.remoteId <= 0 || u.remoteId >= 1000000000)
                continue;

            u.title = field (row, { "upload_name", "name", "title" });
            u.username = field (row, { "user_name", "username" });
            u.author = field (row, { "user_real_name", "user_name" });
            u.licenseUrl = normaliseUrl (field (row, { "license_url", "license" }));
            u.pageUrl = normaliseUrl (field (row, { "file_page_url", "page_url" }));
            if (u.pageUrl.isEmpty() && u.username.isNotEmpty())
                u.pageUrl = "https://ccmixter.org/files/" + u.username + "/" + juce::String (u.remoteId);
            u.tags = field (row, { "upload_tags", "tags" });
            u.duration = parseDuration (field (row, { "file_duration", "duration", "upload_duration" }));

            int rank = 100;
            if (auto* obj = row.getDynamicObject())
            {
                auto nested = obj->getProperty ("files");
                if (auto* files = nested.getArray())
                    for (const auto& f : *files)
                        considerFile (f, u, rank);
            }
            auto found = extraFiles.find (u.remoteId);
            if (found != extraFiles.end())
                for (const auto& f : found->second)
                    considerFile (f, u, rank);

            if (u.audioUrl.isNotEmpty()) // ZIP-only uploads never appear
                parsed.push_back (std::move (u));
        }
        return parsed;
    }

    inline juce::String requestHeaders (const juce::String& page = {})
    {
        auto referer = page.startsWithIgnoreCase ("https://ccmixter.org/")
                           ? page : juce::String ("https://ccmixter.org/");
        return "Referer: " + referer + "\r\n"
             + "User-Agent: FreesoundMini/1.0 (JUCE; ccMixter Query API)\r\n";
    }
}
