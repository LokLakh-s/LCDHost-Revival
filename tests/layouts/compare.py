#!/usr/bin/env python3
"""Compares a layout with the copies LCDHost saved of it (tests/layouts/run.sh).

Usage: compare.py <original> <first save> <second save> <plugins>

<plugins> lists, comma separated, the plugins LCDHost had loaded (LH_Text,
...). The first save must keep every instance of the original with its
place in the tree, references and settings: all the settings of the
instances whose plugin was missing, and at least the original settings,
unchanged, of the others (a plugin may add new ones). Positions and sizes
depend on the device and the fonts, so only the second save is compared
with the first one for them: saving a loaded layout again must change
nothing at all.
"""
import sys
import xml.etree.ElementTree as ET

REFS = ('x_ref', 'y_ref', 'w_ref', 'h_ref')
GEOMETRY = ('size', 'plugin_size', 'pos')


def child_attrs(el, tag):
    child = el.find(tag)
    return dict(child.attrib) if child is not None else None


def setting(item):
    """A setup item as text: every element but its identity, in order."""
    parts = []
    for child in item:
        if child.tag == 'identity':
            parts.append('type=%s' % child.get('type'))
        else:
            attrs = ' '.join('%s=%s' % kv for kv in sorted(child.attrib.items()))
            parts.append('<%s %s>%s' % (child.tag, attrs, child.text or ''))
    return ' | '.join(parts)


def read_layout(path):
    """The instances of a layout, by their path of names in the tree."""
    root = ET.parse(path).getroot()
    found = []
    ids = {}

    def walk(el, path):
        identity = el.find('identity')
        ids[identity.get('id')] = path
        found.append((path, el))
        seen = {}
        for child in el.findall('instance'):
            name = child.find('identity').get('name')
            seen[name] = seen.get(name, 0) + 1
            suffix = '' if seen[name] == 1 else ' #%d' % seen[name]
            walk(child, '%s/%s%s' % (path, name, suffix))

    walk(root, '')
    layout = {}
    for path, el in found:
        refs = {}
        for tag in REFS:
            attrs = child_attrs(el, tag) or {}
            ref = attrs.pop('id', '0')
            attrs['to'] = '-' if ref == '0' else ids.get(ref, '?' + ref)
            refs[tag] = attrs
        settings = {}
        for item in el.findall('setupitem'):
            settings[item.find('identity').get('name')] = setting(item)
        layout[path] = {
            'class': el.get('class', ''),
            'name': el.find('identity').get('name'),
            'state': child_attrs(el, 'state'),
            'origin': child_attrs(el, 'origin'),
            'refs': refs,
            'geometry': {tag: child_attrs(el, tag) for tag in GEOMETRY},
            'settings': settings,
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
        # The root is the device: its name and size are those of the current one.
        keys = ('class', 'state', 'origin', 'refs')
        if exact:
            keys += ('name', 'geometry')
        elif path:
            keys += ('name',)
        for key in keys:
            if old[key] != new[key]:
                problems.append('%s: %s %s became %s' % (where, key, old[key], new[key]))
        plugin = old['class'].split('/')[0]
        complete = exact or (old['class'] and plugin not in plugins)
        for name, value in old['settings'].items():
            if name not in new['settings']:
                problems.append('%s: setting "%s" lost' % (where, name))
            elif new['settings'][name] != value:
                problems.append('%s: setting "%s" was %s, became %s'
                                % (where, name, value, new['settings'][name]))
        if complete:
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
