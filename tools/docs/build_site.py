#!/usr/bin/env python3
"""Build the documentation website from docs/.

Every Markdown page under docs/ becomes an HTML page with the same path
(foo.md -> foo.html). Pages are rendered by GitHub's own Markdown renderer
(the REST endpoint POST /markdown, mode gfm), so the website shows exactly
what the repository shows: tables, alerts, footnotes and the raw HTML the
pages use (the right-to-left blocks of the Arabic pages) all come out the
same. The script only adds the frame around each page:

  - a top bar (home, the book, the documentation index, the other
    language's copy of the page, the repository),
  - a sidebar: the book's table of contents (docs/<lang>/book/SUMMARY.md)
    on book pages, the documentation index (docs/<lang>/index.md) on the
    others,
  - previous/next links in the book, in SUMMARY.md order,
  - an "edit this page" link.

Relative links between pages are rewritten to the HTML pages; a link to a
file outside docs/ (the README, library/, tests/) points at the file in the
repository. Arabic pages are laid out right to left.

Usage:
  tools/docs/build_site.py --out _site
Environment:
  GITHUB_TOKEN       raises the API's rate limit (the workflow passes it)
  GITHUB_REPOSITORY  owner/name, for repository links (default below)
  GITHUB_REF_NAME    the branch the "edit" links point at (default main)

It needs nothing beyond the standard library and network access to
api.github.com. The docs workflow (.github/workflows/docs.yml) runs it and
publishes the result to GitHub Pages.
"""

import argparse
import concurrent.futures
import html
import json
import os
import posixpath
import re
import shutil
import sys
import time
import urllib.error
import urllib.request

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
DOCS = os.path.join(ROOT, "docs")
LANGS = ("en", "ar")
API = "https://api.github.com/markdown"

TEXT = {
    "en": {
        "home": "Home",
        "book": "The Book",
        "docs": "Documentation",
        "repo": "GitHub",
        "other": "العربية",
        "prev": "Previous",
        "next": "Next",
        "edit": "Edit this page on GitHub",
        "menu": "Contents",
        "site": "SultanC",
    },
    "ar": {
        "home": "الرئيسية",
        "book": "الكتاب",
        "docs": "التوثيق",
        "repo": "GitHub",
        "other": "English",
        "prev": "السابق",
        "next": "التالي",
        "edit": "حرر هذه الصفحة على GitHub",
        "menu": "المحتويات",
        "site": "السلطان",
    },
}


# ---------------------------------------------------------------- rendering

def render_markdown(text, repo, token):
    """The page's HTML, from GitHub's renderer. Retries rate limits."""
    body = json.dumps({"text": text, "mode": "gfm", "context": repo}).encode("utf-8")
    headers = {
        "Accept": "application/vnd.github+json",
        "Content-Type": "application/json",
        "User-Agent": "sultanc-docs-site",
        "X-GitHub-Api-Version": "2022-11-28",
    }
    if token:
        headers["Authorization"] = "Bearer " + token
    delay = 5
    for attempt in range(8):
        request = urllib.request.Request(API, data=body, headers=headers, method="POST")
        try:
            with urllib.request.urlopen(request, timeout=120) as response:
                return response.read().decode("utf-8")
        except urllib.error.HTTPError as error:
            # A secondary rate limit answers 403 (or 429), at times with
            # neither Retry-After nor X-RateLimit-Remaining; GitHub's
            # guidance is then to wait at least a minute before retrying.
            detail = error.read().decode("utf-8", "replace").lower()
            secondary = error.code in (403, 429) and "rate limit" in detail
            limited = error.code == 429 or secondary or (
                error.code == 403 and (error.headers.get("X-RateLimit-Remaining") == "0"
                                       or error.headers.get("Retry-After")))
            if (limited or error.code in (500, 502, 503, 504)) and attempt < 7:
                wait = error.headers.get("Retry-After")
                if wait and wait.isdigit():
                    time.sleep(int(wait))
                else:
                    time.sleep(max(delay, 60) if secondary else delay)
                delay = min(delay * 2, 120)
                continue
            raise
        except urllib.error.URLError:
            if attempt < 7:
                time.sleep(delay)
                delay = min(delay * 2, 120)
                continue
            raise
    raise RuntimeError("unreachable")


