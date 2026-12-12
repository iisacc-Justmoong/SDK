#!/usr/bin/env python3
"""Synchronize this module's Markdown entry points and specification projections."""
import argparse
import collections
import copy
import hashlib
import json
from pathlib import Path
import re

PROVENANCE = dict(generator="codex-document-projection", version="1.0.0", profile="lossless-blocks-v1", derived=True)
HEADING = re.compile(r"^ {0,3}(#{1,6})[ \t]+(.+?)\s*$")
LIST = re.compile(r"^[ \t]*([-+*]|\d+[.)])[ \t]+(.*)")
FENCE = re.compile(r"^ {0,3}(\x60{3,}|~{3,})([^\r\n]*)")
RULE = re.compile(r"\b(must|required|never|do not|ensure|only)\b|금지|반드시|해야|하지 않는다|보존한다|검증한다", re.I)
LINK = re.compile(r"(?<!!)\[([^\]\n]*)\]\((<[^>]+>|[^\s)]+)(?:[ \t]+[\"'][^\n]*?[\"'])?\)")
COMMANDS = {"sh", "bash", "zsh", "shell", "shell-session", "fish", "powershell", "ps1", "pwsh", "cmd", "bat", "console"}

def parse_blocks(lines):
    def kind(line):
        if not line.strip(): return "blank"
        if FENCE.match(line): return "fenced_code"
        if HEADING.match(line): return "heading"
        if re.fullmatch(r" {0,3}(?:(?:\*[ \t]*){3,}|(?:-[ \t]*){3,}|(?:_[ \t]*){3,})", line.rstrip("\r\n")):
            return "thematic_break"
        if LIST.match(line): return "list"
        if re.match(r"^ {0,3}<(?:(?:!--)|(?:/?[A-Za-z][\w:-]*(?:[ \t/>])))", line): return "html"
        if re.match(r"^ {0,3}>", line): return "quote"
        return "paragraph"

    i = 0
    while i < len(lines):
        j = i + 1
        line = lines[i]
        k = kind(line)
        fields = {}
        if k == "fenced_code":
            marker, info = FENCE.match(line).groups()
            end = re.compile(r"^ {0,3}" + re.escape(marker[0]) + "{%d,}[ \t]*$" % len(marker))
            while j < len(lines) and not end.fullmatch(lines[j].rstrip("\r\n")): j += 1
            closed = j < len(lines)
            fields = dict(language=info.strip().split(maxsplit=1)[0] if info.strip() else "",
                          code="".join(lines[i+1:j]), closed=closed)
            j += closed
        elif k == "heading":
            marks, title = HEADING.match(line).groups()
            fields = dict(level=len(marks), title=re.sub(r"[ \t]+#+[ \t]*$", "", title))
        elif k == "list":
            while j < len(lines) and (kind(lines[j]) == "list" or
                  (kind(lines[j]) == "paragraph" and lines[j].startswith(("  ", "\t")))): j += 1
            items = []
            for item in lines[i:j]:
                m = LIST.match(item)
                if not m:
                    items[-1]["text"] += " " + item.strip()
                    continue
                marker, text = m.groups()
                task = re.match(r"^\[([ xX])\]\s+(.*)$", text)
                items.append(dict(marker=marker, text=task[2] if task else text.strip(),
                                  checked=(task[1].lower() == "x") if task else None))
            fields = dict(items=items)
        elif k == "html" and line.lstrip().startswith("<!--") and "-->" not in line:
            while j < len(lines):
                j += 1
                if "-->" in lines[j-1]: break
        elif k in {"paragraph", "quote"}:
            while j < len(lines) and kind(lines[j]) == k: j += 1
        yield dict(kind=k, start_line=i+1, end_line=j, raw="".join(lines[i:j]), **fields)
        i = j


