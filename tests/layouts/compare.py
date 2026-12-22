#!/usr/bin/env python3
"""Compares a layout with the copies LCDHost saved of it (tests/layouts/run.sh).

Usage: compare.py <original> <first save> <second save>

Next to each save, LCDHost wrote <save>.items: for each instance, whether
its class is available and it has its plugin object, and the setup items its
plugin declared, with their flags.

The first save must keep every instance of the original, its place in the
tree, its references and its settings. Settings may change only where
LCDHost or the plugin is meant to change them:
- a setting the plugin no longer saves (LH_FLAG_NOSAVE_DATA and
  LH_FLAG_NOSAVE_LINK) may go;
- a read-only setting (a value the plugin shows, such as the time) and a
  setting linked to another one (it receives a live value) may change;
- a hidden setting, where a plugin keeps its own state, may change when the
  layout loads (not when it is saved again);
- with conditional formatting on, the rules rewrite their target settings
  while the layout runs.
The instances of a class that is not available keep all their settings as
they were. Positions and sizes depend on the device and the fonts, so only
the second save is compared with the first one for them, except for the
instances that size themselves to a live value and those placed against
them: saving a loaded layout again must change nothing else.
"""
import os
import sys
import xml.etree.ElementTree as ET

READONLY = 0x0001
HIDDEN = 0x0002
NOSAVE_LINK = 0x1000
NOSAVE_DATA = 0x2000
REFS = ('x_ref', 'y_ref', 'w_ref', 'h_ref')
GEOMETRY = ('origin', 'size', 'plugin_size', 'pos')
CF = '^Enable Conditional Formatting'


def child_attrs(el, tag):
    child = el.find(tag)
    return dict(child.attrib) if child is not None else None


def setting(item, instance_name):
    """A setup item as text. Left out: the type LCDHost gave its value (the
    text is what is kept) and the publish path LCDHost makes up for every
    item, "<instance>/<item>" (trimmed). Old links ("=path" to subscribe,
    "@path" to publish) are read as LCDHost converts them."""
    name = item.find('identity').get('name')
    autopath = ('%s/%s' % (instance_name, name)).strip()
    parts = []
    for child in item:
        text = (child.text or '').strip()
        if child.tag == 'link' and text[:1] in ('=', '@'):
            child = ET.Element('subscribe' if text[0] == '=' else 'publish')
            child.text = text[1:].strip()
            text = child.text
        if child.tag == 'identity':
            parts.append('type=%s' % child.get('type'))
        elif child.tag == 'publish' and text == autopath:
            continue
        else:
            attrs = ' '.join('%s=%s' % kv for kv in sorted(child.attrib.items())
                             if not (child.tag == 'value' and kv[0] == 'type'))
            parts.append('<%s %s>%r' % (child.tag, attrs, child.text or ''))
    return ' | '.join(parts)


def read_items(path):
    """Instance id -> (class available, has object, {item name: flags})."""
    items = {}
    if os.path.exists(path):
        for inst in ET.parse(path).getroot().iter('instance'):
            flags = {i.get('name'): int(i.get('flags')) for i in inst.iter('item')}
            items[inst.get('id')] = (inst.get('available') == '1',
                                     inst.get('object') == '1', flags)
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
        cf = False
        for item in el.findall('setupitem'):
            item_name = item.find('identity').get('name')
            settings[item_name] = setting(item, name)
            value = item.find('value')
            if item_name == CF and value is not None and value.text == 'true':
                cf = True
        layout[path] = {
            'class': el.get('class', ''),
            'parent': parent,
            'state': child_attrs(el, 'state'),
            'refs': refs,
            'geometry': {tag: child_attrs(el, tag) for tag in GEOMETRY},
            'settings': settings,
            'cf': cf,
            'items': items.get(el.find('identity').get('id')),
        }
    return layout


def live_geometry(before, after):
    """The instances whose size follows a live value (their plugin size
    changed between the saves), and those placed or sized against them."""
    live = {path for path, old in before.items()
            if path in after and old['geometry']['plugin_size'] != after[path]['geometry']['plugin_size']}
    grown = True
    while grown:
        grown = False
        for path, inst in after.items():
            if path in live:
                continue
            targets = {inst['parent']} | {ref['to'] for ref in inst['refs'].values()}
            if targets & live:
                live.add(path)
                grown = True
    return live


def compare(before, after, problems, second):
    for path in before:
        if path not in after:
            problems.append('%s: instance lost' % (path or 'root'))
    for path in after:
        if path not in before:
            problems.append('%s: instance added' % (path or 'root'))
    live = live_geometry(before, after) if second else set()
    for path, old in before.items():
        new = after.get(path)
        if new is None:
            continue
        where = path or 'root'
        # The root is the device: its size is that of the current one.
        keys = ('class', 'state', 'refs')
        if second and path not in live:
            keys += ('geometry',)
        for key in keys:
            if old[key] != new[key]:
                problems.append('%s: %s %s became %s' % (where, key, old[key], new[key]))

        if not old['class']:
            continue
        if new['items'] is None:
            problems.append('%s: missing from the .items file' % where)
            continue
        available, has_object, flags = new['items']
        if available and not has_object:
            problems.append('%s: no plugin object' % where)
        for name, value in old['settings'].items():
            flag = flags.get(name, 0) if available else 0
            if name not in new['settings']:
                if not (flag & NOSAVE_DATA and flag & NOSAVE_LINK):
                    problems.append('%s: setting "%s" lost (flags 0x%x)' % (where, name, flag))
                continue
            if new['settings'][name] == value or not available:
                if new['settings'][name] != value:
                    problems.append('%s: setting "%s" of an unavailable class was %s, became %s'
                                    % (where, name, value, new['settings'][name]))
                continue
            live_value = flag & READONLY or '<subscribe' in value or old['cf'] \
                or (flag & HIDDEN and not second)
            if not live_value:
                problems.append('%s: setting "%s" was %s, became %s (flags 0x%x)'
                                % (where, name, value, new['settings'][name], flag))
        # Without its plugin, an instance keeps its settings as they were; a
        # plugin may declare new ones when the layout loads.
        if second or not available:
            for name in new['settings']:
                if name not in old['settings']:
                    problems.append('%s: setting "%s" added' % (where, name))


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    original, first, second = (read_layout(p) for p in sys.argv[1:4])
    problems = []
    compare(original, first, problems, second=False)
    first_problems = len(problems)
    compare(first, second, problems, second=True)
    for i, problem in enumerate(problems):
        step = 'first save' if i < first_problems else 'second save'
        print('  %s: %s' % (step, problem))
    sys.exit(1 if problems else 0)


if __name__ == '__main__':
    main()
