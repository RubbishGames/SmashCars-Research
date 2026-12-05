"""Build a new workbench database from the hash-checked Smash Cars REA exports."""

import argparse
import csv
import hashlib
import json
import re
import sqlite3
import tempfile
from contextlib import closing
from pathlib import Path
from zipfile import ZipFile


TARGET = 'b526ee04bbbab208ea19af43e9b2a3150dc9daca205e6699a69a75c33fb8df1a'
APP_ID = 1397576274
CODE_MARKER = '// pseudocode: provider-specific; not original source\n'


def address(value):
    if re.fullmatch(r'(?:0x)?[0-9a-fA-F]{1,8}', value):
        return f'{int(value, 16):08x}'
    if re.fullmatch(r'EXTERNAL:0x[0-9a-fA-F]{1,8}', value):
        return f'EXTERNAL:{int(value.split(":")[1], 16):08x}'
    raise ValueError(f'Unrecognized x86 address {value!r}')


def digest(path):
    with path.open('rb') as source:
        return hashlib.file_digest(source, 'sha256').hexdigest()


def read_export(db, path, kind):
    addresses = set()
    with ZipFile(path) as archive:
        if len(set(archive.namelist())) != len(archive.namelist()):
            raise ValueError(f'Duplicate archive members in {path.name}')
        index = json.loads(archive.read('decompile-index.json'))
        selection = index['latest_run']['selection']
        filters = {key: value for key, value in selection.items() if value is not None}
        if (index['target_sha256'] != TARGET or index['layout'] != 'address' or
                index['provider']['id'] != 'ghidra' or
                filters != ({} if kind == 'automatic' else {'name': 'PCVerified_'}) or
                len(index['functions']) != index['latest_run']['selected']):
            raise ValueError(f'Unexpected target, provider, layout or inventory in {path.name}')
        for row in index['functions']:
            key = address(row['address'])
            if key in addresses or row['status'] not in {'external', 'written', 'failed'}:
                raise ValueError(f'Duplicate address or invalid status at {key}')
            addresses.add(key)
            member = row.get('relative_path')
            checksum = row.get('sha256')
            db.execute('INSERT INTO rea_procedures VALUES(?,?,?,?,?,?,?,?)',
                       (key, row['name'], row['status'], kind, member, checksum,
                        index['analysis_profile_digest'], json.dumps(row['body'], separators=(',', ':'))))
            if row['status'] != 'written':
                continue
            if member != f'functions/0x{int(key, 16):x}.c':
                raise ValueError(f'Unexpected path for {key}')
            data = archive.read(member)
            if hashlib.sha256(data).hexdigest() != checksum:
                raise ValueError(f'REA function hash mismatch at {key}')
            code = data.decode('utf-8').partition(CODE_MARKER)[2].strip()
            if not code:
                raise ValueError(f'Empty REA pseudocode at {key}')
            size = sum(int(r['end'], 16) - int(r['start'], 16) + 1
                       for r in row['body'].get('ranges', []))
            db.execute('INSERT OR IGNORE INTO functions VALUES(?,?,?,?,?)',
                       (key, row['name'], '', size, ''))
            db.execute('INSERT OR REPLACE INTO pseudocode VALUES(?,?)', (key, code))
    return addresses


def import_annotations(db, path):
    with path.open(encoding='utf-8-sig', newline='') as source:
        for row in csv.DictReader(source):
            key = address(row['address'])
            if row['confidence'] not in {'verified', 'inferred', 'unverified'}:
                raise ValueError(f'Unexpected confidence at {key}')
            db.execute('INSERT INTO research_annotations VALUES(?,?,?,?,?,?)',
                       (key, row['proposed_name'], row['subsystem'], row['confidence'],
                        row['structures'], row['evidence']))
            db.execute('INSERT OR REPLACE INTO hypotheses VALUES(?,?)', (key, row['proposed_name']))


