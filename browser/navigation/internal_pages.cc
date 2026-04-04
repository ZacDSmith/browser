#include "browser/navigation/internal_pages.h"

#include <iomanip>
#include <sstream>
#include <string>

namespace browser::navigation {

namespace {

std::string PercentEncode(const std::string& input) {
  std::ostringstream encoded;
  encoded << std::uppercase << std::hex;

  for (unsigned char value : input) {
    const bool is_unreserved =
        (value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z') ||
        (value >= '0' && value <= '9') || value == '-' || value == '_' || value == '.' ||
        value == '~';
    if (is_unreserved) {
      encoded << static_cast<char>(value);
    } else {
      encoded << '%' << std::setw(2) << std::setfill('0') << static_cast<int>(value);
    }
  }

  return encoded.str();
}

std::string BuildNewTabHtml() {
  return R"(<!doctype html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>New Tab</title>
  <style>
    :root {
      color-scheme: light;
      --bg: #f6f3ea;
      --card: #fffaf0;
      --ink: #1b1f23;
      --muted: #5b6470;
      --accent: #bb5500;
      --line: #d9cfbf;
    }
    * { box-sizing: border-box; }
    body {
      margin: 0;
      min-height: 100vh;
      font-family: "Segoe UI", sans-serif;
      color: var(--ink);
      background:
        radial-gradient(circle at top left, #ffe6b8 0, transparent 28%),
        linear-gradient(180deg, var(--bg), #efe8da);
      display: grid;
      place-items: center;
      padding: 24px;
    }
    .card {
      width: min(720px, 100%);
      background: rgba(255,250,240,0.92);
      border: 1px solid var(--line);
      border-radius: 18px;
      padding: 28px;
      box-shadow: 0 18px 50px rgba(45, 31, 0, 0.10);
    }
    h1 {
      margin: 0 0 10px;
      font-size: clamp(28px, 5vw, 46px);
      line-height: 1;
    }
    p {
      margin: 0;
      color: var(--muted);
      font-size: 16px;
      line-height: 1.5;
    }
    .grid {
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(180px, 1fr));
      gap: 14px;
      margin-top: 24px;
    }
    .tile {
      border: 1px solid var(--line);
      border-radius: 14px;
      padding: 16px;
      background: white;
    }
    .eyebrow {
      color: var(--accent);
      font-size: 12px;
      font-weight: 700;
      text-transform: uppercase;
      letter-spacing: 0.08em;
      margin-bottom: 8px;
    }
    strong {
      display: block;
      margin-bottom: 6px;
      font-size: 15px;
    }
    code {
      background: #f3ecdf;
      border-radius: 8px;
      padding: 2px 6px;
    }
  </style>
</head>
<body>
  <main class="card">
    <div class="eyebrow"><Browser></div>
    <h1>New Tab</h1>
    <p>This is the first internal page for the MVP. Use the address bar above to open a site or search the web.</p>
    <section class="grid">
      <article class="tile">
        <div class="eyebrow">Quick Tip</div>
        <strong>Search directly from the address bar</strong>
        <p>Typing plain text will route to a search query automatically.</p>
      </article>
      <article class="tile">
        <div class="eyebrow">M3 Progress</div>
        <strong>Downloads panel is live</strong>
        <p>Open the <code>Downloads</code> panel to watch browser download state updates.</p>
      </article>
      <article class="tile">
        <div class="eyebrow">Next Up</div>
        <strong>History and bookmarks surfaces</strong>
        <p>The internal plumbing is landing first, then we’ll expose it in the shell.</p>
      </article>
    </section>
  </main>
</body>
</html>)";
}

}  // namespace

bool IsNewTabUrl(const std::string& url) { return url == kNewTabUrl; }

std::string GetNewTabDataUrl() {
  static const std::string data_url =
      "data:text/html;charset=utf-8," + PercentEncode(BuildNewTabHtml());
  return data_url;
}

std::string ResolveEngineUrl(const std::string& url) {
  return IsNewTabUrl(url) ? GetNewTabDataUrl() : url;
}

}  // namespace browser::navigation
