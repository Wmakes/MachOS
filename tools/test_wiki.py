#!/usr/bin/env python3
"""Check wiki text rendering, navigation, and the installed data contract."""
import tempfile
import tomllib
import unittest
from pathlib import Path
import wiki


class WikiTests(unittest.TestCase):
    def test_code_links_tables_and_unicode(self):
        page = Path('/manual/page.md')
        other = Path('/manual/other.md')
        text, links = wiki.render('''# Page

A wrapped
paragraph with **bold** and `flags`.

[Other](other.md#section), [again](other.md) and [external](https://example.com).

| Key | Value |
| --- | --- |
| locale | zażółć |

```sh
echo '**literal** [link](other.md)'
```
''', page, {page: 'page', other: 'other'})
        self.assertIn('A wrapped paragraph with bold and flags.', text)
        self.assertIn('Other [1], again [1]', text)
        self.assertIn('external (https://example.com)', text)
        self.assertIn('locale | zażółć', text)
        self.assertIn("    echo '**literal** [link](other.md)'", text)
        self.assertNotIn('| --- |', text)
        self.assertEqual(links, ['other'])

    def test_unavailable_source_links_and_control_bytes(self):
        page = Path('/manual/page.md')
        text, links = wiki.render('# Safe\n\n[code](../src/code.mach)\n\nESC:\x1b[31m\n', page, {page: 'page'})
        self.assertIn('code (repository source)', text)
        self.assertNotIn('\x1b', text)
        self.assertEqual(links, [])

    def test_incomplete_code_and_unsafe_topics_rejected(self):
        with self.assertRaises(ValueError):
            wiki.render('# Page\n```sh\nno closing fence', Path('/p.md'), {})
        with self.assertRaises(ValueError):
            wiki.topic_id(Path('bad name.md'))

    def test_build_rejects_topic_collisions_and_in_place_output(self):
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / 'docs'
            source.mkdir()
            (source / 'commands').mkdir()
            (source / 'test.md').write_text('# Test\n')
            (source / 'commands/test.md').write_text('# test(1)\n')
            with self.assertRaises(ValueError):
                wiki.build(source, Path(directory) / 'output')
            with self.assertRaises(ValueError):
                wiki.build(source, source / 'output')

    def test_stock_package_indexes_cover_every_page_once(self):
        root = Path(__file__).resolve().parents[1]
        groups = tomllib.loads((root / 'packages/stock.toml').read_text())['package']
        owners = {tool: name for name, group in groups.items() for tool in group['tools']}
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory) / 'wiki'
            count = wiki.build(root / 'docs', output, owners, set(groups))
            indexes = [output / 'index.tsv', *sorted((output / 'index.d').glob('*.tsv'))]
            claims = {}
            for index in indexes:
                package = 'wiki' if index.name == 'index.tsv' else index.stem
                for row in index.read_text().splitlines():
                    topic = row.split('\t', 1)[0]
                    self.assertNotIn(topic, claims)
                    claims[topic] = package
                    self.assertTrue((output / (topic + '.txt')).is_file())
                    self.assertTrue((output / (topic + '.links')).is_file())
            self.assertEqual(len(claims), count)
            self.assertEqual(claims['mpm'], 'machos-base')
            self.assertEqual(claims['ls'], 'coreutils')
            self.assertEqual(claims['wiki'], 'wiki')
            self.assertEqual(claims['home'], 'wiki')
            self.assertEqual(claims['machos-kernel'], 'machos-kernel')
            self.assertEqual(claims['coreutils'], 'coreutils')

    def test_repository_manual_installs_complete_and_readable(self):
        source = Path(__file__).resolve().parents[1] / 'docs'
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory) / 'wiki'
            count = wiki.build(source, output)
            self.assertEqual(count, len(list(source.rglob('*.md'))))
            records = [line.split('\t') for line in (output / 'index.tsv').read_text().splitlines()]
            self.assertEqual(len(records), count)
            ids = {row[0] for row in records}
            self.assertEqual(len(ids), count)
            self.assertTrue({'home', 'commands', 'mpm', 'installation', 'wiki'} <= ids)
            for topic, title, summary in records:
                self.assertTrue(wiki.ID.fullmatch(topic))
                self.assertLessEqual(len(title.encode()), 127)
                self.assertLessEqual(len(summary.encode()), 255)
                self.assertLessEqual((output / (topic + '.txt')).stat().st_size, 262144)
                self.assertEqual((output / (topic + '.txt')).stat().st_mode & 0o777, 0o644)
                targets = (output / (topic + '.links')).read_text().splitlines()
                self.assertLessEqual(len(targets), 128)
                self.assertTrue(set(targets) <= ids)
            # Rebuilding removes old generated topics without deleting unrelated files.
            (output / 'obsolete.txt').write_text('old generated page')
            (output / 'notes.log').write_text('unrelated')
            wiki.build(source, output)
            self.assertFalse((output / 'obsolete.txt').exists())
            self.assertTrue((output / 'notes.log').exists())


if __name__ == '__main__':
    unittest.main()