def import_dossier(db, path):
    bundle = json.loads(path.read_bytes())
    for record in bundle['records']:
        if record['operation'] != 'analyze_function' or record['subject']['identity']['sha256'] != TARGET:
            raise ValueError(f'Dossier does not identify the PC executable: {path.name}')
        result = record['normalized_result']
        caller = address(result['procedure']['address'])
        for edge in result['outgoing_references']:
            if not edge['kind']['call'] or not edge.get('target_address'):
                continue
            site, target = address(edge['source_address']), address(edge['target_address'])
            kind = edge['kind']['type']
            db.execute('INSERT OR IGNORE INTO rea_calls VALUES(?,?,?,?,?)',
                       (caller, site, target, kind, record['evidence_id']))
            db.execute('INSERT INTO calls SELECT ?,?,?,?,? WHERE NOT EXISTS '
                       '(SELECT 1 FROM calls WHERE caller=? AND site=? AND target=?)',
                       (caller, site, target, kind, '', caller, site, target))


def build(args):
    if digest(args.executable) != TARGET:
        raise ValueError('Windows executable SHA-256 differs from the research build')
    if args.output.exists():
        raise FileExistsError(f'Database already exists: {args.output}')
    fd, temp = tempfile.mkstemp(prefix='.rea-', suffix='.sqlite', dir=args.output.parent)
    import os
    os.close(fd)
    stage = Path(temp)
    try:
        with closing(sqlite3.connect(args.legacy.resolve().as_uri() + '?mode=ro', uri=True)) as legacy, \
                closing(sqlite3.connect(stage)) as db:
            if legacy.execute('PRAGMA application_id').fetchone()[0] != APP_ID:
                raise ValueError('Expected a Smash Cars research database')
            previous = {value for value, in legacy.execute('SELECT address FROM functions')}
            legacy.backup(db)
            db.executescript('''
                PRAGMA foreign_keys=ON;
                CREATE TABLE rea_procedures(address TEXT PRIMARY KEY, name TEXT, status TEXT NOT NULL,
                    source TEXT NOT NULL, member TEXT, sha256 TEXT, analysis_profile TEXT, body TEXT NOT NULL);
                CREATE TABLE research_annotations(address TEXT PRIMARY KEY REFERENCES functions(address),
                    proposed_name TEXT NOT NULL, subsystem TEXT NOT NULL, confidence TEXT NOT NULL,
                    structures TEXT NOT NULL, evidence TEXT NOT NULL);
                CREATE INDEX research_subsystem ON research_annotations(subsystem, confidence);
                CREATE TABLE rea_calls(caller TEXT NOT NULL REFERENCES functions(address), site TEXT NOT NULL,
                    target TEXT NOT NULL, kind TEXT NOT NULL, evidence_id TEXT NOT NULL,
                    PRIMARY KEY(caller,site,target,evidence_id));
                CREATE TABLE research_build(sha256 TEXT PRIMARY KEY, rea_version TEXT NOT NULL);
            ''')
            with db:
                db.execute('INSERT INTO research_build VALUES(?,?)', (TARGET, '7.0.0'))
                main = read_export(db, args.automatic, 'automatic')
                if previous != {key for key in main if not key.startswith('EXTERNAL:')}:
                    raise ValueError('Legacy and automatic REA function inventories disagree')
                read_export(db, args.seeded, 'seeded')
                import_annotations(db, args.annotations)
                for dossier in args.dossier:
                    import_dossier(db, dossier)
            if db.execute('PRAGMA integrity_check').fetchone() != ('ok',) or db.execute('PRAGMA foreign_key_check').fetchone():
                raise ValueError('Combined database integrity check failed')
            for status, count in db.execute('SELECT status,count(*) FROM rea_procedures GROUP BY status'):
                print(f'{status}: {count}')
        stage.rename(args.output)  # On Windows this refuses to replace an existing destination.
    finally:
        stage.unlink(missing_ok=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('executable', 'legacy', 'automatic', 'seeded', 'annotations', 'output'):
        parser.add_argument(name, type=Path)
    parser.add_argument('--dossier', action='append', type=Path, default=[])
    build(parser.parse_args())