HREF = re.compile(r'(\s(?:href|src))="([^"]*)"')


def is_external(link):
    return (
        link.startswith("#")
        or "://" in link
        or link.startswith("mailto:")
        or link.startswith("data:")
        or link.startswith("//")
    )


def rewrite_link(link, page, repo, branch, docs_files):
    """A link of the page (a path under docs/, POSIX form) for the website."""
    if not link or is_external(link):
        return link
    target, _, fragment = link.partition("#")
    if not target:
        return link
    if target.startswith("/"):
        resolved = posixpath.normpath(target.lstrip("/"))
    else:
        resolved = posixpath.normpath(posixpath.join("docs", posixpath.dirname(page), target))
    suffix = ("#" + fragment) if fragment else ""
    if resolved.startswith("docs/"):
        inside = resolved[len("docs/"):]
        if inside.endswith(".md"):
            if inside not in docs_files:
                print("warning: %s links to missing %s" % (page, resolved), file=sys.stderr)
            inside = inside[:-3] + ".html"
        elif os.path.isdir(os.path.join(DOCS, inside)):
            index = posixpath.join(inside, "index.md")
            readme = posixpath.join(inside, "README.md")
            if index in docs_files:
                inside = index[:-3] + ".html"
            elif readme in docs_files:
                inside = readme[:-3] + ".html"
            else:
                return "https://github.com/%s/tree/%s/%s%s" % (repo, branch, resolved, suffix)
        return posixpath.relpath(inside, posixpath.dirname(page) or ".") + suffix
    kind = "tree" if os.path.isdir(os.path.join(ROOT, resolved)) else "blob"
    return "https://github.com/%s/%s/%s/%s%s" % (repo, kind, branch, resolved, suffix)


def fix_html(rendered, page, repo, branch, docs_files):
    """GitHub prefixes heading and footnote ids with user-content- and resolves
    them with a script on github.com; the website uses the plain ids."""
    rendered = rendered.replace('id="user-content-', 'id="').replace('name="user-content-', 'name="')
    rendered = rendered.replace('href="#user-content-', 'href="#')
    return HREF.sub(
        lambda m: '%s="%s"' % (m.group(1), html.escape(
            rewrite_link(html.unescape(m.group(2)), page, repo, branch, docs_files), quote=True)),
        rendered,
    )


# ------------------------------------------------------------- navigation

LINK = re.compile(r"\[([^\]]+)\]\(([^)\s]+)\)")


def strip_inline(text):
    """Plain text of a Markdown title: no code marks, emphasis or links."""
    text = LINK.sub(r"\1", text)
    return re.sub(r"[`*_]", "", text).strip()


def page_title(markdown, fallback):
    for line in markdown.splitlines():
        if line.startswith("# "):
            return strip_inline(line[2:])
    return fallback


def parse_summary(lang):
    """The book's contents: a list of (kind, depth, title, page) where kind
    is 'part' (a heading) or 'link'; page is relative to docs/."""
    path = os.path.join(DOCS, lang, "book", "SUMMARY.md")
    entries = []
    if not os.path.exists(path):
        return entries
    with open(path, encoding="utf-8") as handle:
        for line in handle:
            stripped = line.rstrip("\n")
            if stripped.startswith("## "):
                entries.append(("part", 0, strip_inline(stripped[3:]), None))
                continue
            match = LINK.search(stripped)
            if not match:
                continue
            indent = len(stripped) - len(stripped.lstrip(" "))
            depth = indent // 4
            if stripped.lstrip().startswith("-"):
                depth += 1
            target = posixpath.normpath(posixpath.join(lang, "book", match.group(2)))
            entries.append(("link", depth, strip_inline(match.group(1)), target))
    return entries


