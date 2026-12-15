#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
"""Fetch the pinned dependencies of deps.lock.json: fetch_deps.py [<root>]

The exact commit plus the pinned patches, or an error. An existing checkout is never overwritten: it is compared
with the expected tree."""
import hashlib, json, os, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def git(dest, *args, env=None):
    return subprocess.run(['git', '-C', dest, *args], check=True, capture_output=True, text=True, env=env).stdout.strip()


def expected_tree(dest, commit, patches):
    """Tree object of the commit plus the patches, built in a temporary index."""
    index = os.path.join(git(dest, 'rev-parse', '--absolute-git-dir'), 't5-expected.index')
    env = dict(os.environ, GIT_INDEX_FILE=index)
    try:
        git(dest, 'read-tree', commit, env=env)
        for p in patches:
            git(dest, 'apply', '--cached', p, env=env)
        return git(dest, 'write-tree', env=env)
    finally:
        if os.path.exists(index):
            os.remove(index)


def main():
    root = sys.argv[1] if len(sys.argv) > 1 else ROOT
    for e in json.load(open(os.path.join(ROOT, 'deps.lock.json'), encoding='utf-8'))['git']:
        if 'dest' not in e:
            continue
        patches = []
        for p in e.get('patches', []):
            path = os.path.join(ROOT, p['file'])
            if hashlib.sha256(open(path, 'rb').read()).hexdigest() != p['sha256']:
                sys.exit('%s does not match its pin' % p['file'])
            patches.append(path)
        dest = os.path.join(root, e['dest'])
        if not os.path.isdir(os.path.join(dest, '.git')):
            os.makedirs(dest)
            git(dest, 'init', '-q')
            git(dest, 'config', 'core.autocrlf', 'false')
            git(dest, 'fetch', '-q', '--depth', '1', e['url'], e['commit'])
            git(dest, 'checkout', '-q', '--detach', e['commit'])
            for p in patches:
                git(dest, 'apply', '--index', p)
        git(dest, 'add', '-u')
        if git(dest, 'write-tree') != expected_tree(dest, e['commit'], patches):
            sys.exit('%s: the checkout is not the pin plus its patches' % e['name'])
        print('%s: %s + %d patches, verified' % (e['name'], e['commit'][:10], len(patches)))


if __name__ == '__main__':
    main()
