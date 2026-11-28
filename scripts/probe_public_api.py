#!/usr/bin/env python3
"""Read-only ccMixter public API contract smoke probe (no credentials)."""
import json
import urllib.error
import urllib.request
import time

requests = {
    "ccm-search-default": "https://ccmixter.org/api/query?f=json&reqtags=acappella&limit=3",
    "ccm-search-info": "https://ccmixter.org/api/query?f=json&dataview=info&reqtags=acappella&limit=3",
    "ccm-tag-3": "https://ccmixter.org/api/query?f=json&tags=acappella&type=all&limit=3",
    "ccm-tag-10": "https://ccmixter.org/api/query?f=json&tags=acappella&type=all&limit=10",
    "ccm-tag-35": "https://ccmixter.org/api/query?f=json&tags=acappella&type=all&limit=35",
    "ccm-reqtag-35": "https://ccmixter.org/api/query?f=json&reqtags=acappella&limit=35",
    "ccm-sort-3": "https://ccmixter.org/api/query?f=json&tags=acappella&type=all&limit=3&sort=date&ord=desc",
    "ccm-page-2": "https://ccmixter.org/api/query?f=json&tags=acappella&type=all&limit=3&offset=3&sort=date&ord=desc",
    "ccm-female-3": "https://ccmixter.org/api/query?f=json&tags=acappella+female_vocals&type=all&limit=3",
    "ccm-files-by-id": "https://ccmixter.org/api/query?f=json&dataview=files&ids=69671",
    "fs-new-endpoint": "https://freesound.org/apiv2/search/?query=piano",
    "fs-old-endpoint": "https://freesound.org/apiv2/search/text/?query=piano",
}

for name, url in requests.items():
    print("\n", name, url.split("?")[0], flush=True)
    request = urllib.request.Request(url, headers={"User-Agent": "FreesoundMini-API-Diagnostics/1.0", "Accept": "application/json"})
    try:
        with urllib.request.urlopen(request, timeout=14) as response:
            raw = response.read(2048 * 1024)
            print("HTTP", response.status, "bytes", len(raw), flush=True)
            try:
                data = json.loads(raw)
            except ValueError:
                print("non-json response; prefix:", repr(raw[:150]), flush=True)
                continue
            if isinstance(data, list):
                print("list count:", len(data), flush=True)
                if data:
                    row = data[0]
                    if isinstance(row, dict):
                        print("entry keys:", sorted(row), flush=True)
                        if isinstance(row.get("files"), list):
                            from urllib.parse import urlsplit
                            from collections import Counter
                            good = []
                            for upload in data:
                                for file in upload.get("files", []):
                                    filename = file.get("file_name", "").lower()
                                    url = file.get("download_url", "")
                                    if any(filename.endswith("." + e) for e in ["mp3","wav","flac","ogg","aiff","aif"]):
                                        good.append((filename, urlsplit(url).scheme, urlsplit(url).netloc))
                            print("playable total:", len(good), "schemes:", dict(Counter(x[1] for x in good)), "audio extensions:", dict(Counter(x[0].rsplit(".",1)[-1] for x in good)), flush=True)
                            if name == "ccm-tag-3":
                                from urllib.request import Request
                                first = next((file for upload in data for file in upload.get("files", [])
                                              if file.get("file_name", "").lower().endswith(".mp3")
                                              and file.get("download_url", "").startswith("https://")), None)
                                if first:
                                    link = first["download_url"]
                                    try:
                                        with urllib.request.urlopen(Request(link, headers={
                                            "User-Agent": "FreesoundMini/1.0 (JUCE; ccMixter Query API)",
                                            "Referer": data[0].get("file_page_url") or "https://ccmixter.org/",
                                            "Range": "bytes=0-63",
                                        }), timeout=12) as audio:
                                            print("preview transfer HTTP", audio.status,
                                                  "content-type", audio.headers.get("content-type"),
                                                  "first bytes", len(audio.read(64)), flush=True)
                                    except Exception as e:
                                        print("preview transfer ERROR", type(e).__name__, str(e)[:100], flush=True)
                        for field in ["files", "file", "download_url", "file_url"]:
                            if field in row:
                                v = row[field]
                                print(field, "type:", type(v).__name__, "count:", len(v) if isinstance(v, (list, dict)) else "-", flush=True)
                                if isinstance(v, list) and v and isinstance(v[0], dict):
                                    print("inner keys:", sorted(v[0]), flush=True)
            elif isinstance(data, dict):
                print("root keys:", sorted(data), flush=True)
                if "results" in data and isinstance(data["results"], list) and data["results"]:
                    print("result keys:", sorted(data["results"][0]), flush=True)
    except urllib.error.HTTPError as error:
        print("HTTP", error.code, "content-type", error.headers.get("Content-Type"), flush=True)
    except Exception as error:
        print("ERROR", type(error).__name__, str(error)[:180], flush=True)
    time.sleep(0.3)