def parse_index(lang):
    """The documentation index as sections: [(heading, [(title, page)])]."""
    path = os.path.join(DOCS, lang, "index.md")
    sections = []
    if not os.path.exists(path):
        return sections
    with open(path, encoding="utf-8") as handle:
        for line in handle:
            if line.startswith("## "):
                sections.append((strip_inline(line[3:]), []))
            elif line.startswith("|") and sections:
                match = LINK.search(line.split("|")[1])
                if match and not is_external(match.group(2)):
                    target = posixpath.normpath(posixpath.join(lang, match.group(2)))
                    sections[-1][1].append((strip_inline(match.group(1)), target))
    return sections


def nav_href(target, page):
    if target.endswith(".md"):
        target = target[:-3] + ".html"
    return posixpath.relpath(target, posixpath.dirname(page) or ".")


def book_sidebar(lang, page, summary):
    out = []
    for kind, depth, title, target in summary:
        if kind == "part":
            out.append('<p class="part">%s</p>' % html.escape(title))
            continue
        current = ' class="current" aria-current="page"' if target == page else ""
        out.append('<a%s style="--depth:%d" href="%s">%s</a>' % (
            current, depth, html.escape(nav_href(target, page)), html.escape(title)))
    return "\n".join(out)


def index_sidebar(lang, page, sections):
    out = ['<a href="%s"%s>%s</a>' % (
        html.escape(nav_href(lang + "/index.md", page)),
        ' class="current"' if page == lang + "/index.md" else "",
        html.escape(TEXT[lang]["docs"]))]
    for heading, links in sections:
        out.append('<p class="part">%s</p>' % html.escape(heading))
        for title, target in links:
            current = ' class="current" aria-current="page"' if target == page else ""
            out.append('<a%s href="%s">%s</a>' % (
                current, html.escape(nav_href(target, page)), html.escape(title)))
    return "\n".join(out)


# ----------------------------------------------------------------- frame

TEMPLATE = """<!DOCTYPE html>
<html lang="{lang}" dir="{dir}">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>{title} · {site}</title>
<link rel="stylesheet" href="{root}assets/site.css">
</head>
<body>
<header class="topbar">
  <label class="menu-button" for="menu-toggle" aria-label="{menu}">&#9776;</label>
  <a class="brand" href="{root}index.html">{site}</a>
  <nav>
    <a href="{book}">{book_label}</a>
    <a href="{docs}">{docs_label}</a>
    {other}
    <a href="https://github.com/{repo}">{repo_label}</a>
  </nav>
</header>
<input type="checkbox" id="menu-toggle" hidden>
<div class="layout">
  <aside class="sidebar">
{sidebar}
  </aside>
  <main>
    <article class="markdown-body">
{body}
    </article>
    {pager}
    <footer><a href="https://github.com/{repo}/edit/{branch}/docs/{page}">{edit}</a></footer>
  </main>
</div>
</body>
</html>
"""


def frame(page, title, body, repo, branch, docs_files, summary, sections):
    lang = page.split("/", 1)[0] if page.split("/", 1)[0] in LANGS else "en"
    text = TEXT[lang]
    depth = page.count("/")
    root = "../" * depth
    in_book = page.startswith(lang + "/book/")
    sidebar = book_sidebar(lang, page, summary[lang]) if in_book else index_sidebar(lang, page, sections[lang])

    other_lang = "ar" if lang == "en" else "en"
    other = ""
    if page.startswith(lang + "/"):
        twin = other_lang + page[len(lang):]
        if twin in docs_files:
            other = '<a href="%s" hreflang="%s">%s</a>' % (
                html.escape(nav_href(twin, page)), other_lang, text["other"])

    pager = ""
    if in_book:
        pages = [t for kind, _, _, t in summary[lang] if kind == "link"]
        if page in pages:
            i = pages.index(page)
            parts = []
            if i > 0:
                parts.append('<a class="prev" href="%s">%s</a>' % (
                    html.escape(nav_href(pages[i - 1], page)), text["prev"]))
            if i + 1 < len(pages):
                parts.append('<a class="next" href="%s">%s</a>' % (
                    html.escape(nav_href(pages[i + 1], page)), text["next"]))
            pager = '<nav class="pager">%s</nav>' % "".join(parts)

    return TEMPLATE.format(
        lang=lang,
        dir="rtl" if lang == "ar" else "ltr",
        title=html.escape(title),
        site=text["site"],
        root=root,
        menu=text["menu"],
        book=html.escape(nav_href(lang + "/book/title-page.md", page)),
        book_label=text["book"],
        docs=html.escape(nav_href(lang + "/index.md", page)),
        docs_label=text["docs"],
        other=other,
        repo=repo,
        repo_label=text["repo"],
        sidebar=sidebar,
        body=body,
        pager=pager,
        branch=branch,
        page=page,
        edit=text["edit"],
    )


