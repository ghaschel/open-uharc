#!/usr/bin/env python3
"""Validate a function map and split a named Ghidra C export by responsibility.

The generated C remains decompiler analysis, not compilable native source.
Names and declarations come from Ghidra; function bodies are preserved verbatim.
"""
import argparse
from collections import Counter, defaultdict
import csv
import json
from pathlib import Path
import re


def mask_comments_and_literals(source):
    """Hide non-code characters while keeping offsets and line breaks stable."""
    token = re.compile(r'//[^\n]*|/\*[\s\S]*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'')
    return token.sub(lambda match: re.sub(r'[^\n]', ' ', match.group()), source)


def matching_delimiter(masked, start, opening, closing):
    depth = 0
    for position in range(start, len(masked)):
        if masked[position] == opening:
            depth += 1
        elif masked[position] == closing:
            depth -= 1
            if depth == 0:
                return position
    raise ValueError(f"Unclosed {opening} at offset {start}")


def find_definition(masked, name):
    found = []
    for match in re.finditer(r'\b' + re.escape(name) + r'\s*\(', masked):
        opening = masked.index('(', match.start())
        closing = matching_delimiter(masked, opening, '(', ')')
        body_start = closing + 1
        while body_start < len(masked) and masked[body_start].isspace():
            body_start += 1
        if body_start < len(masked) and masked[body_start] == '{':
            end = matching_delimiter(masked, body_start, '{', '}') + 1
            start = masked.rfind('\n', 0, match.start()) + 1
            # Ghidra puts a long function name on a new line after its return
            # type/calling convention. Include those declaration lines too.
            while start > 0:
                previous = masked.rfind('\n', 0, start - 1) + 1
                prefix = masked[previous:start].strip()
                if not prefix or not re.fullmatch(r'[\w\s*]+', prefix):
                    break
                start = previous
            found.append((start, end))
    if len(found) != 1:
        raise ValueError(f"Expected one definition for {name}; found {len(found)}")
    return found[0]


def clean_field(value):
    if isinstance(value, list):
        value = '; '.join(str(part) for part in value)
    return ' '.join(str(value).split())


def validate_module(module):
    if not re.fullmatch(r'[a-z][a-z0-9_]*', module) or module == 'globals':
        raise ValueError(f"Invalid or reserved module name: {module}")


def merge_maps(parts, index, output):
    reference = {row['address']: row for row in csv.DictReader(index.open(), delimiter='\t')}
    rows = []
    for part in parts:
        data = json.loads(part.read_text())
        rows.extend(data if isinstance(data, list) else data['functions'])
    seen = set()
    for row in rows:
        address = str(row['address']).lower().removeprefix('0x').zfill(8)
        if address not in reference or address in seen:
            raise ValueError(f"Unknown or duplicate function address: {address}")
        seen.add(address)
        row['address'] = address
        if row['original_name'] != reference[address]['name']:
            raise ValueError(f"Original name mismatch at {address}")
        if row['confidence'] not in {'verified', 'probable', 'unresolved'}:
            raise ValueError(f"Unknown confidence at {address}")
        name = row['proposed_name'] if row['confidence'] != 'unresolved' else row['original_name']
        if not re.fullmatch(r'[A-Za-z_]\w*', name):
            raise ValueError(f"Invalid function name: {name}")
        row['name'] = name
        row['module'] = row.get('module') or row['subsystem']
        validate_module(row['module'])
        row['responsibility'] = clean_field(row['responsibility'])
        row['evidence'] = clean_field(row['evidence'])
    if seen != set(reference):
        raise ValueError(f"Missing function addresses: {sorted(set(reference) - seen)}")
    duplicates = Counter(row['name'] for row in rows)
    for row in rows:
        if duplicates[row['name']] > 1:
            row['name'] += '_' + row['address']
    rows.sort(key=lambda row: row['address'])
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps(rows, indent=2) + '\n')
    fields = ['address', 'original_name', 'name', 'module', 'confidence', 'responsibility', 'evidence']
    with output.with_suffix('.tsv').open('w') as stream:
        writer = csv.DictWriter(stream, fieldnames=fields, delimiter='\t', extrasaction='ignore',
                                lineterminator='\n', quoting=csv.QUOTE_NONE, quotechar=None)
        writer.writeheader()
        writer.writerows(rows)
    print(f"Mapped {len(rows)} functions: {dict(Counter(row['confidence'] for row in rows))}")


