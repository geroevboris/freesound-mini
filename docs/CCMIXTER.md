# ccMixter in FreeSound Mini

This is the dedicated guide for the optional **ccMixter** source in the experimental `feature/ccmixter-source` branch. It does not replace the Freesound setup.

## Starting out

1. Open FreeSound Mini in Ableton Live and choose **ccMixter** from the source selector at the top.
2. **No account, API token, or OAuth setup is required** for ccMixter searches. The existing Freesound credentials are used only in Freesound mode.
3. Choose your content: **A Cappellas** (default), **Spoken**, or **All**.
4. Optionally choose **All Voices / Female / Male** and **Any Style / Soul / Jazz / Hip-Hop / Downtempo / Ambient**.
5. Type a search phrase and press Enter. You may leave the query blank to browse by tags alone.

The search uses ccMixter's public Query API 2.0 and its upload tags. Categories and gender are supplied by uploaders, so they are helpful but not perfect. A combination of several strict tags can yield few results; reset Style or Voice if that happens.

## Audition and transfer into Ableton

- Select a row or use the up/down arrow keys to audition its audio.
- Existing waveform navigation, gain, pitch, normalisation, loop and reverse preview controls remain available.
- Drag a row or waveform to Ableton. **The exact audio asset chosen for preview is the one saved and dragged**; there is no silent upgrade to a different WAV/FLAC stem.
- When an upload has an MP3 and a ZIP of stems, the plug-in picks the MP3 and ignores the ZIP. **ZIP-only uploads are omitted from results**. No archive download/extraction is attempted.
- Local ccMixter files are stored in the **ccMixter** subfolder of the existing sample directory; Freesound files remain in their original location.
- When a file is not downloaded yet, starting Drag may take a little time while the selected file downloads.
- Some audio URLs on ccMixter require an HTTP Referer. The integration includes a ccMixter Referer request header; availability and transfer speed still depend on the remote host.

## Licenses and author information

Click the sample information icon to see its author and a link to the uploaded Creative Commons license. Use **Open on ccMixter** for the original page. No license filtering is applied.

Licenses are not interchangeable. In particular, CC BY requires attribution and CC BY-NC generally does not permit commercial use without further permission. Check the exact license and any conditions on the original upload before publishing a track.

## Switching sources

Freesound and ccMixter have **different search controls**, independent saved query/results/page/filter state and distinct cached IDs. Switching sources does not add a second audio engine. Project save/restore keeps up to 120 results per source (plus queries and filter settings), but not the media inside the Ableton project. Previously downloaded files remain on disk.

The previous Freesound search history remains a Freesound-only feature for this first version. The ccMixter source restores the last viewed search instead of providing a multi-step Back history.

## Known limitations / test checklist

This branch is experimental and needs macOS/Ableton testing after CI compilation:

- [ ] Freesound mode unchanged (search, API auth, original masters, drag, favorites)
- [ ] ccMixter A Cappellas default search works without Freesound API key
- [ ] Female/Male and Style filters return correctly tagged results
- [ ] ZIP-only uploads do not appear; mixed audio+ZIP uploads show the playable audio
- [ ] Switching providers preserves both lists and filters
- [ ] Up/down preview has no regressions in latency/transport
- [ ] ccMixter preview plays and Drag imports the **same file**
- [ ] License and author link open the correct ccMixter upload
- [ ] Ableton project reopens to the previously selected source and search

**API caveat:** The old ccHost API is not perfectly uniform across uploads. This version searches with the default JSON dataview (which includes per-upload `files[]`) and only requests `dataview=files` when entries need extra file details. ccMixter currently returns malformed oversized responses for larger result pages, so the plugin requests three uploads per page and fetches additional pages as needed. Uploads without a usable direct audio link are omitted rather than shown as broken results. If a real ccMixter search returns no audio despite visible tracks on the website, please provide the search terms and one example upload URL so the parser can be adjusted without changing playback.

Sources: [ccMixter Query API 2.0](https://ccmixter.org/query-api), [ccMixter site](https://ccmixter.org).
