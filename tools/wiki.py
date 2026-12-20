#!/usr/bin/env python3
"""Compile repository Markdown into the offline wiki's text pages and topic index."""
import argparse
import re
import tomllib
from pathlib import Path
from urllib.parse import unquote, urlsplit

ID = re.compile(r"[a-z0-9][a-z0-9-]{0,62}\Z")
LINK = re.compile(r"\[([^\]]+)\]\(([^)]+)\)")


def clean(text):
    return ''.join(c for c in text if c == '\t' or ord(c) >= 32 and ord(c) != 127)


def field(text, limit):
    return clean(text).replace('\t', ' ').encode('utf-8')[:limit].decode('utf-8', 'ignore')


def topic_id(relative):
    if relative.as_posix() == 'index.md':
        return 'home'
    if relative.as_posix() == 'commands/index.md':
        return 'commands'
    value = relative.stem
    if not ID.fullmatch(value):
        raise ValueError('invalid wiki topic: ' + str(relative))
    return value


def render(text, source, paths):
    """Render the Markdown subset used in docs; keep code and navigation offline."""
    links = []

    def inline(value):
        def link(match):
            label, destination = match.groups()
            parsed = urlsplit(destination)
            if parsed.scheme or parsed.netloc:
                return label + ' (' + destination + ')'
            target = (source.parent / unquote(parsed.path)).resolve() if parsed.path else source
            topic = paths.get(target)
            if topic is None:
                # Repository source links are unavailable in an installed system.
                return label + ' (repository source)'
            if topic not in links:
                links.append(topic)
            return label + ' [' + str(links.index(topic) + 1) + ']'
        value = LINK.sub(link, value)
        value = re.sub(r'`([^`]+)`', r'\1', value)
        value = re.sub(r'\*\*([^*]+)\*\*', r'\1', value)
        return clean(value).expandtabs(4)

    output, paragraph = [], []
    code = False

    def flush():
        if paragraph:
            output.append(inline(' '.join(paragraph)))
            paragraph.clear()

    for raw in text.splitlines():
        line = raw.rstrip()
        if line.lstrip().startswith('```'):
            flush()
            code = not code
            output.append('')
        elif code:
            output.append('    ' + clean(line).expandtabs(4))
        elif not line.strip():
            flush()
            output.append('')
        elif re.match(r'^#{1,6} ', line):
            flush()
            title = inline(line.lstrip('#').strip())
            output.extend([title, '=' * len(title) if line.startswith('# ') else '-' * len(title)])
        elif re.match(r'^\s*\|?\s*:?-{3,}', line):
            flush()  # Markdown table separator, not page content.
        elif line.startswith('|'):
            flush()
            output.append(inline(line.strip('|').strip()))
        elif re.match(r'^\s*(?:[-*+] |\d+\. )', line):
            flush()
            output.append(inline(line))
        else:
            paragraph.append(line.strip())
    if code:
        raise ValueError('unclosed code fence in ' + str(source))
    flush()
    if len(links) > 128:
        raise ValueError('too many links in ' + str(source))
    # Collapse layout blanks while preserving indentation in code blocks.
    page = re.sub(r'\n{3,}', '\n\n', '\n'.join(output)).strip() + '\n'
    if len(page.encode()) > 262144:
        raise ValueError('wiki page is too large: ' + str(source))
    return page, links


def build(source, destination, owner_by_tool=None, package_names=None):
    source, destination = source.resolve(), destination.resolve()
    if destination == source or source in destination.parents or destination in source.parents:
        raise ValueError('wiki output must be outside the documentation source')
    files = sorted(source.rglob('*.md'))
    if not files or len(files) > 255:
        raise ValueError('wiki needs between 1 and 255 pages')
    paths, topics = {}, {}
    for path in files:
        topic = topic_id(path.relative_to(source))
        if topic in topics:
            raise ValueError('duplicate wiki topic: ' + topic)
        if path.is_symlink():
            raise ValueError('wiki source must not contain symlink pages')
        paths[path.resolve()] = topic
        topics[topic] = path
    rendered, records = {}, {}
    owner_by_tool = owner_by_tool or {}
    package_names = package_names or set()
    for topic, path in sorted(topics.items()):
        text = path.read_text()
        heading = re.search(r'^# (.+)$', text, re.M)
        if not heading:
            raise ValueError('missing page title: ' + str(path))
        title = heading[1]
        if path.parent.name == 'commands' and topic != 'commands':
            name = re.search(r'^## Name\s+([^\n]+)', text, re.M)
            summary = name[1].split(' - ', 1)[-1] if name else title
        else:
            summary = title
        page, links = render(text, path.resolve(), paths)
        rendered[topic] = (page, links)
        relative = path.relative_to(source)
        owner = owner_by_tool.get(topic, 'wiki') if relative.parent == Path('commands') else 'wiki'
        if relative.parent != Path('commands') and topic in package_names:
            owner = topic
        records.setdefault(owner, []).append(topic + '\t' + field(title, 127) + '\t' + field(summary, 255))
    indexes = {owner: '\n'.join(rows) + '\n' for owner, rows in records.items()}
    if any(len(index.encode()) > 131072 for index in indexes.values()):
        raise ValueError('wiki index is too large')
    destination.mkdir(parents=True, exist_ok=True)
    destination.chmod(0o755)
    for topic, (page, links) in rendered.items():
        for suffix, data in (('.txt', page), ('.links', ''.join(item + '\n' for item in links))):
            target = destination / (topic + suffix)
            target.write_text(data)
            target.chmod(0o644)
    # Only remove obsolete generated pages, never arbitrary destination files.
    for path in destination.iterdir():
        if path.suffix in ('.txt', '.links') and ID.fullmatch(path.stem) and path.stem not in topics:
            path.unlink()
    target = destination / 'index.tsv'
    target.write_text(indexes.get('wiki', ''))
    target.chmod(0o644)
    if owner_by_tool:
        fragments = destination / 'index.d'
        fragments.mkdir(exist_ok=True)
        fragments.chmod(0o755)
        for owner, index in indexes.items():
            if owner == 'wiki':
                continue
            target = fragments / (owner + '.tsv')
            target.write_text(index)
            target.chmod(0o644)
    return len(topics)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source', type=Path, default=Path(__file__).resolve().parents[1] / 'docs')
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--stock', type=Path, help='assign command pages to stock packages')
    args = parser.parse_args()
    try:
        owners, packages = None, None
        if args.stock:
            groups = tomllib.loads(args.stock.read_text())['package']
            owners = {tool: name for name, group in groups.items() for tool in group['tools']}
            packages = set(groups)
        build(args.source, args.output, owners, packages)
    except (OSError, ValueError) as error:
        parser.error(str(error))


if __name__ == '__main__':
    main()