def split_export(source_path, header_path, mapping_path, output):
    source = source_path.read_text()
    masked = mask_comments_and_literals(source)
    entries = json.loads(mapping_path.read_text())
    spans = []
    for row in entries:
        validate_module(row['module'])
        start, end = find_definition(masked, row['name'])
        spans.append((start, end, row))
    spans.sort(key=lambda item: item[0])
    if not spans:
        raise ValueError('Empty function map')
    # A missing first function must not be mistaken for a global declaration.
    prefix = masked[:spans[0][0]]
    for match in re.finditer(r'\b[A-Za-z_]\w*\s*\(', prefix):
        opening = prefix.index('(', match.start())
        closing = matching_delimiter(prefix, opening, '(', ')')
        if prefix[closing + 1:].lstrip().startswith('{'):
            raise ValueError('Unmapped function before first mapped definition')
    grouped = defaultdict(list)
    previous_end = spans[0][0]
    for start, end, row in spans:
        if start < previous_end or masked[previous_end:start].strip():
            raise ValueError(f"Overlapping functions or unassigned code before {row['name']}")
        comment = (f"/* {row['address']} | {row['original_name']} | {row['confidence']}\n"
                   f" * {row['responsibility'].replace('*/', '* /')}\n */\n")
        grouped[row['module']].append(comment + source[previous_end:end].lstrip() + '\n')
        previous_end = end
    if masked[previous_end:].strip():
        raise ValueError('Unassigned code after final mapped function')
    globals_text = source[:spans[0][0]]
    globals_text = re.sub(r'^#include[^\n]*\n', '', globals_text, flags=re.MULTILINE)
    banner = '/* Ghidra analysis only: inferred types/calling conventions; not native build input. */\n#include "types.h"\n\n'
    stale = []
    old_index = output / 'index.json'
    if old_index.exists():
        old_modules = json.loads(old_index.read_text())['modules']
        for module in set(old_modules) - set(grouped):
            validate_module(module)
            path = output / f'{module}.c'
            if path.exists():
                if not path.read_text().startswith(banner):
                    raise ValueError(f"Stale module lacks generated banner: {path}")
                stale.append(path)
    # Validate everything before writing any outputs. Only remove stale modules
    # listed in the prior generated index, never unrelated files in the folder.
    output.mkdir(parents=True, exist_ok=True)
    for path in stale:
        path.unlink()
    (output / 'types.h').write_text(header_path.read_text())
    (output / 'globals.c').write_text(banner + globals_text)
    for module, functions in grouped.items():
        (output / f'{module}.c').write_text(banner + '\n'.join(functions))
    index = {'function_count': len(entries), 'modules': {
        module: [row for _, _, row in spans if row['module'] == module]
        for module in sorted(grouped)}}
    (output / 'index.json').write_text(json.dumps(index, indent=2) + '\n')
    readme = ['# Named Ghidra analysis\n',
              'Generated by `tools/ghidra/organize_exports.py`. These files preserve decompiled',
              'bodies and inferred declarations; they are **not compilable native C**.',
              'Use `src/` for the maintained implementation. Addresses and confidence levels',
              'remain attached to each function; see the [function map](../../function-map.tsv).\n',
              '| Module | Functions |', '| --- | ---: |']
    for module in sorted(grouped):
        readme.append(f'| [{module}.c]({module}.c) | {len(grouped[module])} |')
    readme += ['', '`globals.c` preserves Ghidra global declarations; `types.h` preserves its',
               'inferred types and named prototypes. Conflicting inferred types and unknown',
               'register parameters have not been silently repaired.', '']
    (output / 'README.md').write_text('\n'.join(readme))
    print(f"Split {len(entries)} functions into {len(grouped)} responsibility modules")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest='command', required=True)
    merge = commands.add_parser('merge')
    merge.add_argument('--parts', type=Path, nargs='+', required=True)
    merge.add_argument('--index', type=Path, required=True)
    merge.add_argument('--out', type=Path, required=True)
    split = commands.add_parser('split')
    split.add_argument('--source', type=Path, required=True)
    split.add_argument('--header', type=Path, required=True)
    split.add_argument('--mapping', type=Path, required=True)
    split.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    try:
        if args.command == 'merge':
            merge_maps(args.parts, args.index, args.out)
        else:
            split_export(args.source, args.header, args.mapping, args.out)
    except (ValueError, KeyError) as error:
        parser.error(str(error))


if __name__ == '__main__':
    main()