def project(doc, data):
    lines = data.decode("utf-8").splitlines(keepends=True)
    old_heading_anchors = {(h["title"], h["level"]): h["anchor"] for h in doc["outline"]}
    old_rules = {r["text"] for r in doc["indexes"]["directive_candidates"]}
    old_other = collections.defaultdict(list)
    for b in doc["blocks"]:
        old_other[b["raw"]].append(b)
    blocks, headings, stack = [], [], []
    indexes = {k: [] for k in ("directive_candidates", "commands", "links", "tables")}
    used_anchors = set()
    for n, b in enumerate(parse_blocks(lines), 1):
        first, last = b["start_line"], b["end_line"]
        # Preserve richer original classifications for exactly unchanged spans.
        same = old_other.get(b["raw"], [])
        if same:
            b = {**same[0], "start_line": first, "end_line": last}
        ident = b["id"] = f"b{n:06}"
        blocks.append(b)
        kind = b["kind"]
        if kind == "heading":
            level, title = b["level"], b["title"]
            while stack and stack[-1]["level"] >= level: stack.pop()
            anchor = old_heading_anchors.get((title, level)) or re.sub(r"[^\w -]", "", title.lower()).replace(" ", "-")
            base = anchor
            suffix = 1
            while anchor in used_anchors:
                anchor = f"{base}-{suffix}"
                suffix += 1
            used_anchors.add(anchor)
            h = dict(block_id=ident, parent_id=stack[-1]["block_id"] if stack else None,
                     level=level, title=title, anchor=anchor, start_line=first)
            stack.append(h)
            headings.append(h)
        if kind == "fenced_code":
            if b["language"].casefold() in COMMANDS:
                indexes["commands"].append(dict(block_id=ident, language=b["language"], code=b["code"]))
            continue
        if kind in {"indented_code", "html", "front_matter"}: continue
        if kind == "table":
            prior = next((x for x in doc["indexes"]["tables"] if same and x["block_id"] == same[0]["id"]), None)
            if prior: indexes["tables"].append({**prior, "block_id": ident})
        for lineno in range(first, last+1):
            line = lines[lineno-1].strip()
            if line and (line in old_rules or kind in {"paragraph", "list", "quote"} and RULE.search(line)):
                indexes["directive_candidates"].append(dict(block_id=ident, line=lineno, text=line, basis="lexical_match", context=kind))
            for label, dest in LINK.findall(line):
                dest = dest.removeprefix("<").removesuffix(">")
                category = "anchor" if dest.startswith("#") else "external" if re.match(r"^[\w+.-]+:|^//", dest) else "relative"
                indexes["links"].append(dict(block_id=ident, label=label, target=dest, kind=category, line=lineno))
    out = copy.deepcopy(doc)
    out["source"].update(sha256=hashlib.sha256(data).hexdigest(), bytes=len(data), line_count=len(lines))
    if headings and headings[0]["level"] == 1:
        out["document"]["title"] = headings[0]["title"]
    out.update(blocks=blocks, outline=headings, indexes=indexes, provenance=PROVENANCE)
    return out


def encode(obj):
    return (json.dumps(obj, ensure_ascii=False, indent=2) + "\n").encode()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    name = root.name
    identity = {"id": "urn:iisacc:project:SDK%2F" + name, "name": name,
                "root": "SDK/" + name, "kind": "sdk"}
    entries = [("AGENTS.md", "docs/Entrypoints/AGENT.agent.json", "instructions", "ko"),
               ("README.md", "docs/Entrypoints/README.agent.json", "overview", "en"),
               ("docs/Specification.md", "docs/Specification.agent.json", "specification", "ko")]
    index = {"format": "iisacc.agent-document-index", "schema_version": 1, "project": identity,
             "documentation_root": "docs", "agent_schema": "docs/agent-document.schema.json",
             "documents": [], "layout": {"human_entry": "README.md", "agent_entry": "AGENTS.md",
             "human_format": "markdown", "agent_format": "structured_json", "source_authority": "markdown"},
             "provenance": PROVENANCE}
    updates = []
    for source, target, role, language in entries:
        data = (root / source).read_bytes()
        digest = hashlib.sha256(data).hexdigest()
        ident = "urn:iisacc:document:" + hashlib.sha256((identity["root"] + "/" + source).encode()).hexdigest()
        path = root / target
        if path.exists():
            doc = json.loads(path.read_bytes())
        else:
            doc = {"format": "iisacc.agent-document", "schema_version": 1, "document_id": ident,
                   "project": identity, "source": {"path": source, "sha256": "", "bytes": 0,
                   "line_count": 0, "encoding": "utf-8", "language": language},
                   "document": {"title": "", "role": role, "authority": "markdown_source"},
                   "blocks": [], "outline": [], "indexes": {"directive_candidates": [], "commands": [],
                   "links": [], "tables": []}, "provenance": PROVENANCE}
        projected = encode(project(doc, data))
        if not path.exists() or path.read_bytes() != projected:
            updates.append((path, projected))
        index["documents"].append({"document_id": ident, "source": source, "agent_json": target,
                                   "source_sha256": digest, "role": role})
    path = root / "docs/agent-index.json"
    projected = encode(index)
    if not path.exists() or path.read_bytes() != projected:
        updates.append((path, projected))
    if args.check and updates:
        for path, _ in updates: print("stale:", path)
        return 1
    for path, data in updates:
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
