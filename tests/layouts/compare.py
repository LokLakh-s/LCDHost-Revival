#!/usr/bin/env python3
"""Compares a layout with the copies LCDHost saved of it (tests/layouts/run.sh).

Usage: compare.py <original> <first save> <second save> <plugins>

<plugins> lists, comma separated, the plugins LCDHost had loaded (LH_Text,
...). Next to each save, LCDHost wrote <save>.items: the setup items the
plugins declared, with their flags.

The first save must keep every instance of the original, its place in the
tree, its references and its settings. A setting may go only if its plugin
no longer saves it (LH_FLAG_NOSAVE_DATA and LH_FLAG_NOSAVE_LINK), and change
only if it is read only (a value the plugin shows, such as the time). The
instances of a plugin that was not loaded keep all their settings as they
were. Positions and sizes depend on the device and the fonts, so only the
second save is compared with the first one for them: saving a loaded layout
again must change nothing but read-only values.
"""
import os
import sys
import xml.etree.ElementTree as ET

READONLY = 0x0001
NOSAVE_LINK = 0x1000
NOSAVE_DATA = 0x2000
REFS = ('x_ref', 'y_ref', 'w_ref', 'h_ref')
GEOMETRY = ('origin', 'size', 'plugin_size', 'pos')


def child_attrs(el, tag):
    child = el.find(tag)
    return dict(child.attrib) if child is not None else None


def setting(item, instance_name):
    """A setup item as text. Left out: the type LCDHost gave its value (the
    text is what is kept) and the publish path LCDHost makes up for every
    item, "<instance>/<item>"."""
    name = item.find('identity').get('name')
    parts = []
    for child in item:
        if child.tag == 'identity':
            parts.append('type=%s' % child.get('type'))
        elif child.tag == 'publish' and child.text == '%s/%s' % (instance_name, name):
            continue
        else:
            attrs = ' '.join('%s=%s' % kv for kv in sorted(child.attrib.items())
                             if not (child.tag == 'value' and kv[0] == 'type'))
            parts.append('<%s %s>%r' % (child.tag, attrs, child.text or ''))
    return ' | '.join(parts)


def read_items(path):
    """Instance id -> {setup item name: flags}, from <save>.items."""
    items = {}
    if os.path.exists(path):
        with open(path, encoding='utf-8') as f:
            for line in f:
                ident, flags, name = line.rstrip('\n').split('\t', 2)
                items.setdefault(ident, {})[name] = int(flags)
    return items


def read_layout(path):
    """The instances of a layout, by their path of names in the tree."""
    root = ET.parse(path).getroot()
    items = read_items(path + '.items')
    found = []
    ids = {}

    def walk(el, path, parent):
        identity = el.find('identity')
        ids[identity.get('id')] = path
        found.append((path, parent, el))
        seen = {}
        for child in el.findall('instance'):
            name = child.find('identity').get('name')
            seen[name] = seen.get(name, 0) + 1
            suffix = '' if seen[name] == 1 else ' #%d' % seen[name]
            walk(child, '%s/%s%s' % (path, name, suffix), path)

    walk(root, '', None)
    layout = {}
    for path, parent, el in found:
        name = el.find('identity').get('name')
        refs = {}
        for tag in REFS:
            attrs = child_attrs(el, tag) or {}
            ref = attrs.pop('id', '0')
            if ref == '0':
                # LCDHost places an instance without x or y reference
                # against its parent.
                attrs['to'] = parent if tag in ('x_ref', 'y_ref') and parent is not None else '-'
            else:
                attrs['to'] = ids.get(ref, '?' + ref)
            refs[tag] = attrs
        settings = {}
        for item in el.findall('setupitem'):
            settings[item.find('identity').get('name')] = setting(item, name)
        layout[path] = {
            'class': el.get('class', ''),
            'state': child_attrs(el, 'state'),
            'refs': refs,
            'geometry': {tag: child_attrs(el, tag) for tag in GEOMETRY},
            'settings': settings,
            'flags': items.get(el.find('identity').get('id')),
        }
    return layout


def compare(before, after, plugins, problems, exact):
    for path in before:
        if path not in after:
            problems.append('%s: instance lost' % (path or 'root'))
    for path in after:
        if path not in before:
            problems.append('%s: instance added' % (path or 'root'))
    for path, old in before.items():
        new = after.get(path)
        if new is None:
            continue
        where = path or 'root'
        # The root is the device: its size is that of the current one.
        keys = ('class', 'state', 'refs') + (('geometry',) if exact else ())
        for key in keys:
            if old[key] != new[key]:
                problems.append('%s: %s %s became %s' % (where, key, old[key], new[key]))

        flags = new['flags']
        if flags is None:
            if old['class'] and old['class'].split('/')[0] in plugins:
                problems.append('%s: no setup item list (no plugin object?)' % where)
            flags = {}
        loaded = bool(flags)
        for name, value in old['settings'].items():
            flag = flags.get(name, 0)
            if name not in new['settings']:
                if not (flag & NOSAVE_DATA and flag & NOSAVE_LINK):
                    problems.append('%s: setting "%s" lost (flags 0x%x)' % (where, name, flag))
            elif new['settings'][name] != value and not flag & READONLY:
                problems.append('%s: setting "%s" was %s, became %s (flags 0x%x)'
                                % (where, name, value, new['settings'][name], flag))
        # Without a plugin, the settings stay as they were; with one, it may
        # declare new ones.
        if exact or not loaded:
            for name in new['settings']:
                if name not in old['settings']:
                    problems.append('%s: setting "%s" added' % (where, name))


def main():
    if len(sys.argv) != 5:
        sys.exit(__doc__)
    original, first, second = (read_layout(p) for p in sys.argv[1:4])
    plugins = set(filter(None, sys.argv[4].split(',')))
    problems = []
    compare(original, first, plugins, problems, exact=False)
    first_problems = len(problems)
    compare(first, second, plugins, problems, exact=True)
    for i, problem in enumerate(problems):
        step = 'first save' if i < first_problems else 'second save'
        print('  %s: %s' % (step, problem))
    sys.exit(1 if problems else 0)


if __name__ == '__main__':
    main()