LANDING = """<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>SultanC · السلطان</title>
<link rel="stylesheet" href="assets/site.css">
</head>
<body class="landing">
<main>
  <h1>SultanC <span dir="rtl" lang="ar">· السلطان</span></h1>
  <p>A self-hosted systems programming language whose keywords exist in Arabic and in English.</p>
  <p dir="rtl" lang="ar">لغة برمجة أنظمة تُكتب بالعربية، ومترجمها مكتوب بها.</p>
  <div class="cards">
    <section dir="ltr" lang="en">
      <h2>English</h2>
      <a href="en/book/title-page.html">The SultanC Book</a>
      <a href="en/index.html">Documentation</a>
      <a href="en/reference/command-line.html">The sultanc command</a>
    </section>
    <section dir="rtl" lang="ar">
      <h2>العربية</h2>
      <a href="ar/book/title-page.html">كتاب السلطان</a>
      <a href="ar/index.html">التوثيق</a>
      <a href="ar/reference/command-line.html">الأمر sultanc</a>
    </section>
  </div>
  <p class="source"><a href="https://github.com/{repo}">github.com/{repo}</a></p>
</main>
</body>
</html>
"""


# ------------------------------------------------------------------ main

def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--out", default=os.path.join(ROOT, "build", "site"), help="output directory")
    parser.add_argument("--jobs", type=int, default=4, help="pages rendered at once")
    args = parser.parse_args()

    repo = os.environ.get("GITHUB_REPOSITORY", "sultan-language/sultanc")
    branch = os.environ.get("GITHUB_REF_NAME", "main")
    token = os.environ.get("GITHUB_TOKEN", "")
    out = os.path.abspath(args.out)

    docs_files = set()
    assets = []
    for directory, _, files in os.walk(DOCS):
        for name in files:
            path = os.path.relpath(os.path.join(directory, name), DOCS).replace(os.sep, "/")
            (docs_files.add(path) if name.endswith(".md") else assets.append(path))

    summary = {lang: parse_summary(lang) for lang in LANGS}
    sections = {lang: parse_index(lang) for lang in LANGS}

    if os.path.exists(out):
        shutil.rmtree(out)
    os.makedirs(os.path.join(out, "assets"))
    shutil.copy(os.path.join(ROOT, "tools", "docs", "site.css"), os.path.join(out, "assets", "site.css"))
    for asset in assets:
        os.makedirs(os.path.dirname(os.path.join(out, asset)), exist_ok=True)
        shutil.copy(os.path.join(DOCS, asset), os.path.join(out, asset))

    def build(page):
        with open(os.path.join(DOCS, page), encoding="utf-8") as handle:
            markdown = handle.read()
        rendered = render_markdown(markdown, repo, token)
        body = fix_html(rendered, page, repo, branch, docs_files)
        title = page_title(markdown, posixpath.basename(page)[:-3])
        target = os.path.join(out, page[:-3] + ".html")
        os.makedirs(os.path.dirname(target), exist_ok=True)
        with open(target, "w", encoding="utf-8") as handle:
            handle.write(frame(page, title, body, repo, branch, docs_files, summary, sections))
        return page

    pages = sorted(docs_files)
    with concurrent.futures.ThreadPoolExecutor(max_workers=max(1, args.jobs)) as pool:
        for done, page in enumerate(pool.map(build, pages), 1):
            print("[%d/%d] %s" % (done, len(pages), page))

    with open(os.path.join(out, "index.html"), "w", encoding="utf-8") as handle:
        handle.write(LANDING.replace("{repo}", repo))
    print("site: %s (%d pages)" % (out, len(pages)))


if __name__ == "__main__":
    main()
